"""Compile production clientux/killfeed code against the failure cases from the audit."""
import _fixture_paths
import tempfile
from pathlib import Path

from skeeto_core_paths import locate
from test_support.harness import CPP17, block, check_fixture, compile_cpp, compile_run, write_cpp

ROOT = Path(__file__).resolve().parents[2]


def read(name):
    return locate(name).read_text(encoding='utf-8-sig').replace('\r\n', '\n')


def function(source, signature):
    start = source.index(signature)
    end = source.index('{', start) + 1
    depth = 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end] + '\n'


def between(source, first, last):
    start = source.index(first)
    return source[start:source.index(last, start)]


def run(folder, name, code):
    cpp = write_cpp(folder / f'{name}.cpp', code)
    exe = folder / f'{name}.exe'
    compile_cpp([cpp], exe, flags=('/O2', '/MT', *CPP17), includes=[ROOT / 'src/skeeto/core'])
    check_fixture(exe)


PRELUDE = r'''#include <Windows.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "bus/helpers/skeeto_memread.h"
static void require(bool ok, const char* message) { if (!ok) { puts(message); exit(1); } }
static void Log(const char*, ...) {}
'''


def server_character(folder):
    source = read('skeeto_local_play.cpp')
    assert 'scan miss' not in source and 'bestDist' not in source, 'value scan must be gone'
    # The requested character, not the Zoey->Rochelle prop substitute, gates the write.
    assert 'LocalPlayWriteServerChar(se, prop);' in source
    assert 'LocalPlayWriteServerChar(se, useProp)' not in source
    run(folder, 'server_character', PRELUDE + r'''
int g_offSurvCharServer = -1;
static uintptr_t module = 0x1000;
static HMODULE MockModule(const char*) { return (HMODULE)module; }
#define GetModuleHandleA MockModule
static void* vtable[16];
static void* game = vtable;
static void* GetIface(const char*, const char*) { return &game; }
static bool IfaceAlive(void*) { return true; }
static void* VGet(void* p, int i) { return (*(void***)p)[i]; }
struct Table { uint8_t* props; int count; };
struct Class { const char* name; const void* table; const Class* next; };
static void Prop(uint8_t* at, int type, const char* name, int flags, const void* child, int offset) {
 memset(at, 0, 0x54); memcpy(at + 8, &type, 4); memcpy(at + 0x30, &name, 4);
 memcpy(at + 0x3C, &flags, 4); memcpy(at + 0x48, &child, 4); memcpy(at + 0x4C, &offset, 4);
}
static uint32_t edictFlags;
static void* LocalPlayEntityToEdict(void*) { return &edictFlags; }
''' + function(source, 'static int LocalPlaySendTableOffset') + function(source, 'static int LocalPlayServerCharOffset') \
        + function(source, 'static void LocalPlayWriteServerChar') + r'''
static void CheckWrites() {
 static uint8_t player[0x3000];
 int* slot = (int*)(player + 0x2BB4);
 for (int prop = 0; prop <= 3; ++prop) {
  *slot = -1; edictFlags = 0; LocalPlayWriteServerChar(player, prop);
  require(*slot == prop && edictFlags == 0x101, "0-3 are written and replicated");
 }
 const int rejected[] = { -1, 4, 5, 6, 7, 8 };
 for (int prop : rejected) {
  *slot = 2; edictFlags = 0; LocalPlayWriteServerChar(player, prop);
  require(*slot == 2 && !edictFlags, "4-7 never reach the server field");
 }
}
int main() {
 static uint8_t inner[0x54], outer[2 * 0x54];
 Prop(inner, 0, "m_survivorCharacter", 0, nullptr, 0x2BB0);
 Table innerTable{ inner, 1 };
 Prop(outer, 0, "m_survivorCharacter", 1 << 6, nullptr, 0); // exclude prop is not a field
 Prop(outer + 0x54, 6, "local", 0, &innerTable, 4);
 Table table{ outer, 2 };
 Class terror{ "CTerrorPlayer", &table, nullptr }, first{ "CBaseEntity", nullptr, &terror };
 static const Class* head = &first;
 static uint8_t code[6] = { 0xA1, 0, 0, 0, 0, 0xC3 };
 const void* headAt = &head; memcpy(code + 1, &headAt, 4);
 vtable[10] = code;
 require(LocalPlayServerCharOffset() == 0x2BB4, "nested SendTable offset");
 require(LocalPlayServerCharOffset() == 0x2BB4, "cached");
 CheckWrites();
 module = 0x2000; code[0] = 0x55;
 require(LocalPlayServerCharOffset() == -1, "module change drops the cache; unknown slot body is refused");
 code[0] = 0xA1; terror.name = "CTerrorPlayerResource";
 require(LocalPlayServerCharOffset() == -1, "missing class stays unresolved");
 terror.name = "CTerrorPlayer"; module = 0;
 require(LocalPlayServerCharOffset() == -1, "no server module");
 puts("PASS server survivor character offset comes from the server SendTable");
}
''')


def outline_edges(folder):
    pump = function(read('skeeto_clientux_scan.cpp'), 'void CampaignOutlinePump() {')
    head = pump[:pump.index('\tconst DWORD now = GetTickCount();')] + '}\n'
    run(folder, 'outline_edges', PRELUDE + r'''
static bool g_optCampaignTankPropOutline, g_optCampaignWitchOutline, g_optCampaignTankBodyOutline, g_optLaserSightOutline;
static int g_campaignOwnedCount, g_campaignDiscoverCursor, g_campaignLaserModelKey, clears, restores;
static DWORD g_campaignNextAt;
static unsigned g_campaignSeenEpoch;
static std::atomic<unsigned> g_campaignMapEpoch{ 1 };
static std::atomic_bool g_campaignRoundReset{ false };
static void* g_engine = &clears;
static bool inGame = true, loading = false;
static bool EngInGame() { return inGame; }
static bool EngDrawingLoading() { return loading; }
static bool HandleLookupUsable() { return true; }
static void CampaignOutlineClear(bool restore) { ++clears; restores += restore; g_campaignOwnedCount = 0; }
''' + head + r'''
int main() {
 g_campaignRoundReset = true;
 CampaignOutlinePump(); // every campaign outline off, nothing owned
 require(!g_campaignRoundReset && g_campaignSeenEpoch == 1, "edges consumed before the idle gate");
 g_campaignOwnedCount = 1; clears = 0; // a supply or interact scan acquires its first slot
 CampaignOutlinePump();
 require(!clears && g_campaignOwnedCount == 1, "first slot of the new map survives");
 g_campaignRoundReset = true; restores = 0; CampaignOutlinePump();
 require(restores == 1, "a real round reset in game still restores");
 loading = true; g_campaignOwnedCount = 1; g_campaignRoundReset = true; restores = 0; clears = 0;
 CampaignOutlinePump();
 require(clears == 1 && !restores, "no restore writes while loading");
 puts("PASS outline map/round edges");
}
''')


def listen_hooks(folder):
    source = read('skeeto_listen_local.cpp')
    production = ''.join(function(source, name) for name in (
        'static int __fastcall Hooked_ServerOnTakeDamage', 'void LocalNoFallUnhook()',
        'static bool LocalNoFallHookInstall()', 'void ListenLocalNoFallSync()',
        'static void LocalMeleeScriptTimingSync()', 'static bool ListenApplyDue'))
    run(folder, 'listen_hooks', PRELUDE + r'''
static DWORD tick = 1000;
static DWORD MockTick() { return tick; }
static HMODULE MockModule(const char*) { return (HMODULE)0x1000; }
#define GetTickCount MockTick
#define GetModuleHandleA MockModule
using ServerOnTakeDamageFn = int(__fastcall*)(void*, void*, void*);
static constexpr int kServerOnTakeDamageVmt = 1, kSpawnVmt = 0, kTakeDamageTypeOff = 0, kDmgFall = 32;
static std::atomic_bool g_localNoFallMapEdge{ false }, g_localNoFallHookActive{ false };
static bool g_localNoFallWanted; static int g_localNoFallTries; static DWORD g_localNoFallNext;
static void** g_localNoFallVt; static ServerOnTakeDamageFn g_origServerOnTakeDamage;
static bool g_optLocalNoFall = true, g_optLocalMeleeScriptTiming = true;
static std::atomic_bool g_localMeleeMapEdge{ false }, g_localMeleeHookActive{ false };
static bool g_localMeleeWanted; static int g_localMeleeTries; static DWORD g_localMeleeNext;
static uint8_t* g_localMeleeSwingFn;
static bool host = true; static int hostChecks;
static bool ListenDetectHost() { ++hostChecks; return host; }
static void* g_engine = &tick;
static bool EngInGame() { return true; }
static bool EngDrawingLoading() { return false; }
static int EngLocal() { return 1; }
static bool PtrCommitted(const void* p) { return p != nullptr; }
static bool IsExec(const void* p) { return p != nullptr; }
static bool VtProtectWrite(void** slot, void* value, void** previous) {
 if (previous) *previous = *slot; *slot = value; return true;
}
static int __fastcall Spawn(void*, void*, void*) { return 0; }
static int __fastcall Original(void*, void*, void*) { return 7; }
static void* vt[2] = { (void*)&Spawn, (void*)&Original };
static void* entity = vt;
static void* LocalPlayServerPlayer(int) { return &entity; }
static void LocalMeleeScriptTimingUnhook() {}
static bool LocalMeleeScriptTimingHookInstall() { return true; }
static bool g_listenDirty, g_listenMutated;
static int g_optLocalTick = 100, g_listenAppliedTick = 30;
static bool optsWanted = true, writesTick = false;
static bool ListenLocalOptsWanted() { return optsWanted; }
static bool ListenWhyWritesTick(const char*) { return writesTick; }
''' + production + r'''
static ServerOnTakeDamageFn chained;
static int __fastcall Overlay(void* self, void* edx, void* info) { return chained(self, edx, info); }
static int Damage(int bits) { return ((ServerOnTakeDamageFn)vt[1])(&entity, nullptr, &bits); }
int main() {
 ListenLocalNoFallSync();
 require(Damage(kDmgFall) == 1 && Damage(0) == 7, "hooked: blocks fall damage only");
 chained = (ServerOnTakeDamageFn)vt[1]; vt[1] = (void*)&Overlay;
 g_optLocalNoFall = false; ListenLocalNoFallSync();
 require(Damage(kDmgFall) == 7 && Damage(0) == 7, "overlaid then disabled: damage passes to the original");
 g_optLocalNoFall = true; ListenLocalNoFallSync();
 require(vt[1] == (void*)&Overlay && g_origServerOnTakeDamage == &Original, "no reinstall over the chain");
 require(Damage(kDmgFall) == 1 && Damage(0) == 7, "re-enabled through the existing chain");
 g_localNoFallMapEdge = true; ListenLocalNoFallSync();
 require(Damage(kDmgFall) == 1 && Damage(0) == 7, "map edge keeps the chain");
 vt[1] = (void*)chained; g_optLocalNoFall = false; ListenLocalNoFallSync();
 require(vt[1] == (void*)&Original && !g_localNoFallVt, "clean unhook once on top again");

 host = false; g_optLocalNoFall = true; hostChecks = 0;
 for (int i = 0; i < 100; ++i, tick += 5) ListenLocalNoFallSync();
 require(hostChecks == 1, "non-host no-fall host check throttled");
 hostChecks = 0;
 for (int i = 0; i < 100; ++i, tick += 5) LocalMeleeScriptTimingSync();
 require(hostChecks == 1, "non-host melee host check throttled");

 int applies = 0;
 for (int i = 0; i < 30; ++i, tick += 100) applies += ListenApplyDue(tick);
 require(applies == 3, "queued tick change retries at 1 Hz");
 g_listenDirty = true; require(ListenApplyDue(tick), "dirty is immediate");
 g_listenDirty = false; writesTick = true;
 require(ListenApplyDue(tick + 1), "map change window is not slowed");
 writesTick = false; g_optLocalTick = 0;
 require(ListenApplyDue(tick + 2), "other unapplied options keep the pump rate");
 g_listenMutated = true; require(!ListenApplyDue(tick + 3), "applied state does not retry");
 puts("PASS no-fall chain, host check throttle and tick retry rate");
}
''')


def killfeed_preview(folder):
    source = read('skeeto_killfeed_mod.cpp')
    body = between(source, '\tconst bool cs2 = KillFeedStyleCs2();', '\tconst int fontPx = HudScalePx(17, sc);\n\tstatic SurfOwnedHudFont classicFont;')
    run(folder, 'killfeed_preview', PRELUDE + r'''
''' + function(source, 'struct KillFeedStreak') + r''';
static KillFeedStreak g_kfStreaks[65]{};
struct KillFeedRow { wchar_t atk[20], vic[20]; int wep, vicKind; bool hs, localAtk, chargeBreak;
 int atkTeam, vicTeam, atkSlot, atkUid, streakOrdinal; unsigned streakId; DWORD chargeBorn, born; char wepKey[32]; float y; };
static constexpr int kKillFeedMax = 8, kKfRifle = 1, kKfMelee = 2, kKfSmg = 3, kKfSniper = 4, kKfShotAuto = 5,
 kKfShotPump = 6, kKfVicHunter = 1, kKfVicWitch = 2, kKfVicSmoker = 3, kKfVicCharger = 4, kKfVicSpitter = 5,
 kMenuPageKillFeed = 1;
static constexpr DWORD kKillFeedCs2HoldLocalMs = 1, kKillFeedCs2OutMs = 1, kKillFeedLifeMs = 1, kKillFeedOutMs = 1;
static KillFeedRow g_killFeed[kKillFeedMax]; static int g_killFeedN;
#include "killfeed/skeeto_killfeed_settings.h"
const KillFeedSettings g_feed{true};
const KillFeedSettings& g_killFeedSettings = g_feed;
static bool KillFeedStyleCs2() { return true; }
static DWORD SkeetoAnimationMs() { return 5000; }
static int KillFeedCs2Alpha(const KillFeedRow&, DWORD) { return 0; }
static bool HudLayoutPeer(bool, int) { return false; }
static const char* KillFeedPreviewWepKey(int) { return ""; }
static int painted;
static void KillFeedPaintCs2(KillFeedRow*, int, bool, int, int, int) { painted = g_kfStreaks[1].count; }
static void Paint() {
 const bool preview0 = true; bool preview = preview0; KillFeedRow show[kKillFeedMax]{}; int n = 0, sw = 800, sh = 600, sc = 100;
''' + body + r'''}
int main() {
 g_kfStreaks[1] = { 42, 17, 9, 123, 100, 0, false };
 const KillFeedStreak before = g_kfStreaks[1];
 Paint();
 require(painted == 5, "preview still shows its sample streak");
 require(!memcmp(&before, &g_kfStreaks[1], sizeof(before)), "live streak preserved");
 puts("PASS killfeed preview keeps the listen host streak");
}
''')


def client_perf(folder):
    force = read('skeeto_force_cvars.cpp')
    guard = read('skeeto_crash_guard_runtime.cpp')
    menu = read('skeeto_crash_guard_menu.cpp')
    pages = read('skeeto_crash_guard_menu.h')
    memory = read('skeeto_memory_hud.cpp')
    world = read('skeeto_world_lifecycle.cpp')
    map_apply = between(function(world, 'void ClientUxApplyMapStableCvars() {'), 'ClientUxApplyForceCvars(true);', 'ClientUxApplyDirectorHud(true);')
    production = '\n'.join((
        between(guard, 'bool g_cacheOffloadLaunch = false;', 'const wchar_t* CacheOffloadStateName('),
        between(guard, 'static DWORD g_crashGuardClearDecalsLastAt', 'static void CrashGuardClearDecalsPump()'),
        between(pages, 'enum class CrashGuardMenuAction', 'void CrashGuardHubMenuPaint('),
        between(force, 'struct ClientPerfEntry {', 'static bool ClientUxMeleeSwingWritable()'),
        function(memory, 'void MemoryHudRequestManualClear()'),
        function(memory, 'void MemoryHudCancelAutoClear()'),
        function(guard, 'static void CrashGuardClearDecalsPump()'),
        function(guard, 'void CacheOffloadGamePump()'),
        function(guard, 'void CacheOffloadRequestReport()'),
        function(guard, 'void SkCmd_CacheStatus('),
        function(menu, 'bool CrashGuardHubMenuKey('),
        function(read('skeeto_client_convenience_menu.cpp'), 'bool ForceCvarMenuKey('),
        function(menu, 'bool CrashGuardHubMenuAdjust('),
        'static void ApplyMap() {' + map_apply.split('ClientUxApplyForceCvars(true);')[1] + '}',
    ))
    write_cpp(folder / 'perf_guard.inc', production)
    write_cpp(folder / 'skeeto_version.generated.h', '#define SKEETO_VERSION_W L"TEST"\n')
    exe = folder / 'perf_guard.exe'
    compile_cpp([Path(__file__).with_name("test_perf_guard.cpp"),
                 locate("skeeto_client_perf_menu.cpp"),
                 locate("skeeto_ui_text.cpp"),
                 locate("skeeto_perf_guard_settings.cpp"),
                 locate("skeeto_client_visual_settings.cpp"),
                 locate("skeeto_settings_registry.cpp"),
                 locate("skeeto_settings_fields.cpp"),
                 locate("skeeto_hud_layout.cpp")],
                exe, flags=('/O2', '/MT', *CPP17, '/FItest_support/hud_layout_clock.h'),
                includes=[folder, ROOT / 'src/skeeto/core'])
    check_fixture(exe)


def acid_visibility(folder):
    source = read('skeeto_acid_outline.cpp')
    engine = read('skeeto_engine_trace.cpp')
    run(folder, 'acid_visibility', PRELUDE + r'''
#include <algorithm>
#include <cmath>
#include "shared/skeeto_trace_types.h"
''' + between(source, 'static constexpr int kAcidOutlineMaxPools', 'static_assert(kAcidOutlineColorCount') + \
    between(source, 'struct AcidOutlineNode {', 'static unsigned long long g_acidOutlineGeomHash') + \
    between(source, 'struct AcidCoveredArc {', 'static bool AcidOutlineFillPool(') + r'''
int g_optClientAcidOutlineWidth=1, g_optClientAcidOutlineColor=0;
std::atomic_bool g_run{true};
bool g_acidOutlineResolveOk=true, eye=true;
int blocked=0, lines=0, traces=0;
bool AcidOutlineWanted(){return true;}
float pawn[2][3] = {{0,0,0}, {1,1,1}};
void* g_entlist = pawn;
int g_offOrigin = 0, g_offViewOffset = -1, viewer = 1;
int EngLocal(){return eye ? viewer : 0;}
void* EntGet(int id){return pawn[id-1];}
''' + function(read('skeeto_engine_view.cpp'), 'bool LocalEyePos(') + r'''
bool SurfGetScreenSize(int* w,int* h){*w=*h=100;return true;}
COLORREF AcidOutlineColorRgb(int){return 0;}
bool EngWorldToScreen(const float* p,float* x,float* y,int,int,float* = nullptr){*x=p[0];*y=p[1];return true;}
void SurfColor(int,int,int,int){}
int edges[64][2];
void SurfThickLine(int x,int,int end,int,int){
    if(lines%2 && lines<128){edges[lines/2][0]=x;edges[lines/2][1]=end;}
    ++lines;
}
''' + between(engine, 'struct TraceFilterSkip {', 'struct TraceFilterSkip2 {') + r'''
// Model a solid observer hull enclosing the ray origin. Only the engine
// collision query is simulated; the ray, filter and local eye are production.
static int door;
static void* g_trace = &door;
static void __fastcall Trace(void*, void*, const TraceRayPod* ray, unsigned mask, TraceFilterSkip* filter, void* raw){
    ++traces;
    auto* hit=static_cast<TraceResultPod*>(raw);
    require(ray->start.z==pawn[viewer-1][2]+62.f, "eye sampled from viewer");
    require(filter->GetTraceType()==0 && filter->ShouldHitEntity(&door,mask)
         && (mask & kContentsMoveable) && (mask & kContentsSolid), "walls and doors still block");
    const float x=ray->start.x+ray->delta.x;
    hit->fraction = (blocked==20 ? (x>=18 && x<=22) : x==blocked) ? .999f : 1.f;
    hit->startsolid = filter->ShouldHitEntity(EntGet(viewer),mask) || blocked==-2;
    hit->allsolid = blocked==-3;
}
static void* VGet(void*,int){return (void*)&Trace;}
static bool IsExec(void*){return blocked!=-1;}
''' + function(engine, 'bool EngTraceLine(') + function(source, 'static bool AcidPointVisible(') + function(source, 'void ClientUxAcidOutlinePaint() {') + r'''
void paint(int wall,int expected){
    blocked=wall;lines=traces=0;
    ClientUxAcidOutlinePaint();
    require(lines==expected,"acid stroke and shadow visibility");
}
void closed(){
    require(g_acidOutlineSegN>0,"pool still has a perimeter");
    for(int i=0;i<g_acidOutlineSegN;++i){
        const auto& a=g_acidOutlineSegs[i];
        bool joined=false;
        for(int j=0;j<g_acidOutlineSegN;++j){
            const auto& b=g_acidOutlineSegs[j];
            if(a.bx==b.ax && a.by==b.ay && a.bz==b.az) joined=true;
        }
        require(joined,"exposed arcs must share exact endpoints");
    }
}
void geometry(){
    auto& p=g_acidOutlinePools[0]; g_acidOutlinePoolN=1;
    p.n=2; p.nodes[0]={0,0,0};p.nodes[1]={60,0,0};
    AcidOutlineRebuildWorldSegs(75);closed();
    int cuts=0;
    for(int i=0;i<g_acidOutlineSegN;++i){
        auto& s=g_acidOutlineSegs[i];
        if(s.ax==30 && fabsf(fabsf(s.ay)-sqrtf(75*75-30*30))<.001f)++cuts;
        require(hypotf(s.ax,s.ay)>=74.99f && hypotf(s.ax-60,s.ay)>=74.99f,"no interior chords");
    }
    require(cuts==2,"two exact circle crossings");
    const int pairSegments=g_acidOutlineSegN;
    p.n=3; p.nodes[2]={11,64,10};
    AcidOutlineRebuildWorldSegs(75);closed();
    // A overlaps B, B overlaps C, but the 24-unit rise keeps A and C on separate layers.
    // A pairwise height test leaves two dangling endpoints on this corner.
    p.nodes[1]={60,0,12}; p.nodes[2]={60,60,24};
    for(int order=0;order<3;++order){
        AcidOutlineRebuildWorldSegs(75);closed();
        int upper=0;
        for(int i=0;i<g_acidOutlineSegN;++i)
            if(g_acidOutlineSegs[i].center[2]==24+kAcidOutlineLift)++upper;
        require(upper==kAcidOutlineSegs && g_acidOutlineSegN==upper+pairSegments,
                "join one step without bridging floors");
        std::rotate(p.nodes,p.nodes+1,p.nodes+3);
    }
    p.nodes[2]={500,0,-10};
    AcidOutlineRebuildWorldSegs(75);closed();
    require(g_acidOutlineSegN==pairSegments+kAcidOutlineSegs,"distant low pool must not split a local step");
    p.n=2;p.nodes[1]={0,0,0};
    AcidOutlineRebuildWorldSegs(75);closed();require(g_acidOutlineSegN==20,"duplicate nodes draw once");
    p.nodes[1].z=120;
    AcidOutlineRebuildWorldSegs(75);closed();require(g_acidOutlineSegN==40,"different floors do not trim each other");
    p.n=64;
    for(int i=0;i<p.n;i++)p.nodes[i]={(float)(200*i),0,0};
    AcidOutlineRebuildWorldSegs(75);require(g_acidOutlineSegN==kAcidOutlineSegCap,"geometry is bounded");
}
int main(){
    geometry();
    g_acidOutlineSegN=2;
    g_acidOutlineSegs[0]={10,10,3,20,10,3,{15,15,3}};
    g_acidOutlineSegs[1]={20,10,3,30,10,3,{15,15,3}};
    paint(0,4); require(traces==4,"reuse shared node and vertex");
    paint(15,0); require(traces==1,"hidden source suppresses protruding edges");
    paint(30,4); require(edges[1][1]<30,"do not draw a blocked endpoint");
    paint(20,4);
    require(edges[0][0]==10 && edges[0][1]==18 && edges[1][0]==23 && edges[1][1]==30,
            "retain both visible portions without crossing the obstacle");
    paint(-1,0); paint(-2,0); paint(-3,0);
    viewer=2; paint(0,4);
    eye=false; paint(0,0); require(!traces,"missing eye");
    eye=true;g_acidOutlineSegN=40;
    for(int i=2;i<40;++i)g_acidOutlineSegs[i]=g_acidOutlineSegs[0];
    paint(20,32); require(traces<=1+2*40+48,"partial visibility has a hard trace budget");
}
''')


def pin_writes(folder):
    src = read('skeeto_skt_cvar.cpp')
    code = PRELUDE + r'''
#include <shlobj.h>
#include <cassert>
#include "clientux/system/skeeto_skt_cvar.h"
constexpr int SKT_PATH_CAP = 512;
struct CvarValueSnapshot { int value; };
static bool g_optSktCvarRemember=true;
static std::atomic_bool g_run{true};
static const wchar_t* directory;
static const wchar_t* EscUiConfigDirectory(){return directory;}
static DWORD tick=1000;
#define GetTickCount() tick
static int live=7;
static void* CvarFind(const char*){return &live;}
static bool SktCvarRestore(void*, const char*, const CvarValueSnapshot& value){
    live=value.value;
    return true;
}
// Stop the real writer between claiming the snapshot and writing its rows.
static HANDLE started, resume;
static FILE* GateOpen(const wchar_t* path,const wchar_t* mode){
    if (started && mode[0]==L'w'){
        SetEvent(started);
        assert(WaitForSingleObject(resume,5000)==WAIT_OBJECT_0);
    }
    return _wfopen(path,mode);
}
#define _wfopen GateOpen
static bool SktCvarNameOk(const char*);
static bool SktCvarPinValueOk(const char*);
'''
    code += (between(src, 'struct SktCvarSlot {', '// Table stays process-lifetime.')
            + function(src, 'static bool SktCvarNameOk(const char* s) {')
            + function(src, 'static bool SktCvarPinValueOk(const char* value) {')
            + src[src.index('void SktCvarPinPath('):].replace(function(src, 'void SktCvarApplyLoaded() {'), '') + r'''
static void Reload(const char* expected){
    g_sktCvarN=0;
    g_sktCvarPinsLoaded=false;
    SktCvarEnsureLoaded();
    assert(g_sktCvarN==(expected?1:0));
    if (expected) {
        assert(!strcmp(g_sktCvarSlots[0].name,"volume"));
        assert(!strcmp(g_sktCvarSlots[0].desired,expected));
    }
}
static void Queue(const char* value) {
    SktCvarRemember("volume",nullptr,value);
    tick+=400;
}
static DWORD WINAPI DiskWriter(void*) { SktCvarWritePinJob(); return 0; }
int wmain(int argc,wchar_t** argv) {
    assert(argc==2); directory=argv[1];
    wchar_t path[SKT_PATH_CAP]{};
    SktCvarPinPath(path,SKT_PATH_CAP);
    CvarValueSnapshot before{2};
    SktCvarRemember("volume",&before,"0.55",true);
    SktCvarWritePinJob();
    assert(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES); // debounce
    tick+=400; SktCvarWritePinJob();
    SktCvarClearPins(); assert(live==2);
    SktCvarWritePinJob(); Reload(nullptr);
    Queue("0.55"); SktCvarClearPins();
    g_run=false; SktCvarWritePinJob(); Reload(nullptr); g_run=true;
    Queue("0.7"); SktCvarClearPins(); SktCvarRemember("volume",nullptr,"0.6");
    g_run=false; SktCvarWritePinJob(); Reload("0.6"); g_run=true; // shutdown before debounce

    SktCvarRemember("volume",nullptr,"0.9");
    SktCvarToggleRemember(); tick+=400; SktCvarWritePinJob();
    SktCvarToggleRemember(); SktCvarWritePinJob(); Reload("0.6"); // cancelled edit
    SktCvarClearPins(); SktCvarRemember("volume",nullptr,"0.7");
    SktCvarToggleRemember(); SktCvarWritePinJob();
    assert(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES); // clear survives cancellation
    SktCvarToggleRemember(); SktCvarWritePinJob();

    for (int saveAgain=0;saveAgain<2;++saveAgain) {
        Queue("0.55");
        started=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        resume=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        HANDLE worker=CreateThread(nullptr,0,DiskWriter,nullptr,0,nullptr);
        assert(WaitForSingleObject(started,5000)==WAIT_OBJECT_0);
        SktCvarClearPins();
        SktCvarToggleRemember(); SktCvarToggleRemember();
        assert(g_sktCvarN==0); // re-enable while the old file is still on disk
        if (saveAgain) { Queue("0.33"); Queue("0.44"); }
        SetEvent(resume);
        assert(WaitForSingleObject(worker,5000)==WAIT_OBJECT_0);
        CloseHandle(worker); CloseHandle(resume); CloseHandle(started); started=nullptr;
        FILE* f=_wfopen(path,L"rb"); char line[64]{};
        assert(f && fgets(line,64,f) && !strcmp(line,"volume=0.55\n"));
        fclose(f);
        SktCvarWritePinJob();
        Reload(saveAgain?"0.44":nullptr);
    }
    // A pre-map edit should include earlier pins in the new snapshot.
    SktCvarRemember("other",nullptr,"1");
    tick+=400; SktCvarWritePinJob();
    g_sktCvarN=0; g_sktCvarPinsLoaded=false; SktCvarEnsureLoaded();
    assert(g_sktCvarN==2 && !strcmp(g_sktCvarSlots[0].desired,"0.44"));
    assert(!strcmp(g_sktCvarSlots[1].name,"other") && !strcmp(g_sktCvarSlots[1].desired,"1"));
}
''')
    compile_run(code, folder, libs=['shell32.lib'])


def tongue_dodge(folder):
    resource = read('skeeto_player_resource.cpp')
    shared = ''.join(function(resource, 'bool ' + name + '(')
                     for name in ('TabPrCanCheckIdleOwner', 'TabPrOwnIdleBot'))
    code = (Path(__file__).with_name('test_tongue_dodge.cpp')).read_text(encoding='utf-8')
    run(folder, 'tongue_dodge', code.replace('// Player resource functions', shared))


def main():
    with tempfile.TemporaryDirectory(prefix='skeeto-clientux-audit-') as tmp:
        folder = Path(tmp)
        tongue_dodge(folder)
        server_character(folder)
        outline_edges(folder)
        acid_visibility(folder)
        listen_hooks(folder)
        killfeed_preview(folder)
        client_perf(folder)
        pin_writes(folder)


if __name__ == '__main__':
    main()
