// Replay actual Paint and command paths with independent wall and animation clocks.
// No engine calls, windows, model descriptors or settings files are required.
#include "view/skeeto_xhair_style.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstring>

static XhairSettings fixtureXhair;
const XhairSettings& g_xhairSettings = fixtureXhair;
void XhairToggle(bool XhairSettings::* option) { fixtureXhair.*option = !(fixtureXhair.*option); }
OverlayHudSettings g_overlayHudSettings{};
static std::atomic_bool g_run{true}, g_paintInGame{true}, g_paintLoading{}, g_paintGameUiVisible{}, g_hudPostMissionQuiet{};
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{0}, {0}, {2}, {0}};
const PaintLocalPawn& g_paintPawn = testPawn;
static bool g_engine=true, g_optClientTpsAim;
static bool quietHud, features=true, ready=true, deferred, reloading, aim, third, engineOverride;
static int samples, reloadSamples, prepares, syncs, restores, posts, clears, shutdowns, saves;
static DWORD wall=1000, animation=100;
static DWORD g_paintTid=GetCurrentThreadId();
#include "test_support/game_window_fixture.h"
#define GetTickCount() wall
#define GetForegroundWindow() testGameWindow
#define IsWindow(w) ((w)==testGameWindow)
#define GetWindowRect(w,r) 0

static DWORD SkeetoAnimationMs() { return animation; }
static bool SkeetoFeaturesOn() { return features; }
static bool EngInGame() { return g_paintInGame; }
static bool EngDrawingLoading() { return g_paintLoading; }
static bool DebugLogWanted() { return true; }
static void Log(const char*,...) {}
static void SaveSettings() { ++saves; }
static bool HudCustomHidden() { return quietHud; }
static bool OverlayUiCanDraw() { return ready; }
static bool IdleSwapDeferEntityHud(bool) { return deferred; }
#include "clientux/system/skeeto_reload_progress.h"
ReloadProgress ReloadProgressSample() { ++reloadSamples; return {2, reloading}; }

struct Player { int team=2, life=0, observer=0, handle=2; };
struct Model { int sequence=0, layer=-1; float cycle=0.f, start=0.f; };
static Player player;
static Model model;
static int g_offViewModel=offsetof(Player,handle), g_offTeam=offsetof(Player,team);
static int g_offLifeState=offsetof(Player,life), g_offObserverMode=offsetof(Player,observer);
static int g_offAnimSequence=offsetof(Model,sequence), g_offAnimCycle=offsetof(Model,cycle);
static int g_offVmLayerSeq=offsetof(Model,layer), g_offVmLayerStart=offsetof(Model,start);
static int g_reachHdrOff=4;
static int EngLocal() { return 1; }
static void* EntGet(int i) { return i==1 ? static_cast<void*>(&player) : &model; }
static bool EntReadable(void* p) { return p!=nullptr; }
static bool PtrCommitted(const void* p) { return p!=nullptr; }
static int EntIndexFromHandle(int handle) { return handle; }
static float EngClientCurTime() { return 0.f; }
static void ReachAnimResolve() { ++samples; }
struct ReachSeqInfo { int phase{}; float dur{0.4f}; char act[1]{},label[1]{}; };
static bool ReachAnimSeqInfo(void*,int seq,ReachSeqInfo* info) { info->phase=seq; return true; }

static void HudLayerClearPublishedFrame() { ++clears; }
static bool queueReady;
static int startRequests;
static bool OverlayUiHasThread() { return queueReady; }
static void OverlayUiPostSync();
static void OverlayUiTryStart(DWORD now) { assert(now == wall); ++startRequests; }
static void OverlayUiShutdown() { ++shutdowns; }
static HWND XhairWindowHandle() { return nullptr; }
static bool XhairWindowParked() { return false; }
static void XhairWindowSetParked(bool) {}
static void XhairLogFocus(const char*) { assert(false); }
static void XhairEngineInvalidate() { ++restores; }
static bool XhairEngineHasOverride() { return engineOverride; }
static void XhairEngineNoteDisabled() {}
static bool XhairSuiteActive() { return false; }
static bool XhairThirdPersonActive() { return third; }
static bool TpsAimCenterOverlayActive() { return aim; }
static constexpr int HudPartReticle=0;
static bool HudSuitePartEnabled(int) { return false; }
static bool HudSuitesReplacingWeapon() { return false; }
static bool SpreadSightPrepare() { ++prepares; return true; }
static bool SpreadSightDraw() { return true; }
static bool engineRing, custom;
static void XhairSyncEngineHud(bool ring,bool sight,bool suite=false) {
    assert(!suite);
    ++syncs;
    engineRing=ring;
    custom=sight;
    engineOverride=ring||sight;
}

#include "xhair_runtime.inc"

static bool delayPost;
static void OverlayUiPostSync() {
    ++posts;
    if (delayPost) {
        assert(g_xhairHideScene && g_xhairBoundaryReset && !g_xhairWantShown && !g_hudLayerWantShown);
        delayPost=false;
        wall+=7;
    }
}

static void World() {
    ReachAnimRefreshSuppress();
    ReloadOverlayRefreshXhairSuppress();
    XhairTickAfterReachSample(true);
}
static void Reach() {
    fixtureXhair.ringEnabled=true;
    fixtureXhair.ringStyle=2;
    World();
    assert(!samples && !reloadSamples && XhairPaintSpread() && custom && !engineRing);
    XhairToggleHideOnReachFromMenu();
    assert(saves==1 && !samples && g_reachLogLeft==64);
    model.sequence=1;
    World();
    assert(samples==1 && SkeetoXhairSuppressed() && !XhairPaintSpread() && !custom && !engineRing);
    model.sequence=0;
    wall+=2000; animation+=99;
    XhairTickAfterReachSample(false);
    assert(samples==1 && !custom);
    XhairTick();
    assert(samples==2 && SkeetoXhairSuppressed());
    ++animation;
    World();
    assert(samples==3 && !SkeetoXhairSuppressed() && XhairPaintSpread());
    model.layer=2;
    World();
    assert(SkeetoXhairSuppressed() && g_reachLogLeft<64);
    XhairToggleHideOnReachFromMenu();
    assert(!SkeetoXhairSuppressed() && saves==2 && g_reachLastLayerSeq==2);
    model.layer=-1;
    XhairToggleHideOnReachFromMenu();
    assert(g_reachLogLeft==64);
    XhairTick();
    assert(!SkeetoXhairSuppressed()); // No stale hold on immediate re-enable.
    animation=0xffffffd0u;
    model.sequence=1;
    World();
    assert(SkeetoXhairSuppressed());
    player.observer=1;
    animation+=99;
    World();
    assert(SkeetoXhairSuppressed());
    ++animation;
    World();
    assert(!SkeetoXhairSuppressed());
    player.observer=0;
    model.sequence=0;
}

static void Reload() {
    reloading=true;
    auto& ring=g_overlayHudSettings.reload;
    ring.enabled=true; ring.hideCrosshair=true;
    model.sequence=1;
    World();
    assert(reloadSamples==1 && SkeetoXhairSuppressed());
    XhairToggleHideOnReachFromMenu();
    assert(SkeetoXhairSuppressed()); // The other source still owns suppression.
    ToggleReloadHide();
    assert(!SkeetoXhairSuppressed() && !ring.hideCrosshair && reloadSamples==1);
    ToggleReloadHide();
    assert(!SkeetoXhairSuppressed() && ring.hideCrosshair && reloadSamples==1);
    World();
    assert(SkeetoXhairSuppressed() && reloadSamples==2);
    reloading=false;
    XhairTick();
    assert(SkeetoXhairSuppressed() && reloadSamples==2);
    World();
    assert(!SkeetoXhairSuppressed() && reloadSamples==3);
    reloading=true;
    for (int gate=0;gate<10;++gate) {
        ring.enabled=gate!=0; quietHud=gate==1; features=gate!=2; ready=gate!=3; deferred=gate==4;
        g_run=gate!=5; g_paintInGame=gate!=6; g_paintLoading=gate==7;
        g_paintGameUiVisible=gate==8; g_hudPostMissionQuiet=gate==9;
        ReloadOverlayRefreshXhairSuppress();
        assert(!SkeetoXhairSuppressed() && reloadSamples==3);
    }
    ring.enabled=false; g_hudPostMissionQuiet=false;
    model.sequence=0;
}

static void SceneAndCamera() {
    aim=true;
    World();
    assert(XhairPaintSpread() && custom && !engineRing);
    third=fixtureXhair.thirdPersonEnabled=true;
    World();
    assert(!XhairPaintSpread() && custom && !engineRing);
    third=false;
    const int prior=prepares;
    wall=10000;
    XhairHideNow();
    assert(g_xhairHideScene && g_xhairBoundaryReset && clears==1 && posts==1);
    g_xhairBoundaryReset=false;
    g_paintLoading=true;
    World();
    g_paintLoading=false;
    wall+=501;
    World();
    assert(g_xhairHideScene && !custom && !XhairPaintSpread() && prepares==prior);
    XhairOnLevelInit();
    assert(g_xhairHideScene && clears==1 && posts==1);
    wall+=399;
    World();
    assert(g_xhairHideScene && !custom && !XhairPaintSpread());
    ++wall;
    World();
    assert(!g_xhairHideScene && custom && XhairPaintSpread() && prepares==prior+1);
    g_paintLoading=true;
    World();
    wall+=250;
    World();
    g_paintLoading=false;
    wall+=499;
    World();
    assert(g_xhairHideScene && !custom);
    ++wall;
    World();
    assert(!g_xhairHideScene && custom);
    delayPost=true;
    XhairHideNow();
    assert(!delayPost);
    wall+=2799;
    World();
    assert(g_xhairHideScene && !custom);
    ++wall;
    World();
    assert(!g_xhairHideScene && custom);
}

static void StaticOverlayStartup() {
    g_xhairBoundaryReset=false;
    aim=false;
    g_xhairRedraw=false;
    assert(!startRequests);
    fixtureXhair.enabled=true;
    XhairTick();
    assert(startRequests==1 && g_xhairWantShown);
    fixtureXhair.enabled=false;
    XhairTick();
    assert(startRequests==1 && !g_xhairWantShown);
    // The new owner consumes the hidden state before any message can be posted.
    queueReady=true;
    const int before=posts;
    fixtureXhair.enabled=true;
    XhairTick();
    assert(startRequests==1 && g_xhairWantShown && posts==before+1);
    XhairTick();
    assert(posts==before+1);
    fixtureXhair.enabled=false;
    XhairTick();
    assert(!g_xhairWantShown && posts==before+2);
}

static void Stop() {
    const int sampled=samples;
    features=false;
    fixtureXhair.hideAll=true;
    const int prior=syncs;
    XhairTick();
    XhairTick();
    assert(samples==sampled && syncs==prior+1 && !custom && !engineRing);
    g_run=false;
    const int before=posts;
    XhairTick();
    XhairShutdown();
    assert(posts==before && shutdowns==1 && restores==1 && syncs==prior+1);
}

int main() {
    testGameWindow = reinterpret_cast<HWND>(1);
    Reach();
    Reload();
    SceneAndCamera();
    StaticOverlayStartup();
    Stop();
}
