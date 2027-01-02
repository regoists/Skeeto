#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"
#include "bus/engine/skeeto_netvars.h"
#include "view/skeeto_explosion_flash.h"
#include "view/skeeto_explosion_flash_policy.h"
#include "settings/skeeto_client_visual_settings.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "settings/skeeto_hud_visibility.h"
#include "bus/helpers/skeeto_memread.h"
#include <algorithm>
#include <cmath>

namespace {
using namespace explosion;
static_assert(sizeof(void*) == 4, "L4D2 x86");
struct Tracked {
    void* entity;
    int index;
    int handle;
    Source source;
    Point position;
};
// Capacity covers every tracked source plus every pending removal, including chains.
struct Snapshot {
    int percent[6];
    Hint hints[88];
    int count;
};
static Snapshot current{};
static SRWLOCK access = SRWLOCK_INIT;
static std::atomic_bool active{false};
static std::atomic<DWORD> breaks[2048]{};
static Tracked tracked[64]{};
static int trackedCount=0, cursor=1;
static DWORD lastProbe=0;
static unsigned epoch=0;
static std::atomic_bool rejected{false};

// Only Paint resolves entities. A removed object leaves a short position hint, never a
// pointer for the renderer. The server may send the effect before the deletion.
static Source Identify(int index) {
    const char* name = EntNetClassName(index);
    if (!name) return Unresolved;
    if (!strcmp(name,"CPipeBombProjectile")) return Pipe;
    if (!strcmp(name,"CPropaneTank")) return Propane;
    if (!strcmp(name,"COxygenTank")) return Oxygen;
    if (!strcmp(name,"CGasCan")) return Gas;
    if (strcmp(name,"CPhysicsProp") && strcmp(name,"CPhysicsPropMultiplayer")) return Unresolved;
    const char* model = WeaponEntModelNameDirect(index);
    if (!model) return Unresolved;
    if (strstr(model,"barrel_fuel.mdl")) return Barrel;
    if (strstr(model,"propanecanister001a.mdl")) return Propane;
    if (strstr(model,"oxygentank01.mdl")) return Oxygen;
    if (strstr(model,"gascan001a.mdl")) return Gas;
    return Unresolved;
}

static bool Position(void* ent, Point& pos) {
    return EntRead(ent,g_offOrigin,&pos) && std::isfinite(pos.x) && std::isfinite(pos.y)
        && std::isfinite(pos.z) && (pos.x!=0 || pos.y!=0 || pos.z!=0);
}

struct Seen { void* entity; short model; };
static Seen seen[2048]{};
static Hint recent[24]{};
static_assert(_countof(current.hints)>=_countof(tracked)+_countof(recent));
static unsigned recentNext=0;
static void ClearSources() {
    for (auto& t : seen) t={};
    for (auto& stamp : breaks) stamp.store(0,std::memory_order_relaxed);
    trackedCount=recentNext=0;
    cursor=1;
    lastProbe=0;
    for (auto& h : recent) h={};
}
static void Sample(Snapshot& next, DWORD now) {
    if (!g_entlist || g_offOrigin<=0 || g_offModelIndex<=0) return;
    // Refresh moving sources each Paint. Only discover a fixed slice of new entities.
    for (int i=trackedCount-1;i>=0;--i) {
        Tracked& t=tracked[i];
        const DWORD broken=breaks[t.index].exchange(0,std::memory_order_relaxed);
        void* ent=EntFromHandleStrict(t.handle);
        if (ent && ent==t.entity && Position(ent,t.position)) {
            const bool confirmed=broken && now-broken<=kHintMs;
            next.hints[next.count++]={t.position,now,t.source,confirmed};
            if (confirmed) recent[recentNext++ % _countof(recent)]={t.position,now,t.source,true};
            continue;
        }
        recent[recentNext++ % _countof(recent)]={t.position,now,t.source,true};
        seen[t.index]={};
        t=tracked[--trackedCount];
    }
    for (const auto& h : recent)
        if (h.time && now-h.time<=kHintMs) next.hints[next.count++]=h;

    if (now-lastProbe<12) return;
    lastProbe=now;
    const int highest=(std::min)(2047,EntHighestIndex());
    if (highest<1) return;
    const int probes=(std::min)(highest,64);
    for (int i=0;i<probes && trackedCount<int(_countof(tracked));++i) {
        if (cursor>highest) cursor=1;
        const int index=cursor++;
        void* ent=EntGet(index);
        short model=0;
        if (!ent || !EntRead(ent,g_offModelIndex,&model) || model<=0) { seen[index]={};continue; }
        if (seen[index].entity==ent && seen[index].model==model) continue;
        const Source src=Identify(index);
        seen[index]={ent,model};
        if (src==Unresolved) continue;
        Point pos{};
        if (!Position(ent,pos)) { seen[index]={};continue; }
        breaks[index].store(0,std::memory_order_relaxed);
        const int handle=EntGetRefHandle(ent);
        if (!handle || handle==-1 || (handle & 0xfff)!=index) { seen[index]={};continue; }
        tracked[trackedCount++]={ent,index,handle,src,pos};
        next.hints[next.count++]={pos,now,src,false};
    }
}

using Render = void(__thiscall*)(void*,void*,void*,const void*,void*);
using Batch = void(__thiscall*)(void*,void*,void*,void*,void*,int,int,int);
static Render render;
static Batch batch;
static void** table;
static bool installed;

// Steam 26770911, L4D2 2.2.4.3 x86 left4dead2/bin/client.dll, SHA256
// 4D01ED9FB856D57CE549B8587C386F361083EE581B001295FAC0EFF4C835D52D.
// The render_animated_sprites factory constructs this operator at RVA 3CA140.
// Calls at 36D226 / 373117 pass the collection as argument 2 / 1 respectively.
// GetName (369BC0), child init (3718D0), CP allocation (371B58) and both
// list builders (3CA500 / 3CA850) establish the fields used below.
template<class T> bool Read(const void* base, unsigned offset, T& value) {
    return base && skmem::Copy(&value,static_cast<const unsigned char*>(base)+offset,sizeof(value));
}
static bool Name(const void* particles, char (&name)[64]) {
    const void* def=nullptr;
    const char* str=nullptr;
    return Read(particles,0x48,def) && Read(def,0x2f8,str) && skmem::CopyCStr(name,sizeof(name),str);
}

static int Strength(void* particles) {
    if (!active.load(std::memory_order_acquire) || !g_run.load(std::memory_order_relaxed)) return 100;
    char name[64];
    if (!Name(particles,name)) return 100;
    const Family family=Flash(name);
    if (family==Family::Other) return 100;
    void* root=particles;
    for (int depth=0;depth<6;++depth) {
        void* parent=nullptr;
        if (!Read(root,0x8c,parent)) return 100;
        if (!parent) break;
        if (depth==5) return 100;
        root=parent;
    }
    if (root==particles || !Name(root,name)) return 100;
    Point origin{};
    if (!RootIs(name,"weapon_grenadelauncher")) {
        void* points=nullptr;
        int controls=0;
        if (!Read(root,0x64,controls) || controls<=0 || !Read(root,0x68,points) || !Read(points,0,origin)) return 100;
    }
    // Never wait on Paint or call entity/engine interfaces from a render worker.
    if (!TryAcquireSRWLockShared(&access)) return 100;
    const Source source=Classify(family,name,origin,GetTickCount(),current.hints,current.count);
    const int pct=source==Unresolved?100:current.percent[source];
    ReleaseSRWLockShared(&access);
    return pct;
}

// PCF stock maxima: pipe/grenade 1-4, ignition glow 24. One SIMD block when
// the alpha is constant. Never write the underlying stream (it may be shared).
struct AlphaView {
    alignas(16) float values[32];
    float** slot;
    float* original;
    bool Begin(void* collection, int percent) {
        int count=0, stride=0;
        if (!EntRead(collection,0x30,&count) || count<=0 || count>32
            || !EntRead(collection,0x150,&stride) || (stride!=0 && stride!=4)
            || !EntRead(collection,0xf0,&original) || !original) return false;
        const int size=stride ? ((count+3)&~3) : 4;
        if (!skmem::Copy(values,original,size*sizeof(float))) return false;
        const float gain=percent*0.01f;
        for (int i=0;i<size;++i) values[i]*=gain;
        slot=reinterpret_cast<float**>(static_cast<unsigned char*>(collection)+0xf0);
        float* scaled=values;
        return skmem::Write(slot,&scaled,sizeof(scaled));
    }
    void End() {
        if (*slot==values) *slot=original;
    }
};

// Both native renderers consume the alpha synchronously in GetRenderList.
// Always let the engine build its announced vertex count, including at 0%.
static void __fastcall Draw(void* self,void*,void* ctx,void* particles,const void* diffuse,void* op) {
    const int pct=Strength(particles);
    AlphaView alpha;
    if (pct==100 || !alpha.Begin(particles,pct)) {
        render(self,ctx,particles,diffuse,op);
        return;
    }
    __try { render(self,ctx,particles,diffuse,op); }
    __finally { alpha.End(); }
}
static void __fastcall DrawBatch(void* self,void*,void* particles,void* op,void* ctx,void* mesh,int start,int first,int count) {
    const int pct=Strength(particles);
    AlphaView alpha;
    if (pct==100 || !alpha.Begin(particles,pct)) {
        batch(self,particles,op,ctx,mesh,start,first,count);
        return;
    }
    __try { batch(self,particles,op,ctx,mesh,start,first,count); }
    __finally { alpha.End(); }
}

static bool Bind() {
    auto* base=reinterpret_cast<unsigned char*>(GetModuleHandleA("client.dll"));
    if (!base) return false;
    // This layout is build-specific. Reject drift or a foreign renderer before writing either slot.
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS32 nt{};
    if (!Read(base,0,dos) || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<=0 || dos.e_lfanew>4096
        || !Read(base,dos.e_lfanew,nt) || nt.Signature!=IMAGE_NT_SIGNATURE
        || nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_I386 || nt.FileHeader.TimeDateStamp!=0x6afcccab
        || nt.OptionalHeader.SizeOfImage!=0x963000) return false;
    static const struct { unsigned rva; unsigned char bytes[6]; } checks[]={
        {0x3c9910,{0x55,0x8b,0xec,0x81,0xec,0x58}},
        {0x3c5a40,{0x55,0x8b,0xec,0x83,0xec,0x4c}},
        {0x369bc0,{0x81,0xc1,0xf8,0x02,0,0}},
        {0x3718d0,{0x89,0xb0,0x8c,0,0,0}},
        {0x371b58,{0x89,0x46,0x68,0xe8,0x10,0xd1}},
        {0x3ca53d,{0x8b,0x91,0xf0,0,0,0}},
        {0x3ca891,{0x8b,0x91,0xf0,0,0,0}},
    };
    for (const auto& c : checks) {
        unsigned char actual[6];
        if (!skmem::Copy(actual,base+c.rva,sizeof(actual)) || memcmp(actual,c.bytes,sizeof(actual))) return false;
    }
    void** vt=reinterpret_cast<void**>(base+0x65ab2c);
    void* methods[14];
    if (!skmem::Copy(methods,vt,sizeof(methods)) || methods[11]!=base+0x3c9910 || methods[13]!=base+0x3c5a40
        || !IsExec(methods[11]) || !IsExec(methods[13])) return false;
    HMODULE pin=nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCSTR>(&Draw),&pin)) return false;
    table=vt;
    render=reinterpret_cast<Render>(methods[11]);
    batch=reinterpret_cast<Batch>(methods[13]);
    return true;
}

static bool Exchange(void** slot,void* expected,void* replacement) {
    DWORD old=0;
    if (!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old)) return false;
    const bool changed=InterlockedCompareExchangePointer(slot,replacement,expected)==expected;
    DWORD unused=0;
    VirtualProtect(slot,sizeof(void*),old,&unused);
    return changed;
}
static void Toggle(bool want) {
    if (want==installed || rejected) return;
    if (!want) active.store(false,std::memory_order_release);
    if (want && !table && !Bind()) {
        rejected=true;
        Log("explosion flash: unsupported animated sprite layout");
        return;
    }
    void* orig[]={reinterpret_cast<void*>(render),reinterpret_cast<void*>(batch)};
    void* hooks[]={reinterpret_cast<void*>(&Draw),reinterpret_cast<void*>(&DrawBatch)};
    void** slots[]={table+11,table+13};
    for (int i=0;i<2;++i) {
        if (!Exchange(slots[i],want?orig[i]:hooks[i],want?hooks[i]:orig[i])) {
            rejected=true;
            if (want && i) Exchange(slots[0],hooks[0],orig[0]);
            Log("explosion flash: sprite renderer slot conflict");
            if (want) return;
        }
    }
    installed=want;
}
} // namespace

bool ExplosionFlashUnsupported() { return rejected; }

void ExplosionFlashBreak(int index) {
    if (active.load(std::memory_order_relaxed) && index>0 && index<int(_countof(breaks)))
        breaks[index].store(GetTickCount(),std::memory_order_relaxed);
}

void ExplosionFlashPump(bool live,unsigned mapEpoch) {
    if (rejected || (!live && !installed)) return;
    bool wanted=false;
    if (live) {
        for (int value : g_sceneView.flash) {
            if (value<100) { wanted=true; break; }
        }
    }
    if (!wanted && !installed) return;
    Toggle(wanted);
    if (!installed || !wanted || rejected) {
        if (epoch) { ClearSources();epoch=0; }
        return;
    }
    Snapshot next;
    next.count=0;
    memcpy(next.percent,g_sceneView.flash,sizeof(next.percent));
    if (epoch!=mapEpoch) {
        active.store(false,std::memory_order_release);
        ClearSources();
        epoch=mapEpoch;
    }
    // A launcher has its own root on every surface. It needs no entity sampling.
    bool shared=false;
    for (int i=1;i<6;++i) if (next.percent[i]<100) shared=true;
    if (shared && !g_hudVisibility.pauseSampling) Sample(next,GetTickCount());
    else if (trackedCount || lastProbe) ClearSources();
    if (TryAcquireSRWLockExclusive(&access)) {
        memcpy(current.percent,next.percent,sizeof(next.percent));
        current.count=next.count;
        memcpy(current.hints,next.hints,next.count*sizeof(Hint));
        ReleaseSRWLockExclusive(&access);
        active.store(true,std::memory_order_release);
    }
}
