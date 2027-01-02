"""MSVC x86 fixtures for production throwable gates, cache and drawing bounds.

Extract the actual functions; engine/input/draw boundaries are counted stubs.
Analytic sweeps exercise the real predictor separately from the Paint lifecycle.
This does not measure native TraceRay cost or in-game FPS.

With full history, --source-ref 33ce5646 --case unaccepted-release reproduces
the pre-fix release. The same case passes on the last monolith at 09fc8d18.
"""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, compile_cpp, write_cpp, check_fixture
import argparse
import re
import subprocess
import tempfile

import sys

ROOT = Path(__file__).resolve().parents[2]
from skeeto_core_paths import CORE, locate

# Historical revisions with the whole preview implementation predate the bus/ layout.
BASELINE_PROXY = "src/skeeto/core/skeeto_proxy.cpp"


def function(source: str, name: str) -> str:
    # These private functions contain no braces in string literals.
    match = re.search(r"^(?:static )?[^\n]+\b" + name + r"\([^;]*?\)\s*\{", source, re.M)
    if not match:
        raise AssertionError(f"missing production function: {name}")
    depth = 1
    cursor = source.index("{", match.start()) + 1
    while depth:
        depth += (source[cursor] == "{") - (source[cursor] == "}")
        cursor += 1
    return source[match.start():cursor] + "\n"


PRELUDE = r'''
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstddef>
#include <string>
'''

# The historical monolith used four individual globals. Exercise it through
# the same input sequences as the current owner for --source-ref red runs.
LEGACY = r'''
using DWORD = uint32_t;
using LONG = int32_t;
constexpr int VK_LBUTTON = 1;
enum { kThrowStyleClassic, kThrowStyleBeam, kThrowStyleHelix, kThrowStyleTunnel, kThrowStyleCount };
static struct { bool enabled, onAttack; int style, hz; } s_throwLand{true, true, LEGACY_STYLE, 0};
static bool& g_optClientThrowLand = s_throwLand.enabled;
static bool& g_throwLandOnAttack = s_throwLand.onAttack;
static int& g_throwLandStyle = s_throwLand.style;
static int& g_throwLandHz = s_throwLand.hz;
static std::atomic_bool g_throwLandReset{true};
static std::atomic<DWORD> g_spawnQuietUntil{0};
'''

HEADERS = r'''
#include "clientux/system/skeeto_throw_land.h"
#include "menu/shell/skeeto_menu_page.h"
#include "settings/skeeto_settings_registry.h"
#define GetTickCount FixtureTick
#define GetAsyncKeyState FixtureButton
'''

STUBS = r'''
constexpr int kThrowPathMax = 128;
constexpr DWORD kThrowLingerMs = 4000;
constexpr int kHazMolotov = 1, kHazBileGround = 2;
#include "test_support/hud_visibility.h"
static bool g_menuVisible = false, g_menuParked = false;
static std::atomic_bool g_run{true}, g_paintInGame{true};
static std::atomic<DWORD> g_paintLastDtMs{8};
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{0}, {0}, {-1}, {-1}};
const PaintLocalPawn& g_paintPawn = testPawn;
static void* g_trace = (void*)1;
static void* g_entlist = (void*)1;
static DWORD tick = 10000;
static unsigned epoch = 1;
static bool pressed = false, classReady = true, failPrediction = false, eyeReady = true;
static bool hazardWanted = false, quiet = false, feature = true;
static float angle = 0.f, nativeGravity = 800.f;
struct Counts { unsigned polls=0, views=0, inputs=0, classes=0, sims=0, projects=0, lines=0, fills=0, hazards=0, hazardChecks=0; };
static Counts calls;
struct Pawn { int weapon; float origin[3], view[3], velocity[3]; };
static Pawn pawn{3, {0.f,0.f,0.f}, {0.f,0.f,64.f}, {0.f,0.f,0.f}};
struct Weapon { float throwTime; };
static Weapon weapons[16]{};
static bool weaponMissing = false;
static int g_offThrowTime = offsetof(Weapon,throwTime);
static int g_handleLookupState = 1;
static int g_offActiveWeapon = offsetof(Pawn,weapon), g_offOrigin = offsetof(Pawn,origin);
static int g_offViewOffset = offsetof(Pawn,view), g_offAbsVelocity = offsetof(Pawn,velocity);
static unsigned GetTickCount() { return tick; }
static unsigned SkeetoAnimationMs() { return tick; }
static short GetAsyncKeyState(int) { ++calls.polls; return pressed ? (short)0x8000 : 0; }
static bool IdleSwapHudQuietActive() { return quiet; }
static bool SkeetoFeaturesOn() { return feature; }
static unsigned SiDamageEpoch() { return epoch; }
static int EngLocal() { return 1; }
static void* EntGet(int index) { return index == 1 ? (void*)&pawn : (index > 1 && index < 16 ? (void*)&weapons[index] : nullptr); }
static void* EntFromHandle(int handle) { return weaponMissing ? nullptr : EntGet(handle); }
static bool EntReadable(void* p) { return p != nullptr; }
template<class T> static bool EntRead(const void* p,int off,T* out) {
    if (!p || off < 0) return false;
    std::memcpy(out,(const char*)p+off,sizeof(T));return true;
}
static bool EntReadBlock(const void* p,int off,void* out,size_t n) {
    ++calls.inputs;
    if (!p || off < 0 || !eyeReady) return false;
    std::memcpy(out,(const char*)p+off,n);return true;
}
static int EntIndexFromHandle(int handle) { return handle & 0xFFF; }
static const char* EntNetClassName(int index) {
    ++calls.classes;
    if (!classReady) return nullptr;
    switch(index) { case 1:return "CTerrorPlayer";case 3:return "CMolotov";case 4:return "CVomitJar";case 5:return "CPipeBomb";default:return "CRifle"; }
}
static void EngGetViewAngles(float* a) { ++calls.views; a[0]=0;a[1]=angle;a[2]=0; }
static bool LocalEyePos(float* eye) { ++calls.inputs;std::memcpy(eye,pawn.view,12);return eyeReady; }
static bool HazHudThrowNotifyWanted() { ++calls.hazardChecks;return hazardWanted; }
static void HazHudOnThrow(int,const float*,float) { ++calls.hazards; }
static bool MenuEnsureSurf() { return true; }
static bool SurfGetScreenSize(int* w,int* h) { *w=1280;*h=1080;return true; }
static void Log(const char*,...) {}
static bool EngWorldToScreen(const float* p,float* x,float* y,int,int,float* = nullptr) {
    ++calls.projects;*x=p[0];*y=p[1];return p[2]>=0;
}
static void SurfColor(int,int,int,int) {}
static void SurfLine(int,int,int,int) { ++calls.lines; }
static void SurfFill(int,int,int,int) { ++calls.fills; }
static bool ClientUxPredictThrowLand(int,void*,const float* eye,const float*,const float*,
    float* land,float path[][3],int* n,float* flight) {
    ++calls.sims;*n=0;*flight=0;
    if (failPrediction) return false;
    std::memcpy(path[0],eye,12);
    path[1][0]=150;path[1][1]=100;path[1][2]=1;
    std::memcpy(land,path[1],12);*n=2;*flight=0.6f;return true;
}
static void* CvarFind(const char*) { return (void*)1; }
static bool CvarReadPair(void*,int* n,float* f) { *f=nativeGravity;*n=(int)nativeGravity;return true; }
'''

# Replace engine lookups and the actual sweep, but exercise the production filter,
# broad phase, substeps, impact response, and flight clock together.
PREDICT_STUBS = r'''
static float fuseSeconds, wallX;
static bool fuseVisible, playerInPath;
static void* CvarFind(const char* key) {
    return fuseVisible && !strcmp(key,"pipe_bomb_timer_duration") ? &fuseSeconds : nullptr;
}
static bool CvarReadPair(void* cv,int*,float* out) { *out=*(float*)cv; return true; }

static const int g_offThrowCollisionGroup = -1;
static bool IsCommonInfectedClass(const char* name) { return !strcmp(name,"Infected"); }
static int ClientUxThrowEntityIndex(void* ent) { return ent == EntGet(1) ? 1 : 0; }
static void* VGet(void*,int) { return g_trace; }
static bool IsExec(void*) { return true; }
static void AngleVectors(float pitch,float,float* forward) {
    pitch*=3.14159265f/180.f;
    forward[0]=cosf(pitch);forward[1]=0;forward[2]=-sinf(pitch);
}
static std::atomic<DWORD> g_renderProbeUntil{0};
static int g_renderProbeQpcFreq=0;
struct LARGE_INTEGER { long long QuadPart; };
static void QueryPerformanceCounter(LARGE_INTEGER*) {}
struct TraceResultPod {
    float fraction=1.f,endpos[3]{},planeNormal[3]{};
    bool startsolid=false,allsolid=false;
    void* ent=nullptr;
};
'''

PREDICT_TRACE = r'''
struct ClientUxThrowTrace {
    using Fn = void*;
    Fn fn=nullptr;
    ClientUxThrowFilter filter{};
    unsigned traces=0;
    bool Hull(const float* from,const float* to,float radius,float extra,unsigned mask,TraceResultPod& hit) {
        if (traces >= kThrowTraceBudget) return false;
        ++traces;
        auto plane=[&](int axis,float surface,float normal,void* ent) {
            float delta=to[axis]-from[axis];
            if (delta*normal>=0) return;
            float t=(surface-from[axis])/delta;
            if (t<0 || t>=hit.fraction) return;
            hit.fraction=t;hit.ent=ent;
            hit.planeNormal[0]=hit.planeNormal[2]=0.f;hit.planeNormal[axis]=normal;
        };
        if (mask==kMaskThrowLand) {
            // An expanded broad-phase hull may already overlap the floor.
            hit.startsolid = from[2] < radius + extra;
            if (playerInPath && from[0]<=110 && to[0]>=110 && filter.ShouldHitEntity(EntGet(1),0))
                plane(0,110,-1,EntGet(1));
            plane(0,wallX-radius,-1,nullptr);
            plane(2,radius+extra,1,nullptr);
        }
        for(int i=0;i<3;++i) hit.endpos[i]=from[i]+(to[i]-from[i])*hit.fraction;
        return true;
    }
};
'''

PREDICT_CASES = r'''
    run("settings",[] {
        constexpr char defaults[] =
            "client_throw_land=0\nclient_throw_land_style=1\n"
            "client_throw_land_hz=0\nclient_throw_land_on_attack=1\n";
        static SkeetoSettingsSnapshot out;
        SkeetoSettingsResetAll();
        require(SkeetoSettingsSaveAll(out) && out.Size()==sizeof(defaults)-1 &&
                !memcmp(defaults,out.Data(),out.Size()),"registered defaults and save order are stable");
        require(g_throwLandReset.exchange(false),"settings reset invalidates any pending throw");
        ThrowLandToggleEnabled();
        require(g_throwLand.enabled && !g_throwLandReset,"enable leaves a fresh preview alone");
        for (int i=-1;i<=kThrowStyleCount;++i) {
            char setting[64];std::snprintf(setting,sizeof(setting),"client_throw_land_style=%d",i);
            SkeetoSettingsLoadLine(setting);
            require(g_throwLand.style==(i>=0&&i<4?i:1),"preserve supported styles and fall back to beam");
        }
        for (int hz:{0,9,10,19,33,60,61}) {
            char setting[64];std::snprintf(setting,sizeof(setting),"client_throw_land_hz=%d",hz);
            SkeetoSettingsLoadLine(setting);
            require(g_throwLand.hz==(hz>=10&&hz<=60?hz:0),"arbitrary supported rates survive ini load");
        }
        SkeetoSettingsLoadLine("client_throw_land_hz=19");
        ThrowLandCycleRefreshHz(-1);require(g_throwLand.hz==10,"previous rate from custom value");
        ThrowLandCycleRefreshHz(1);require(g_throwLand.hz==20,"next rate from menu step");
        ThrowLandCycleStyle(-1);ThrowLandCycleStyle(-1);
        require(g_throwLand.style==3&&!g_throwLandReset,"style and rate preserve live preview");
        ThrowLandToggleShowMode();
        require(!g_throwLand.onAttack&&g_throwLandReset.exchange(false),"show mode invalidates held input");
        ThrowLandToggleEnabled();
        require(!g_throwLand.enabled&&g_throwLandReset.exchange(false),"disable invalidates held input");
        g_throwPredictDiag.probeMaxUs=70;g_throwPredictDiag.simulations=9;g_throwPredictDiag.maxTraces=5;
        ThrowLandBeginProbe();
        require(!g_throwLandDiagnostics.probeMaxUs && g_throwLandDiagnostics.simulations==9 &&
                g_throwLandDiagnostics.maxTraces==5,"probe start resets only its timing peak");
    });
    run("pending-throw",[] {
        hazardWanted=true;pressed=true;frame();
        ThrowLandToggleEnabled();frame();ThrowLandToggleEnabled();releaseThrow();
        require(!calls.hazards,"a disabled throw cannot be accepted after reopening");
        weapons[pawn.weapon]={};pressed=true;frame();
        ThrowLandToggleShowMode();releaseThrow();
        require(!calls.hazards,"changing show mode discards the pending throw");
        weapons[pawn.weapon]={};pressed=true;frame();
        ThrowLandCycleStyle(1);ThrowLandCycleRefreshHz(1);releaseThrow();
        require(calls.hazards==1,"style and refresh changes preserve the pending throw");
    });
    run("world-entry",[] {
        ThrowLandOnWorldEnter(tick);frame(2999);
        require(!calls.polls&&!calls.classes&&!calls.inputs&&!calls.sims,"world entry skips all queries for 3s");
        frame(1);require(calls.sims==1,"world entry resumes at the original deadline");
    });
    run("ballistics",[] {
        using namespace physics;
        float eye[]={0,0,64},ang[3]{},vel[3]{},land[3]{},points[kThrowPathMax][3]{},time=0;
        int n=0;
        auto predict=[&](int kind) {
            return physics::ClientUxPredictThrowLand(kind,nullptr,eye,ang,vel,land,points,&n,&time);
        };
        nativeGravity=800;wallX=1e6f;fuseVisible=true;fuseSeconds=6;
        ang[0]=-90.f;
        require(predict(1) && time>4.7f && time<4.9f && fabsf(land[2]-1.25f)<.01f,
                "vertical molotov descends to the floor beyond the old horizon");
        require(g_throwPredictDiag.lastTraces<64 && n<kThrowPathMax,"high arc uses bounded coarse sweeps");
        ang[0]=0;vel[0]=50;playerInPath=true;
        require(predict(3) && fabsf(land[0]-110.f)<.01f,"bile still impacts a player");
        require(predict(2) && land[0]>500.f,"pipe passes through a player and settles on the floor");
        require(predict(1) && land[0]<110.f && land[2]<2.f,"molotov does not break on player contact");
        nativeGravity=0;fuseSeconds=.237f;
        require(!predict(2) && n>1 && fabsf(points[n-1][0]-(16.f+800.f*fuseSeconds))<.01f,
                "fuse cuts a partial batch without inventing a landing");
        require(!g_throwPredictDiag.limited.load(),"normal fuse expiration is not budget exhaustion");
        wallX=145.f;
        require(!predict(2) && points[n-1][0]<140.f && points[n-1][0]>100.f,
                "wall behind player still bounces the pipe and does not restart its fuse");
        wallX=1e6f;fuseSeconds=0;
        require(!predict(2) && n==1,"an instant fuse leaves no flight path");
        fuseVisible=false;
        require(!predict(2) && fabsf(points[n-1][0]-4816.f)<.1f,"missing timer uses six-second fallback");
        fuseVisible=true;nativeGravity=800;fuseSeconds=6;
        playerInPath=false;vel[0]=0;eye[2]=96;ang[0]=-60.f;
        require(predict(3) && time>4.f && fabsf(land[0]-(8.f+375.f*time))<.1f,
                "high bile throw preserves horizontal speed and fractional impact time");
    });
    run("fine-aim",[] {
        frame();calls={};angle+=.1f;frame(49);require(!calls.sims,"fine aim respects the adaptive rate");
        frame(1);require(calls.sims==1,"fine corrections update before the idle timeout");
    });
'''
CASES = r'''
static unsigned failures = 0;
static void require(bool ok,const char* message) {
    if (!ok) { ++failures;std::fprintf(stderr,"FAIL: %s\n",message); }
}
static void reset() {
    ++epoch;g_throwLandReset=true;tick=10000;pressed=false;classReady=true;eyeReady=true;
    pawn.weapon=3;angle=0;failPrediction=false;hazardWanted=false;quiet=false;feature=true;
    s_throwLand.enabled=true;s_throwLand.hz=0;testWorldDisplay.hidden=false;testHudVisibility.pauseSampling=false;
    s_throwLand.onAttack=false;weaponMissing=false;g_offThrowTime=offsetof(Weapon,throwTime);g_handleLookupState=1;
    for(auto& weapon:weapons)weapon={};
    g_menuVisible=false;g_menuParked=false;g_run=true;g_paintInGame=true;testPawn.lifeState=0;
    g_spawnQuietUntil=0;g_paintLastDtMs=8;calls={};
}
static void frame(unsigned advance=10) { tick+=advance;FrameDriver(); }
static void releaseThrow() { pressed=false;weapons[pawn.weapon].throwTime=10.2f;frame(); }
int main(int argc,char** argv) {
    const std::string selected=argc>1?argv[1]:"all";
    bool ran=false;
    auto run=[&](const char* name,auto body) {
        if (selected!="all" && selected!=name) return;
        ran=true;reset();const unsigned before=failures;body();
        std::printf("%s %s\n",failures==before?"PASS":"FAIL",name);
    };
    run("off",[] {
        s_throwLand.enabled=false;testWorldDisplay.hidden=true;for(int i=0;i<100;++i)frame();
        require(!calls.classes&&!calls.views&&!calls.inputs&&!calls.sims&&!calls.projects&&!calls.hazardChecks,"off path does no module work");
    });
    run("nonthrow",[] {
        pawn.weapon=6;frame();calls={};for(int i=0;i<600;++i)frame();
        require(!calls.classes&&!calls.polls&&!calls.views&&!calls.inputs&&!calls.sims&&!calls.projects,"gun/empty path stays on cached weapon gate");
    });
    run("holster",[] {
        pressed=true;frame();pawn.weapon=6;frame();calls={};for(int i=0;i<100;++i)frame();
        require(!calls.polls&&!calls.views&&!calls.inputs&&!calls.sims&&!calls.projects,"held LMB followed by gun swap stops all launch sampling");
    });
    run("cancel-swap",[] {
        hazardWanted=true;pressed=true;frame();calls={};pawn.weapon=6;pressed=false;frame();
        require(!calls.hazards&&!calls.projects,"releasing LMB during a cancelled weapon swap never commits a hazard or linger");
    });
    run("unaccepted-release",[] {
        hazardWanted=true;pressed=true;frame();calls={};pressed=false;frame();
        require(!calls.hazards&&!calls.projects,"mouse release alone is not an accepted throw");
        pawn.weapon=6;frame();require(!calls.hazards,"later holster cancels the pending release");
    });
    run("accepted-release",[] {
        hazardWanted=true;pressed=true;frame();pressed=false;frame();calls={};
        weapons[3].throwTime=10.2f;frame();
        require(calls.hazards==1&&!calls.sims&&!calls.views&&!calls.inputs,"engine acceptance on the following frame commits the cached throw once");
        frame();require(calls.hazards==1,"accepted state cannot notify twice");
    });
    run("accepted-swap",[] {
        hazardWanted=true;pressed=true;frame();calls={};weapons[3].throwTime=10.2f;pawn.weapon=6;pressed=false;frame();
        require(calls.hazards==1&&!calls.sims&&!calls.inputs,"accepted old handle survives an automatic switch without repredicting");
    });
    run("missing-throw-state",[] {
        hazardWanted=true;pressed=true;frame();calls={};weaponMissing=true;pressed=false;frame();
        require(!calls.hazards,"a destroyed/reused handle cannot fall back to mouse release");
    });
    run("unverified-throw-state",[] {
        for(bool missingOffset:{false,true}) {
            reset();hazardWanted=true;pressed=true;frame();calls={};weapons[3].throwTime=10.2f;
            if(missingOffset)g_offThrowTime=-1;else g_handleLookupState=0;
            pressed=false;frame();require(!calls.hazards,"missing netvar or unverified handle serial cannot prove a throw");
        }
    });
    run("attack-display",[] {
        s_throwLand.onAttack=true;hazardWanted=true;frame();
        require(!calls.views&&!calls.inputs&&!calls.sims&&!calls.projects,"attack-only mode skips launch sampling and prediction while merely holding");
        pressed=true;calls={};frame();require(calls.sims==1&&calls.projects>0,"holding LMB shows the live preview");
        calls={};releaseThrow();require(calls.hazards==1&&!calls.projects&&!calls.sims,"release hides the trajectory immediately while accepted throw still notifies hazards");
        pawn.weapon=6;calls={};frame(100);require(!calls.projects,"attack-only mode also hides the post-throw linger");
    });
    run("stable",[] {
        pressed=true;frame();calls={};for(int i=0;i<600;++i)frame();
        require(calls.sims<=41,"stable aim is at most one simulation per 150 ms");
        require(!calls.classes,"held preview reuses cached weapon classification");
    });
    run("moving",[] {
        frame();calls={};for(int i=0;i<600;++i){angle+=0.5f;frame();}
        require(calls.sims<=120,"moving input is at most 20 Hz");
    });
    run("rates",[] {
        for(int hz:{10,20,25,30,60}) for(bool moving:{false,true}) {
            reset();s_throwLand.hz=hz;frame(1);calls={};
            for(int i=0;i<1000;++i){if(moving)angle+=0.5f;frame(1);}
            const unsigned gap=(1000u+hz-1u)/hz;
            require(calls.sims==1000u/gap,"selected rate governs steady and moving aim, rounded up without overshooting");
            require(!calls.classes,"higher rate still reuses weapon classification");
            pawn.weapon=6;frame();calls={};frame(1000);
            require(!calls.sims&&!calls.views&&!calls.inputs,"selected rate cannot bypass the weapon gate");
        }
    });
    run("rate-change",[] {
        frame();calls={};s_throwLand.hz=60;frame(17);
        require(calls.sims==1,"higher rate takes effect immediately without resetting the preview");
        calls={};s_throwLand.hz=10;frame(99);require(!calls.sims,"lower rate is respected immediately");
        frame(1);require(calls.sims==1,"lower rate resumes at its interval");
        s_throwLand.hz=0;calls={};frame(149);require(!calls.sims,"returning to default restores stable-aim throttling");
        frame(1);require(calls.sims==1,"default stable aim refreshes at 150 ms");
    });
    run("failure",[] {
        failPrediction=true;frame();calls={};for(int i=0;i<600;++i)frame();
        require(calls.sims<=41&&!calls.projects,"failed prediction stays throttled and has no stale marker");
    });
    run("release",[] {
        hazardWanted=true;pressed=true;frame();calls={};releaseThrow();
        require(!calls.sims&&!calls.views&&!calls.inputs,"release uses a snapshot without launch sampling or simulation");
        require(calls.hazards==1&&calls.fills==5,"release retains hazard notification and landing marker");
    });
    run("linger",[] {
        pressed=true;frame();releaseThrow();pawn.weapon=6;frame();calls={};
        frame(100);require(!calls.sims&&!calls.views&&!calls.inputs&&calls.projects>0,"linger only projects cached geometry");
        calls={};frame(4100);require(!calls.projects&&!calls.sims&&!calls.views&&!calls.inputs,"expired linger does no drawing or sampling");
    });
    run("reselect",[] {
        pressed=true;frame();releaseThrow();pawn.weapon=4;calls={};frame(50);
        require(calls.sims==1,"a new throwable immediately replaces the old linger with a live preview");
    });
    run("lateclass",[] {
        classReady=false;frame();require(!calls.sims,"unresolved weapon has no preview");
        classReady=true;calls={};frame(50);require(calls.sims==1,"same handle retries an initially unavailable class");
    });
    run("dead",[] {
        testPawn.lifeState=1;frame();require(!calls.sims&&!calls.views&&!calls.inputs,"dead pawn with retained weapon does not predict");
    });
    run("wrap",[] {
        tick=0xFFFFFF00u;pressed=true;frame(1);weapons[3].throwTime=10.2f;pressed=false;frame(1);pawn.weapon=6;calls={};frame(1);
        require(calls.projects>0,"linger survives tick-count wrap");calls={};frame(4001);
        require(!calls.projects&&!calls.sims,"wrapped linger expires exactly once");
    });
    run("visibility",[] {
        testWorldDisplay.hidden=true;frame();require(!calls.sims&&!calls.inputs&&calls.hazardChecks==1,"hidden world HUD without a consumer does no sampling");
        hazardWanted=true;pressed=true;calls={};frame(100);
        require(calls.sims==1&&!calls.projects&&calls.hazardChecks==1,"hazard consumer keeps data but hidden HUD does not draw");
        releaseThrow();require(calls.hazards==1,"hidden HUD still notifies enabled hazard consumer");
        testHudVisibility.pauseSampling=true;calls={};frame(100);require(!calls.sims&&!calls.views&&!calls.inputs&&!calls.projects&&!calls.hazardChecks,"pause stops producer and drawing");
    });
    run("lifecycle",[] {
        pressed=true;frame();releaseThrow();++epoch;pressed=false;calls={};frame();
        require(calls.sims==1&&!calls.hazards,"map boundary clears lock and held input");
        pressed=true;frame();s_throwLand.enabled=false;g_throwLandReset=true;frame();
        s_throwLand.enabled=true;pressed=false;calls={};frame();require(!calls.hazards,"off/on reset cannot commit a stale release");
    });
    run("inputs",[] {
        frame();eyeReady=false;calls={};frame(100);require(!calls.sims&&!calls.projects,"unavailable launch input invalidates the marker");
    });
    run("hitch",[] {
        frame();g_paintLastDtMs=60;calls={};frame(100);require(!calls.sims,"existing hitch gate skips simulation");
        calls={};frame(301);require(!calls.projects,"hitch-stale marker expires instead of persisting");
    });
    run("drawing",[] {
        float path[kThrowPathMax][3]{};
        for(int i=0;i<kThrowPathMax;++i){path[i][0]=i*4.f;path[i][1]=100.f;path[i][2]=1.f;}
        const unsigned bounds[]={127,635,329,349};
        for(int style=0;style<kThrowStyleCount;++style){
            s_throwLand.style=style;calls={};DrawFixture(path,kThrowPathMax,false);
            require(calls.projects==128&&calls.lines<=bounds[style]&&!calls.fills,"style has bounded projections/lines and partial path has no marker");
            std::printf("  style=%d projections=%u lines=%u bound=%u\n",style,calls.projects,calls.lines,bounds[style]);
            for(auto& p:path){p[2]=-1.f;}calls={};DrawFixture(path,kThrowPathMax,false);
            require(!calls.lines&&!calls.fills,"failed projection does not create screen-corner geometry");
            for(auto& p:path){p[2]=1.f;}
        }
    });
    run("gravity",[] {
        for(float gravity:{0.f,0.5f,-200.f,800.f}) {
            nativeGravity=gravity;require(ClientUxSvGravity()==gravity,"valid zero/small/reversed gravity is not replaced by 800");
        }
    });
    if (!ran) { std::fprintf(stderr,"No throw preview case '%s' in this revision\n",selected.c_str());return 2; }
    std::printf("throw preview failures=%u\n",failures);
    return failures?1:0;
}
'''


def run() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-ref", help="read an immutable Git revision for a regression red run")
    parser.add_argument("--case", default="all")
    args = parser.parse_args()
    source = subprocess.check_output(["git", "show", f"{args.source_ref}:{BASELINE_PROXY}"], cwd=ROOT).decode("utf-8") if args.source_ref else locate("skeeto_scene_paint.cpp").read_text(encoding="utf-8-sig")
    code = PRELUDE
    linked = []
    if args.source_ref:
        style = re.search(r"^(?:static )?int g_throwLandStyle = ([^;]+);", source, re.M)
        code += '#include "test_support/hud_visibility.h"\n'
        code += "static bool& g_optPauseSampling = testHudVisibility.pauseSampling;\n"
        code += "static bool& g_optHideAllWorldHud = testWorldDisplay.hidden;\n"
        code += LEGACY.replace("LEGACY_STYLE", style[1] if style else "kThrowStyleClassic")
    else:
        owner = locate("skeeto_throw_land.cpp").read_text(encoding="utf-8-sig")
        source += "\n" + owner
        code += HEADERS
        code += owner[owner.index("static DWORD g_spawnQuietUntil"):owner.index("void ClientUxPaintThrowLand(")]
        code += owner[owner.index("static ThrowLandSettings s_throwLand"):owner.index("void ThrowLandBeginProbe(")]
        code += function(owner, "ThrowLandBeginProbe")
        code += owner[owner.index("static void ThrowLandInvalidatePreview("):]
        linked = [locate("skeeto_settings_registry.cpp"), locate("skeeto_settings_fields.cpp")]
    code += STUBS
    for name in ("ClientUxLocalThrowableKind", "ClientUxThrowAccepted", "ClientUxSvGravity", "HazHudThrowableKind", "ClientUxDrawStyledThrowPath", "ClientUxDrawThrowOverlay", "ClientUxPaintThrowLand"):
        if re.search(r"^(?:static )?[^\n]+\b" + name + r"\(", source, re.M):
            code += function(source, name)
    caller = re.search(r"if \((?:g_optClientThrowLand|g_throwLand\.enabled)[^\n]+\)\s*ClientUxPaintThrowLand\((?:worldHudVisible)?\);", source)
    assert caller, "production Paint must gate throwable work explicitly"
    code += "static void FrameDriver() { const bool worldHudVisible=!WorldHudHidden(); " + caller.group() + " }\n"
    overlay = function(source, "ClientUxDrawThrowOverlay")
    has_now = "DWORD now" in overlay.split("{", 1)[0]
    code += "static void DrawFixture(const float path[][3],int n,bool landed) { float land[3]={100,100,1};ClientUxDrawThrowOverlay(land,path,n,false,1280,1080," + ("tick," if has_now else "") + "landed); }\n"
    if not args.source_ref:
        constants = owner[owner.index("static constexpr float kThrowGravityScale"):owner.index("static int ClientUxThrowEntityIndex(")]
        filter_code = owner[owner.index("enum : unsigned {", owner.index("int ClientUxThrowEntityIndex(")):
                            owner.index("struct ClientUxThrowTrace {")]
        masks = "enum : unsigned { kMaskThrowSpawn=1, kMaskThrowLand=2 };\n"
        fixture = PREDICT_STUBS + masks + constants + filter_code + PREDICT_TRACE
        for func in ("ThrowPipeFuseSeconds", "ClientUxThrowClipVelocity", "ClientUxPredictThrowLand"):
            fixture += function(owner, func)
        code += "\nnamespace physics {\n" + fixture + "\n}\n"
        code += CASES.replace('    run("gravity"', PREDICT_CASES + '    run("gravity"')
    else:
        code += CASES
    with tempfile.TemporaryDirectory(prefix="skeeto-throw-preview-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", code)
        exe = folder / "fixture.exe"
        compile_cpp([cpp, *linked], exe, includes=[CORE], flags=('/O2', '/MT', *CPP17, '/W3', '/wd4505'))
        check_fixture(exe, args.case)


if __name__ == "__main__":
    run()
