"""Run the production Paint dispatch against a recording sink.

Each isolated consumer must run without an unrelated HUD opening the gate, and
the director panel and bug boxes must stay under the chapter panel, TAB and the
score overlay. The dispatch is compiled verbatim; every other call is a stub.

A second build also compiles the host detection, both host gates and both draw
functions, so a remote client is decided by production code, not by a stub.
"""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import CLIENT_RUNTIME, locate
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp

# Use the production ammo settings gates and keep the draw calls in the recording sink.
ammo_header = locate("skeeto_ammo_hud.h").read_text(encoding="utf-8-sig")
AMMO_GATE = "".join(block(ammo_header, rf"^struct {kind} ") + ";\n"
                    for kind in ("AmmoHudSettings", "UpgradeAmmoHudSettings", "AmmoGaugeSettings"))
PRELUDE = AMMO_GATE + r'''
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "clientux/system/skeeto_throw_land.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include "bus/helpers/skeeto_match_rules.h"
AmmoHudSettings g_ammoHud;
UpgradeAmmoHudSettings g_upgradeAmmoHud;
AmmoGaugeSettings g_ammoGauge;
static ThrowLandSettings preview;
const ThrowLandSettings& g_throwLand = preview;
static std::map<std::string, int> on;       // stub return values
static std::vector<std::string> calls;
static int Call(const char* name) { calls.push_back(name); return on[name]; }
HudMatPaintScope::HudMatPaintScope() { Call("BeginMaterials"); }
HudMatPaintScope::~HudMatPaintScope() { Call("EndMaterials"); }
#include "hud/shared/skeeto_director_bounds.h"
namespace render_probe { enum Stage { NavDraw, Hud }; }
static struct { void Enter(render_probe::Stage) {} } renderProbe;
static const void* HudSuitesPaint(DirectorHudBounds*) { return Call("HudSuitesPaint") ? &on : nullptr; }
static bool HudSuitePartEnabled(int bit) { return (on["parts"] & bit) != 0; }
struct SuiteInteraction {};
static void InteractHudPaint(const void* owner, const SuiteInteraction&) {
    Call("InteractHudPaint");
    on["personalSuite"] = owner != nullptr;
}
void ClientUxPaintThrowLand(bool visible) {
    Call("ClientUxPaintThrowLand");
    on["previewVisible"] = visible;
}
static void WorldNoticePaint(bool themed) {
    Call("WorldNoticePaint");
    on["worldSuite"] = themed;
}
static void TankSpawnNoticePaint(RECT& box) { box.bottom = Call("TankSpawnNoticePaint"); }
static void WitchRageHudPaint(RECT& box) { box.bottom = Call("WitchRageHudPaint"); }
static void TankTargetHudPaint(const RECT& box) { Call("TankTargetHudPaint"); on["noticeBottom"] = box.bottom; }
static void WitchHpHudPaint(const RECT& box) { Call("WitchHpHudPaint"); on["rageBottom"] = box.bottom; }
struct Any {
    int v = 0;
    operator int() const { return v; }
    Any& operator=(int n) { v = n; return *this; }
    int operator[](int) const { return v; }
    int load(int = 0) const { return v; }
};
struct Settings {
    int enabled = 0, hideAll = 0, scoreHud = 0, live = 0;
    bool AnyEnabled() const { return enabled; }
};
namespace std_order { enum { memory_order_relaxed }; }
STUBS
static void Dispatch() {
    calls.clear();
    SuiteInteraction interaction;
    const bool playableWorld = true, stockHudAvatars = false, hudOverlayFrame = false;
DISPATCH
}
static int Count(const char* name) { int n = 0; for (auto& c : calls) n += c == name; return n; }
static int At(const char* name) { for (int i = 0; i < (int)calls.size(); ++i) if (calls[i] == name) return i; return -1; }
static int Last(const char* name) { for (int i = (int)calls.size() - 1; i >= 0; --i) if (calls[i] == name) return i; return -1; }
static void Reset() {
    on.clear(); RESET
    g_ammoHud = {};
    g_upgradeAmmoHud = {};
    g_ammoGauge = {};
    preview = {};
    on["MenuEnsureSurf"] = 1;
}
static void Under(const char* marker, const char* panel) {
    assert(Count(marker) == 1 && Count(panel) >= 1 && At(marker) < At(panel));
}
namespace mission {
static int mask, modeReads, pumps;
static Settings g_mapHud;
static Settings g_chapStatsSettings;
static Any g_paintInGame;
static bool HudSuitesWanted() { return mask & 2; }
static bool HudSuiteMissionOn() { return mask & 4; }
static bool TabBoardEnabled() { return mask & 8; }
static bool EscUiWantsMapInfo() { return mask & 32; }
static bool SkeetoFeaturesOn() { return mask & 64; }
static MatchMode ReadMatchMode() { ++modeReads; return {"mutation12"}; }
static std::string received;
static void MapHudMissionPump(const char* mode) {
    ++pumps;
    assert(!mode || mode[0]);
    received = mode ? mode : "";
}
void Check() {
    for (mask = 0; mask < 256; ++mask) {
        g_mapHud.enabled = (mask & 1) != 0;
        g_chapStatsSettings.enabled = mask & 16;
        g_paintInGame = mask & 128;
        pumps = modeReads = 0;
        MISSION_DISPATCH
        const bool consumer = (mask & (1 | 8 | 16 | 32)) || (mask & 6) == 6;
        const bool wanted = consumer && (mask & 192) == 192;
        assert(pumps == 1 && modeReads == int(wanted));
        assert(received == (wanted ? "mutation12" : ""));
    }
}
}

int main() {
    mission::Check();
    // Character commands belong to the visible game scene, even when no HUD
    // needs materials. Feature activation and host identity are checked by the owner.
    for (int mask = 0; mask < 8; ++mask) {
        Reset();
        const bool otherHud = mask & 1;
        const bool paused = mask & 2;
        const bool quiet = mask & 4;
        g_hudPostMissionQuiet = quiet;
        g_paintGameUiVisible = paused;
        on["HudAnyCustomPaintWanted"] = otherHud;
        Dispatch();
        assert(Count("LocalPlayCharacterTick") == (!paused && !quiet));
        assert(Count("BeginMaterials") == (otherHud && !paused && !quiet));
    }
    Reset(); Dispatch();
    assert(!Count("BeginMaterials") && !Count("EndMaterials"));
    assert(!Count("ListenDirectorPanelPaint") && !Count("PaintBug") && !Count("ClientUxLowAmmoPaintTick"));
    assert(Count("HitFeedbackBloodSplatPaint") == 1);   // polls its own due flag

    // Exercise the actual group and component switches, even when another HUD is visible.
    on["HudAnyCustomPaintWanted"] = 1;
    for (int mask=0; mask<8; ++mask) {
        g_ammoHud = {bool(mask & 1), bool(mask & 2), bool(mask & 4)};
        Dispatch();
        assert(Count("AmmoHudPaintHud") == int(bool(mask & 5)));
    }
    g_ammoHud = {};
    for (int style : {1, 3, 0}) {
        g_ammoGauge.style = style;
        Dispatch();
        assert(Count("AmmoGfxHudPaint") == int(style != 0));
    }
    for (bool enabled : {false, true}) {
        for (int mask = 0; mask < 8; ++mask) {
            g_upgradeAmmoHud = {enabled, bool(mask & 1), bool(mask & 2), bool(mask & 4)};
            Dispatch();
            assert(Count("UpgradeAmmoHudPaint") == int(enabled && mask));
        }
    }

    // A hidden world can still need landing notifications. Pausing stops the probe.
    for (bool enabled : {false, true})
        for (bool paused : {false, true})
            for (bool hidden : {false, true}) {
                Reset(); on["HudAnyCustomPaintWanted"] = 1;
                preview.enabled = enabled;
                testHudVisibility.pauseSampling = paused;
                testWorldDisplay.hidden = hidden;
                Dispatch();
                assert(Count("ClientUxPaintThrowLand") == int(enabled && !paused));
                if (enabled && !paused) assert(on["previewVisible"] == int(!hidden));
            }

    // Draw once after the active director panels and before the screen fade.
    Reset(); on["HudAnyCustomPaintWanted"] = on["HudSuitesBegin"] = 1;
    on["ClientUxScreenFadePending"] = 1;
    for (int mask = 0; mask < 16; ++mask) {
        g_elimHud.enabled = mask & 1;
        g_optCustomDirectorHud = (mask >> 1) & 1;
        g_optDirectorPhaseHud = (mask >> 2) & 1;
        g_optLocalDirector = (mask >> 3) & 1;
        Dispatch();
        assert(Count("ClientUxPaintScreenFade") == 1);
        assert(Count("ElimPaintHud") == (mask & 1));
        Under("BeginMaterials", "HudSuitesPaint");
        Under("HudSuitesPaint", "EndMaterials");
        assert(Count("EndMaterials") == 1);
        if (mask & 1) {
            Under("HudSuitesPaint", "ElimPaintHud");
            if (mask & 2) Under("DirectorHudPaint", "ElimPaintHud");
            if (mask & 4) Under("DirectorPhaseHudPaint", "ElimPaintHud");
            if (mask & 8) Under("ListenDirectorPanelPaint", "ElimPaintHud");
            Under("ElimPaintHud", "ClientUxPaintScreenFade");
        }
    }

    // The local panel follows the actual suite owner, including an idle bot.
    // A teammate marker can still be available during the death camera.
    Reset(); on["HudAnyCustomPaintWanted"] = 1;
    on["HudSuitesWanted"] = on["HudSuitesBegin"] = on["HudSuitesPaint"] = on["HudSuitesReplacingStock"] = 1;
    HudPartInteraction = 1; HudPartWorldInteraction = 2;
    for (int mask : {0, 1, 2, 3}) {
        on["parts"] = mask;
        for (int standalone : {0, 1}) {
            on["personalSuite"] = 0;
            g_optInteractHud = standalone; Dispatch();
            assert(Count("InteractHudPaint") == int(standalone || (mask & 1)));
            assert(on["personalSuite"] == (mask & 1));
            assert(Count("WorldNoticePaint") == 1 && on["worldSuite"] == bool(mask & 2));
        }
    }
    on["HudSuitesPaint"] = 0; Dispatch();
    assert(Count("InteractHudPaint") == 1 && !on["personalSuite"] && on["worldSuite"]);
    g_optInteractHud = 0; Dispatch(); assert(!Count("InteractHudPaint"));
    testWorldDisplay.hidden = 1; Dispatch(); assert(!Count("WorldNoticePaint"));

    // Avoid only the matching panel from this frame, even after disabling it.
    Reset(); on["HudAnyCustomPaintWanted"] = 1;
    g_optTankTargetHud = 1; g_optWitchHpHud = 1;
    on["TankSpawnNoticePaint"] = 118; on["WitchRageHudPaint"] = 286;
    for (int mask : {3, 1, 2, 0}) {
        on["TankNoticeTankEnabled"] = mask & 1;
        g_optWitchRageHud = (mask >> 1) & 1;
        Dispatch();
        assert(Count("TankTargetHudPaint") == 1 && on["noticeBottom"] == (mask & 1 ? 118 : 0));
        assert(Count("WitchHpHudPaint") == 1 && on["rageBottom"] == (mask & 2 ? 286 : 0));
    }

    // Each consumer alone, with and without an unrelated clock opening the HUD block.
    for (int clock = 0; clock < 2; ++clock) {
        auto alone = [&](Any& option, const char* call) {
            Reset(); on["HudAnyCustomPaintWanted"] = clock; g_clockHud.enabled = clock; option = 1; Dispatch();
            assert(Count(call) == 1 && Count("ClockPaintHud") == clock);
            option = 0; Dispatch(); assert(Count(call) == 0 && Count("ClockPaintHud") == clock);
        };
        alone(g_optGunFeel, "ClientUxLowAmmoPaintTick");
        alone(g_optGunReverb, "ClientUxLowAmmoPaintTick");
        alone(g_optLocalDirector, "ListenDirectorPanelPaint");
        Reset(); on["HudAnyCustomPaintWanted"] = clock; on["BugBoxesWanted"] = 1; Dispatch();
        assert(Count("PaintBug") == 1 && Count("HitFeedbackBloodSplatPaint") == 1);
    }
    // A remote client never reaches the host-only panel through another option.
    Reset(); on["HudAnyCustomPaintWanted"] = 1; Dispatch(); assert(!Count("ListenDirectorPanelPaint"));

    // Order: chapter panel, TAB and score stay on top, on the normal and preview paths.
    for (int preview = 0; preview < 2; ++preview) {
        Reset(); on["HudAnyCustomPaintWanted"] = 1; g_optLocalDirector = 1; on["BugBoxesWanted"] = 1;
        on["ChapStatsLiveWanted"] = 1; on["TabBoardShowing"] = 1; g_chapStatsSettings.scoreHud = 1;
        on["HudMenuPage"] = 0;
        previewPage = preview;
        Dispatch();
        for (const char* marker : {"ListenDirectorPanelPaint", "PaintBug"}) {
            Under(marker, "ChapStatsPaint");
            Under(marker, "TabBoardPaint");
            Under(marker, "ChapStatsScoreHudPaint");
        }
    }
    previewPage = 0;

    // Restrictions that silence both visuals.
    auto both = [&] { Reset(); on["HudAnyCustomPaintWanted"] = 1; g_optLocalDirector = 1; on["BugBoxesWanted"] = 1; };
    both(); on["HudCustomHidden"] = 1; Dispatch(); assert(!Count("ListenDirectorPanelPaint") && Count("PaintBug") == 1);
    both(); testHudVisibility.pauseSampling = 1; Dispatch(); assert(Count("ListenDirectorPanelPaint") == 1 && !Count("PaintBug"));
    both(); g_hudPostMissionQuiet = 1; on["TabBoardShowing"] = 1; Dispatch();
    assert(!Count("ListenDirectorPanelPaint") && !Count("PaintBug") && !Count("HitFeedbackBloodSplatPaint"));
    assert(Count("TabBoardPaint") == 1);    // quiet TAB fallback
    both(); g_paintGameUiVisible = 1; Dispatch();
    assert(!Count("ListenDirectorPanelPaint") && !Count("PaintBug") && !Count("HitFeedbackBloodSplatPaint"));
    both(); on["MenuEnsureSurf"] = 0; Dispatch(); assert(!Count("PaintBug"));
    // Colour cache is flushed and invalidated around the navigation draw.
    both(); Dispatch();
    const int bug = At("PaintBug");
    assert(calls[bug - 2] == "SurfFillFlush" && calls[bug - 1] == "SurfDrawColorInvalidate"
        && calls[bug + 1] == "SurfDrawColorInvalidate");
    puts("dispatch: isolated consumers once, markers under chapter/TAB/score");
}
'''


HOST_STUBS = r'''
#include <atomic>
#include <cwchar>
// Host identity comes from the net channel address, read by production code.
static std::atomic<bool> g_run{true}, g_listenMapHost{false}, g_listenServerSimLive{false};
static int engineObject, netChannel;
static void* g_engine = &engineObject;
static const char* channelAddress = "loopback";
static bool IfaceAlive(void*) { return true; }
static bool EngConnected() { return true; }
static void ListenNoteServerSim() {}
#include "bus/helpers/skeeto_network_channel.h"
sknet::ClientChannel sknet::ClientChannel::FromConnectedClient() { return {&netChannel, nullptr}; }
sknet::Address sknet::ClientChannel::ReadAddress() const {
    sknet::Address address{};
    strcpy_s(address.text, channelAddress);
    return address;
}
bool sknet::ClientChannel::IsLoopback() const { return false; }
static bool ListenAddrIsLoopback(const char* a) { return !std::strcmp(a, "loopback"); }
static bool ListenAddrLooksRemote(const char*) { return true; }
static bool SkeetoFeaturesOn() { return true; }
static bool g_menuVisible = false, g_menuParked = false, layoutPage = false;
static int g_menuPage = 0;
static bool g_optLocalBug = false, g_optLocalBugBox = false;
static bool HudLayoutSubPage() { return layoutPage; }

// Director panel drawing sink.
static int directorText = 0, directorSamples = 0;
static bool liveRows = false;
static bool EngDrawingLoading() { return false; }
static bool EngInGame() { return true; }
struct SurfOwnedHudFont { int linePx = 14; };
static constexpr int kFontFlagAntiAlias = 1, kFontFlagDropShadow = 2;
static unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&, int, int, int) { return 1; }
struct UiId { enum { UI_IDS }; };
static const wchar_t* UiText(int, const wchar_t* text) { return text; }
static const wchar_t* DirectorTempoName(int) { return L"LIVE_TEMPO"; }
static int g_localDirectorFont, g_localDirectorScale = 100, g_localDirectorOffX, g_localDirectorOffY, g_localDirectorAlign;
static bool g_localDirectorAbs;
static void ClampLocalDirectorHud() {}
static int HudFontPx(int v) { return v; }
static int HudScalePx(int v, int) { return v; }
static bool SurfGetScreenSize(int* w, int* h) { *w = 1280; *h = 720; return true; }
static int SurfTextWFont(unsigned long, const wchar_t*) { return 100; }
template<class... A> static void HudFinalizePos(A&&...) {}
namespace skfinish { static void Plate(int, int, int, int, COLORREF, int) {} }
template<class... A> static void SurfColor(A&&...) {}
template<class... A> static void SurfFill(A&&...) {}
static void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t* text) {
    ++directorText;
    if (std::wcsstr(text, L"LIVE_TEMPO")) liveRows = true;
}

// Bug box drawing sink: pink lines that reach the surface.
static int pinkLines = 0;
static bool pink = false;
struct Vec {
    float x, y, z;
    Vec operator-(const Vec& o) const { return {x - o.x, y - o.y, z - o.z}; }
    float Dot(const Vec& o) const { return x * o.x + y * o.y + z * o.z; }
};
namespace nav { struct Area { float x1, y1, x2, y2; }; static float Height(const Area&, float, float) { return 0.f; } }
namespace guidance { static Vec Center(const nav::Area&) { return {0.f, 0.f, 0.f}; } }
struct Matrix { float m[16]; };
namespace worldnav {
struct Point { float x, y; };
struct Camera {
    bool Set(const Matrix&, int, int) { return true; }
    bool Project(const Vec&, Point& p) const { p = {10.f, 10.f}; return true; }
};
}
struct BugState {
    bool enabled = false, boxes = false, nearReady = true, havePlayer = false;
    unsigned seenSerial = 1, nearest[4] = {0};
    int nearestN = 1;
    Vec player{};
    wchar_t line[8] = {0};
};
static BugState g_bug;
static nav::Area areas[1] = {{0.f, 0.f, 1.f, 1.f}};
static struct { unsigned count; nav::Area* areas; } mesh = {1, areas};
static unsigned meshSerial = 1;
static bool uiShown = false;
static constexpr float kBugDrawReach = 1000.f;
static bool Readable(const void*, size_t) { return true; }
static Matrix matrix{};
static void __fastcall ScreenSize(void*, void*, int& w, int& h) { w = 1280; h = 720; }
static const Matrix& __fastcall WorldToScreen(void*, void*) { return matrix; }
static void __fastcall DrawColor(void*, void*, int r, int g, int b, int) { pink = r == 255 && g == 105 && b == 180; }
static void __fastcall DrawLine(void*, void*, int, int, int, int) { if (pink) ++pinkLines; }
static unsigned __fastcall CreateFontId(void*, void*) { return 0; }
static void* engineMethods[38];
static void* surfaceMethods[65];
static void** engineTable = engineMethods;
static void** surfaceTable = surfaceMethods;
static void* engine = &engineTable;
static void* surface = &surfaceTable;
template<class F> static F VCall(void* object, int slot) { return (F)(*(void***)object)[slot]; }
static void BugOnMapCleared() {}
static void LoadDeferredNav() {}
static bool Active() { return true; }
static void ResetSession() {}
'''

HOST_CASES = r'''
static void Frame() {
    directorText = directorSamples = pinkLines = 0;
    liveRows = false;
    SCAN
    Dispatch();
}
int main() {
    engineMethods[5] = (void*)&ScreenSize;
    engineMethods[37] = (void*)&WorldToScreen;
    surfaceMethods[11] = (void*)&DrawColor;
    surfaceMethods[15] = (void*)&DrawLine;
    surfaceMethods[63] = (void*)&CreateFontId;
    auto setup = [](bool host, bool clock) {
        Reset();
        channelAddress = host ? "loopback" : "203.0.113.7:27015";
        kMenuPageLocalDirector = 7;
        g_menuVisible = layoutPage = false;
        g_menuPage = 0;
        g_optLocalDirector = 1;
        g_optLocalBug = g_optLocalBugBox = true;
        on["HudAnyCustomPaintWanted"] = clock;
        g_bug = {};
    };
    for (int clock = 0; clock < 2; ++clock) {
        setup(true, clock); Frame();
        assert(directorText > 0 && liveRows && pinkLines == 4);
        setup(false, clock); Frame();
        assert(directorText == 0 && directorSamples == 0 && pinkLines == 0);
    }
    // The panel's own settings page previews demo rows for anyone, never server data.
    setup(false, true); g_menuVisible = true; g_menuPage = 7; Frame();
    assert(directorText > 0 && !liveRows && directorSamples == 0 && pinkLines == 0);
    // Another HUD layout page previews enabled peers on the host only.
    setup(false, true); g_menuVisible = layoutPage = true; g_menuPage = 8; Frame();
    assert(directorText == 0 && directorSamples == 0);
    setup(true, true); g_menuVisible = layoutPage = true; g_menuPage = 8; Frame();
    assert(directorText > 0 && pinkLines == 4);
    // Becoming a remote client stops an already enabled scan.
    setup(true, false); Frame(); channelAddress = "203.0.113.7:27015"; Frame();
    assert(!g_bug.enabled && pinkLines == 0);
    setup(true, false); g_optLocalBugBox = false; Frame(); assert(pinkLines == 0);
    setup(true, false); testHudVisibility.pauseSampling = 1; Frame(); assert(pinkLines == 0);
    std::puts("host isolation: director panel and pink markers draw on the listen host only");
}
'''


def dispatch_source(scene):
    body = block(scene, r"^void PaintGameScene\(")
    dispatch = re.sub(r"//[^\n]*", "", body[body.index("{") + 1:body.rindex("}")])
    dispatch = dispatch.replace("skeeto_nav::", "").replace("std::memory_order_relaxed", "0")
    # The score preview page is the only menu page the order cases select.
    return dispatch.replace("HudMenuPage(kMenuPageChapStatsScoreHud)", "(previewPage != 0)")


def stubbed(dispatch, production=()):
    """Stub every name the dispatch uses, except those compiled from production."""
    keywords = {"if", "for", "while", "switch", "sizeof", "return", "drawMarkers", "load", "Enter", "Wanted",
                "TankSpawnNoticePaint", "TankTargetHudPaint", "WitchRageHudPaint", "WitchHpHudPaint",
                "HudSuitesPaint", "HudSuitePartEnabled", "InteractHudPaint", "WorldNoticePaint",
                "ClientUxPaintThrowLand", "WorldHudHidden"}
    functions = sorted(set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", dispatch)) - keywords - set(production))
    variables = set(re.findall(r"(?<![\w.])(g_\w+|k[A-Z]\w+|HudPart\w+)\b(?!\s*\()", dispatch))
    variables -= set(production) | {"g_ammoHud", "g_upgradeAmmoHud", "g_ammoGauge", "g_throwLand", "g_hudVisibility", "g_worldDisplay"}
    # Infer read-only settings views from the fields this pass consumes. Atomic
    # values use .load() on Any. Production settings above keep their real gates.
    views = set(re.findall(r"\b(g_\w+)\.(?!load\b)\w+", dispatch))
    settings = sorted(variables & views)
    plain = sorted(variables - views)
    stubs = ['#include "test_support/hud_visibility.h"']
    stubs += [f"static Any {name};" for name in plain]
    stubs += [f"static Settings {name};" for name in settings]
    stubs.append("static int previewPage = 0;")
    stubs += [f'template<class... A> static int {name}(A&&...) {{ return Call("{name}"); }}'
              for name in functions if name != "HudWantsDraw"]
    reset = " ".join(f"{name} = 0;" for name in plain) + " " + " ".join(f"{name} = {{}};" for name in settings)
    return "\n".join(stubs), "testHudVisibility = {}; testWorldDisplay = {}; " + reset


def build(folder, name, source):
    exe = folder / f"{name}.exe"
    compile_cpp([write_cpp(folder / f"{name}.cpp", source)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)


def host_source(runtime, dispatch):
    menu = locate("skeeto_menu_route_dispatch.cpp").read_text(encoding="utf-8-sig")
    director = locate("skeeto_listen_director.cpp").read_text(encoding="utf-8-sig")
    local = locate("skeeto_listen_local.cpp").read_text(encoding="utf-8-sig")
    navigation = locate("skeeto_navigation.cpp").read_text(encoding="utf-8-sig")
    bug = locate("bug_scan.h").read_text(encoding="utf-8-sig")
    panel = block(director, r"^void ListenDirectorPanelPaint\(")
    info = block(director, r"^struct ListenDirectorInfo") + ";"
    production = [
        block(local, r"^bool ListenDetectHost\("),
        block(menu, r"^bool HudMenuPage\("),
        block(menu, r"^bool HudWantsDraw\("),
        block(menu, r"^bool HudLayoutPeer\("),
        block(director, r"^COLORREF DirectorTempoColor\("),
        info,
        "static bool ListenDirectorSample(ListenDirectorInfo* out) { ++directorSamples; out->tempo = 1; return true; }",
        panel,
        block(navigation, r"^void SetBugScan\("),
        block(navigation, r"^bool BugBoxesWanted\("),
        block(bug, r"^static void BugPaint\("),
        "static void PaintBug() { calls.push_back(\"PaintBug\"); BugPaint(); }",
    ]
    scan = re.search(r"skeeto_nav::SetBugScan\(.*?\);", runtime, re.S).group(0).replace("skeeto_nav::", "")
    dispatch = dispatch.replace("g_run.load(0)", "g_run.load(std::memory_order_relaxed)")
    names = ("HudMenuPage", "HudWantsDraw", "HudLayoutPeer", "HudLayoutSubPage", "ListenDirectorPanelPaint",
             "BugBoxesWanted", "PaintBug", "SkeetoFeaturesOn", "EngInGame", "EngDrawingLoading", "SurfColor",
             "g_menuVisible", "g_menuPage", "g_run", "g_engine")
    stubs, reset = stubbed(dispatch, names)
    ui_ids = ", ".join(sorted(set(re.findall(r"UiId::(\w+)", panel))))
    prelude = PRELUDE[:PRELUDE.index("namespace mission {")]
    prelude = prelude.replace("STUBS", stubs + "\n" + HOST_STUBS.replace("UI_IDS", ui_ids) + "\n".join(production))
    return prelude.replace("RESET", reset).replace("DISPATCH", dispatch) + HOST_CASES.replace("SCAN", scan)


def demand_source(scene, dispatch):
    """Run the real whole-pass gate as well as the draw-side gates.

    No engine, real clock or Surface. Retain the predictor's actual slot lifetime
    through the sampling boundary to catch cleanup masked by an unrelated HUD.
    """
    gate = block(scene, r"^static bool HudAnyCustomPaintWanted\(")
    gate = re.sub(r"//[^\n]*", "", gate).replace("skeeto_nav::", "").replace("std::memory_order_relaxed", "0")
    tank = locate("skeeto_tank_predict.cpp").read_text(encoding="utf-8-sig")
    owner = tank[tank.index("static TankPredictSettings"):tank.index("static void WorldTankPredictClearPunch(")]
    entry = block(tank, r"^void WorldTankPredictPaint\(")
    entry = entry[:entry.index("WorldTankPredictSample(")] + 'Call("sample");\n}\n'
    taken = ("WorldTankPredictNeedsFrame", "WorldTankPredictPaint", "HudAnyCustomPaintWanted")
    stubs, reset = stubbed(dispatch + gate, taken)
    stubs += '\nstatic bool HudWantsDraw(int option, int) { return option != 0; }\n'
    stubs += '#include "clientux/system/skeeto_tank_predict.h"\n'
    stubs += (owner + entry).replace("std::memory_order_relaxed", "0")
    base = PRELUDE[:PRELUDE.index("static void Under(")]
    return base.replace("STUBS", stubs + gate).replace("RESET", reset).replace("DISPATCH", dispatch) + r'''
static void Ready() {
    Reset();
    g_engine = g_run = 1;
    on["SkeetoFeaturesOn"] = on["EngInGame"] = 1;
    WorldTankPredictClear();
    s_tankPredict = {};
}
int main() {
    Ready();
    Dispatch();
    assert(!Count("BeginMaterials") && !Count("sample"));
    for (int flags = 0; flags < 32; ++flags) {
        Ready();
        s_tankPredict = {bool(flags & 1), bool(flags & 2), bool(flags & 4), bool(flags & 8), bool(flags & 16)};
        Dispatch();
        const int wanted = (flags & 1) && (flags & 30);
        assert(Count("sample") == wanted && Count("BeginMaterials") == wanted);
    }
    for (int clock : {0, 1}) for (int pause : {0, 1}) {
        Ready();
        g_clockHud.enabled = clock;
        WorldTankPredictEdit(TankPredictEdit::ToggleMaster);
        Dispatch();
        assert(Count("sample") == 1);
        g_wtpSlotCount = 1;
        g_wtpSlots[0].punchActive = g_wtpSlots[0].gestPrimed = true;
        testHudVisibility.pauseSampling = pause;
        testWorldDisplay.hidden = !pause;
        Dispatch();
        assert(!Count("sample") && !g_wtpSlotCount);
        assert(!g_wtpSlots[0].gestPrimed && !g_wtpSlots[0].punchActive);
        Dispatch();
        assert(!Count("sample") && Count("BeginMaterials") == clock);
        testHudVisibility.pauseSampling = testWorldDisplay.hidden = 0;
        Dispatch();
        assert(Count("sample") == 1);
        g_wtpSlotCount = 1;
        for (auto option : {TankPredictEdit::ToggleTimer, TankPredictEdit::ToggleFacing,
                            TankPredictEdit::ToggleRange, TankPredictEdit::ToggleTarget})
            WorldTankPredictEdit(option);
        assert(!g_wtpSlotCount && g_tankPredict.enabled && !WorldTankPredictNeedsFrame());
    }
}
'''


def main():
    runtime = CLIENT_RUNTIME.read_text(encoding="utf-8-sig")
    paint = block(runtime, r"^static void __fastcall Hooked_EnginePaint\(")
    assert paint.count("PaintGameScene(") == 1
    assert paint.index("RefreshLocalUserId();") < paint.index("PaintGameScene(") < paint.index("MenuPollPaintKeys();")
    scene = locate("skeeto_scene_paint.cpp").read_text(encoding="utf-8-sig")
    dispatch = dispatch_source(scene)
    stubs, reset = stubbed(dispatch)
    # Same contract as production: an enabled option draws (no menu preview here).
    stubs += "\nstatic bool HudWantsDraw(int option, int) { return option != 0; }"
    # Exercise the actual Paint gate, including disabled cleanup and every consumer combination.
    gate = re.search(r"const bool needMission\s*=.*?;\s*MapHudMissionPump\(.*?\);", runtime, re.S).group(0)
    order = PRELUDE.replace("MISSION_DISPATCH", gate.replace("std::memory_order_relaxed", "0"))
    order = order.replace("STUBS", stubs).replace("RESET", reset).replace("DISPATCH", dispatch)
    with tempfile.TemporaryDirectory(prefix="skeeto-independent-dispatch-") as temp:
        build(Path(temp), "dispatch", order)
        build(Path(temp), "demand", demand_source(scene, dispatch))
        build(Path(temp), "host", host_source(runtime, dispatch))
    print("PASS isolated consumers, marker paint order and listen-host isolation on production code")


if __name__ == "__main__":
    main()
