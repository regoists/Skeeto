"""Exercise the x86 source classifier and both production sprite draw paths offline."""
import _fixture_paths
import tempfile
from pathlib import Path
from test_support.harness import compile_run

TEST = r"""
#include "view/skeeto_explosion_flash.cpp"
#include <cassert>

std::atomic_bool g_run{true};
SceneViewSettings g_sceneView{};
#include "test_support/hud_visibility.h"
int g_offOrigin=4,g_offModelIndex=16;
void* g_entlist=nullptr;
struct Prop { int pad; explosion::Point origin; short model; };
static Prop prop{0,{120,30,90},9};
static bool alive=true;
static int serial=1;
static const char* cls="CPhysicsProp";
int EntHighestIndex(){return 1;}
int EntGetRefHandle(void*){return (serial<<12)|1;}
void* EntFromHandleStrict(int h){return alive && h==EntGetRefHandle(&prop)?&prop:nullptr;}
void* EntGet(int i){return alive && i==1?&prop:nullptr;}
const char* EntNetClassName(int){return cls;}
const char* WeaponEntModelNameDirect(int){return "models/props_industrial/barrel_fuel.mdl";}
bool IsExec(void*){return false;}
void Log(const char*,...){}

struct alignas(16) Fake {
    unsigned char data[0x320]{};
    template<class T> void put(int off,T v){memcpy(data+off,&v,sizeof(v));}
    void name(const char* n){put(0x48,this);put(0x2f8,n);}
};
static float expected;
static int draws;
static void Check(void* p) {
    float* values=nullptr;
    assert(Read(p,0xf0,values));
    for(int i=0;i<4;++i) assert(fabs(values[i]-expected)<0.0001f);
    ++draws;
}
struct Dummy {
    void RenderOne(void*,void* p,const void*,void*){Check(p);}
    void RenderMany(void* p,void*,void*,void*,int a,int b,int c){assert(a==9&&b==1&&c==3);Check(p);}
};
int main(){
    using namespace explosion;
    Dummy obj;
    auto r=&Dummy::RenderOne;auto b=&Dummy::RenderMany;
    static_assert(sizeof(r)==sizeof(render)&&sizeof(b)==sizeof(batch));
    memcpy(&render,&r,sizeof(render));memcpy(&batch,&b,sizeof(batch));
    for(int n:g_sceneView.flash)assert(n==100);
    ExplosionFlashPump(true,1);assert(!installed&&!active);
    Fake root{},mid{},leaf{};
    Point cp={120,30,90};
    root.put(0x64,1);root.put(0x68,&cp);
    leaf.put(0x8c,&mid);mid.put(0x8c,&root);
    mid.name("weapon_pipebomb");
    alignas(16) float alpha[32];
    for(float& x:alpha)x=0.8f;
    leaf.put(0xf0,alpha);leaf.put(0x150,4);leaf.put(0x30,4);
    active=true;
    auto verify=[&](const char* effect,const char* child,int pct){
        root.name(effect);leaf.name(child);expected=(float)(0.8*pct/100.0);
        int before=draws;
        Draw(&obj,nullptr,nullptr,&leaf,nullptr,nullptr);
        DrawBatch(&obj,nullptr,&leaf,nullptr,nullptr,nullptr,9,1,3);
        float* after=nullptr;
        assert(Read(&leaf,0xf0,after)&&after==alpha&&draws==before+2);
        for(float x:alpha)assert(x==0.8f);
    };
    const char* flash="weapon_pipebomb_child_flash";
    for(int i=0;i<6;++i)current.percent[i]=i*15;
    // Check all 21 menu steps on both render paths, including stock bypass.
    for(int pct=0;pct<=100;pct+=5) {
        current.percent[Launcher]=pct;
        verify("weapon_grenadelauncher","weapon_grenade_flash",pct);
    }
    current.percent[Launcher]=0;
    verify("weapon_grenadelauncher","weapon_grenade_flash",0);
    verify("weapon_grenadelauncher_dirt",flash,0);
    verify("weapon_grenadelauncher_water","weapon_pipebomb_child_flash_screen",0);
    verify("weapon_grenadelauncher_backup","weapon_grenade_flash_mod",0);
    verify("weapon_pipebomb",flash,100);
    current.count=1;
    for(int i=1;i<=5;++i){
        current.hints[0]={cp,GetTickCount(),Source(i),true};
        if (i==Gas) {
            leaf.put(0x30,24);
            verify("molotov_explosion","molotov_explosion_child_glow",75);
            leaf.put(0x30,4);
        } else {
            verify("weapon_pipebomb",flash,i*15);
            verify("weapon_pipebomb_water","weapon_pipebomb_child_flash_mod",i*15);
            verify("weapon_pipebomb_dirt","weapon_pipebomb_child_flash_screen",i*15);
        }
    }
    current.hints[0]={cp,GetTickCount(),Oxygen,true};
    verify("weapon_pipebomb","weapon_pipebomb_blinking_light",100);
    verify("weapon_pipebomb","weapon_pipebomb_child_smoke",100);
    verify("weapon_pipebomb","weapon_pipebomb_child_sparks",100);
    verify("molotov_explosion","molotov_explosion_child_glow",100);
    verify("custom_map",flash,100);
    current.hints[1]={cp,GetTickCount(),Propane,true};current.count=2;
    verify("weapon_pipebomb",flash,100);
    current.hints[1].broken=false;
    verify("weapon_pipebomb",flash,45);
    current.hints[0].time-=500;current.hints[1].position.x+=150;
    verify("weapon_pipebomb",flash,100);
    leaf.put(0x150,0);
    current.percent[0]=55;verify("weapon_grenadelauncher","weapon_grenade_flash",55);
    leaf.put(0x30,33);verify("weapon_grenadelauncher","weapon_grenade_flash",100);
    leaf.put(0x30,4);active=false;
    verify("weapon_grenadelauncher","weapon_grenade_flash",100);
    // Use the production Paint sampler, serial resolver and event bridge.
    g_entlist=&prop;
    for (const char* type : {"CPipeBombProjectile","CPropaneTank","COxygenTank","CPhysicsProp","CGasCan"}) {
        cls=type;ClearSources();alive=true;
        Snapshot data{};
        const DWORD now=GetTickCount();
        lastProbe=now-20;
        Sample(data,now);
        assert(data.count==1 && trackedCount==1);
        const Source original=data.hints[0].source;
        assert(original==Identify(1)&&original!=Unresolved);
        active=true;
        ExplosionFlashBreak(1);
        data.count=0;Sample(data,now+1);
        assert(data.count>=1 && data.hints[0].broken);
        ++serial;prop.origin.x+=200;data.count=0;
        Sample(data,now+2);
        assert(!trackedCount && data.count && data.hints[0].position.x==120);
        alive=false;data.count=0;Sample(data,now+500);
        assert(data.count==0);
        prop.origin.x=120;
    }
    ClearSources();
    assert(!trackedCount&&!lastProbe);
    active=false;g_entlist=nullptr;
    printf("PASS %d sorted/batched flash draws, six sources, alpha rollback and isolation\n",draws);
}
"""
if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="skeeto-flash-") as folder:
        compile_run(TEST, Path(folder))
