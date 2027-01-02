"""Continuous HUD moves schedule one deferred save, matching the speed control."""
import _fixture_paths
from test_support import menu_routes
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import locate
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp

FIXTURE = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include "hud/shared/skeeto_hud_layout.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "settings/skeeto_perf_guard_settings.h"
#include <algorithm>
#include "settings/skeeto_settings_save_schedule.h"

static std::atomic_bool g_menuHoldReset{false};
void MenuCancelHudHold() { g_menuHoldReset.store(true, std::memory_order_release); }

static DWORD now = 1000;
DWORD TestTick() { return now; }

static int saves = 0;
void Log(const char*, ...) {}
static void SaveSettings() { ++saves; }
static void Pump() { if (ConsumeDeferredSettingsSaveIfDue()) SaveSettings(); }

static bool g_menuVisible = true, g_menuParked = false;
static int g_menuPage = 0;
PAGE_IDS
GAUGE_TYPE;
static AmmoGaugeSettings ammoGauge{1};
static const auto& g_ammoGauge=ammoGauge;
static CacheOffloadSettings s_cacheOffload;
const CacheOffloadSettings& g_cacheOffload = s_cacheOffload;
static bool g_routeProgressAbs=false, g_tongueCutAbs=true;
static int g_routeProgressX=0, g_routeProgressY=0;
static SiWarningHudSettings s_siWarning;
static int g_tongueCutOffX=10, g_tongueCutOffY=10, g_tongueCutAlign=0;
static int overlayX=10, overlayY=10;
static const int kOverlayHudOffsetLimit = 400;
static int held = 0;
static bool shift = false;
static SHORT TestKey(int vk) { return (held && vk == VK_RIGHT) || (shift && vk == VK_SHIFT) ? (SHORT)0x8000 : 0; }
#define GetAsyncKeyState TestKey
static int HudPositionStep(bool fast) { return fast ? 32 : 1; }
using MenuMoveOp = void (*)(int, int, bool);
static int ClampAdd(int v, int d, int lo, int hi) { v += d; if (v < lo) v = lo; if (v > hi) v = hi; return v; }
bool g_optHudResolutionScale = false;
bool SurfGetScreenSize(int* w, int* h) { *w = 1920; *h = 1080; return true; }
OWNER_MOVES
static void ClampTongueCutHud() {}
static void SpeedNudgeScreen(int dx, int dy) { HudNudgeAbs(nullptr, &overlayX, &overlayY, 0, dx, dy); }
struct Placement { int& offsetX; int& offsetY; };
struct Item { Placement placement; };
static Item overlayItem{{overlayX, overlayY}};
static const Item* OverlayHudRootMenuItemForPage(int page) { return page == kMenuPageOverlayAmmo ? &overlayItem : nullptr; }
static bool MenuMovePanelBy(int dx, int dy) { overlayX += dx; overlayY += dy; return true; }
static bool ChapStatsScoreHudNudgeScreen(int, int) { return false; }
static void ElimNudgeScreen(int, int) {}
#define STUB(name) static void name(int, int) {}
STUB(NativeUiMenuNudge) STUB(ClockNudgeScreen) STUB(TimerNudgeScreen) STUB(TeamHudNudgeScreen)
STUB(DirHudNudgeScreen) STUB(AmmoHudNudgeScreen) STUB(ItemHudNudgeScreen) STUB(MapHudNudgeScreen)
STUB(CapHudNudgeScreen) STUB(ReviveHudNudgeScreen) STUB(TankTargetHudNudgeScreen) STUB(DamageSourceHudNudgeScreen)
STUB(DamageKillHudNudgeCounter) STUB(FriendlyFireHudNudgeScreen) STUB(SiAggroHudNudgeScreen) STUB(WitchRageHudNudgeScreen)
STUB(BossDmgBoardNudgeScreen) STUB(IgniteHudNudgeScreen) STUB(WitchHpHudNudgeScreen) STUB(InteractHudNudgeScreen)
STUB(AdrenHudNudgeScreen) STUB(ShoveHudNudgeScreen) STUB(FireGateHudNudgeScreen) STUB(HazHudNudgeScreen)
STUB(FinaleHudNudgeScreen) STUB(TankNoticeHudNudgeScreen) STUB(LastMusicNudgeNotice) STUB(DirectorPhaseHudNudgeScreen)
STUB(LocalDirectorNudgeScreen) STUB(KillStreakHudNudgeScreen) STUB(NetGraphHudNudgeScreen) STUB(MemoryHudNudgeScreen)
STUB(BossPresenceHudNudgeScreen) STUB(SiPresenceHudNudgeScreen) STUB(ThrowNoticeHudNudgeScreen) STUB(VoiceHudNudgeScreen)
STUB(UpgradeAmmoHudNudgeScreen) STUB(BwSelfHudNudgeScreen) STUB(KillFeedNudgeScreen) STUB(WitchStartleHudNudgeScreen)
STUB(LaserRoundHudNudgeScreen) STUB(SupplyScanHudNudgeScreen) STUB(TankRockNoticeHudNudgeScreen)
static void MateAlertNudgeScreen(int, int, int) {}
struct LastMusicOptions { int adjustSelection; };
static LastMusicOptions LastMusicMenuOptions() { return {0}; }

#include "settings/skeeto_settings_file_save.cpp"

PRODUCTION

static void Tick(bool down) { held = down ? 1 : 0; MenuTickHudMove(); Pump(); ++now; }
static void Show(int page) { g_menuPage = page; Tick(false); }

static void Hold(int page, int ms) {
    Show(page);
    held = 1;
    const DWORD start = now;
    while (now - start < (DWORD)ms) { MenuTickHudMove(); Pump(); ++now; }
    held = 0;
    MenuTickHudMove();
}
static void Settle() { now += 400; Pump(); now += 1; Pump(); }

// Ticks 1000..1999 at 1 ms: one step on press, the next after 220 ms, then every 40 ms,
// and the whole burst saves once after it settles.
static void HoldOneSecond(int page, int* coordinate) {
    Show(page); *coordinate = 10; now = 1000; saves = 0; held = 1;
    int moves = 0, previous = 10;
    for (; now < 2000; ++now) {
        MenuTickHudMove(); Pump();
        if (*coordinate == previous) continue;
        const DWORD at = now - 1000;
        assert(*coordinate == previous + 1 && at == (moves ? 220u + (moves - 1) * 40u : 0u));
        previous = *coordinate; ++moves;
    }
    held = 0; MenuTickHudMove();
    assert(moves == 21 && saves == 0);
    Settle();
    assert(saves == 1 && *coordinate == 31);
}

int main() {
    s_siWarning.position = {true, 0, 10, 10};
    // One move, then wait past the deadline.
    Show(kMenuPageSpeed); overlayX = 10; now = 1000; saves = 0;
    held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Settle();
    assert(saves == 1 && overlayX == 11);

    Show(kMenuPageAmmoGfxHud); ammoGauge.absolute = true; ammoGauge.x = 10; now = 1000; saves = 0;
    held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Settle();
    assert(saves == 1 && g_ammoGauge.x == 11);

    Show(kMenuPageSiWarningHud); s_siWarning.position.x = 10; now = 1000; saves = 0;
    held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Settle();
    assert(saves == 1 && s_siWarning.position.x == 11);

    Show(kMenuPageTongueCutHud); g_tongueCutOffX = 10; now = 1000; saves = 0;
    held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Settle();
    assert(saves == 1 && g_tongueCutOffX == 11);

    overlayX = 10; now = 1000; saves = 0;
    Show(kMenuPageOverlayAmmo); held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Settle();
    assert(saves == 1 && overlayX == 11);

    HoldOneSecond(kMenuPageSpeed, &overlayX);
    HoldOneSecond(kMenuPageAmmoGfxHud, &ammoGauge.x);

    // A reset can arrive just as the next held-arrow repeat becomes due.
    Tick(true);
    now+=250;
    MenuCancelHudHold();
    ammoGauge.absolute=false;
    ammoGauge.x=ammoGauge.y=0;
    Tick(true);
    assert(!ammoGauge.absolute && !ammoGauge.x && !ammoGauge.y);
    ammoGauge.absolute=true;
    ammoGauge.x=994;
    Tick(true);
    assert(ammoGauge.x==994);
    Tick(false); Tick(true); Tick(false);
    assert(ammoGauge.x==995);
    Settle();
    Show(kMenuPageCacheOffload); saves = 0;
    Tick(true); Tick(false); Settle();
    assert(!saves && !g_cacheOffload.position.absolute);
    s_cacheOffload.enabled = true;
    s_cacheOffload.position.absolute = true;
    HoldOneSecond(kMenuPageCacheOffload, &s_cacheOffload.position.x);
    HoldOneSecond(kMenuPageSiWarningHud, &s_siWarning.position.x);
    HoldOneSecond(kMenuPageTongueCutHud, &g_tongueCutOffX);
    HoldOneSecond(kMenuPageOverlayAmmo, &overlayX);
    HoldOneSecond(kMenuPageMenuStyle, &overlayX);

    // A second move before the deadline still ends as one save.
    s_siWarning.position.x = 10; now = 1000; saves = 0;
    Show(kMenuPageSiWarningHud); held = 1; MenuTickHudMove();
    held = 0; MenuTickHudMove();
    now = 1100; held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Settle();
    assert(saves == 1 && s_siWarning.position.x == 12);
    // A hold belongs to the page it started on: it does not carry into another page.
    Show(kMenuPageSpeed); Tick(true);
    s_siWarning.position.x = 10; g_menuPage = kMenuPageSiWarningHud;
    for (int i = 0; i < 600; ++i) Tick(true);
    assert(s_siWarning.position.x == 10);
    Tick(false); Tick(true);
    assert(s_siWarning.position.x == 11);
    // Park (or close) and resume: still held does nothing; a new press keeps the 220 ms delay.
    g_menuParked = true; Tick(true); g_menuParked = false;
    for (int i = 0; i < 600; ++i) Tick(true);
    assert(s_siWarning.position.x == 11);
    Tick(false); Tick(true);
    for (int i = 0; i < 200; ++i) Tick(true);
    assert(s_siWarning.position.x == 12);
    Tick(false);
    Settle();
    // Tick rollover still schedules one save and keeps the new coordinate.
    s_siWarning.position.x = 10; now = 0xFFFFFFF0u; saves = 0;
    held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    now = 0xFFFFFFF0u + 400u; Pump();
    assert(saves == 1 && s_siWarning.position.x == 11);

    // Shift applies the large step exactly once, on press and on repeat.
    shift = true;
    Show(kMenuPageSpeed); overlayX = 10; now = 1000; saves = 0;
    held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Settle();
    assert(saves == 1 && overlayX == 42);
    Show(kMenuPageSiWarningHud); s_siWarning.position.x = 10; now = 1000; saves = 0;
    Hold(kMenuPageSiWarningHud, 261);
    Settle();
    assert(saves == 1 && s_siWarning.position.x == 10 + 3 * 32);
    shift = false;

    // Clamp: moving past the limit stops there and still settles into one save.
    overlayX = kOverlayHudOffsetLimit - 1; shift = true;
    Show(kMenuPageOverlayAmmo); now = 1000; saves = 0;
    Hold(kMenuPageOverlayAmmo, 600);
    Settle();
    assert(saves == 1 && overlayX == kOverlayHudOffsetLimit);
    shift = false;

    // Re-entry: leaving and returning needs a fresh press and keeps the delay.
    Show(kMenuPageSiWarningHud); s_siWarning.position.x = 10; now = 1000; saves = 0;
    held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Show(kMenuPageSpeed); Show(kMenuPageSiWarningHud);
    held = 1; MenuTickHudMove(); held = 0; MenuTickHudMove();
    Settle();
    assert(saves == 1 && s_siWarning.position.x == 12);

    // Frames that only draw and pump neither move nor save again.
    saves = 0;
    for (int i = 0; i < 1000; ++i) { Pump(); ++now; }
    assert(saves == 0 && s_siWarning.position.x == 12);

    // A hold that crosses the tick rollover keeps its cadence and saves once.
    s_siWarning.position.x = 10; now = 0xFFFFFF00u; saves = 0;
    Show(kMenuPageSiWarningHud); now = 0xFFFFFF00u;
    Hold(kMenuPageSiWarningHud, 1000);
    Settle();
    assert(saves == 1 && s_siWarning.position.x == 31);
}
'''


EDITORS = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <initializer_list>
#include "settings/skeeto_settings_save_schedule.h"

static int saves = 0, closed = 0, down = 0;
static void SaveSettings() { ++saves; }
void Log(const char*, ...) {}
static SHORT TestKey(int vk) { return vk == down ? (SHORT)0x8000 : 0; }
#define GetAsyncKeyState TestKey
#include "menu/shell/skeeto_menu_binding.h"
MenuBracketBinding g_menuBinding;
static bool g_menuVisible = false, radar = false, map = false;
static std::atomic_bool g_paintGameUiVisible{ false }, g_paintInGame{ true };
static bool HudCustomHidden() { return false; }
namespace skeeto_nav {
    static bool RadarEditing() { return radar; }
    static bool Editing() { return map; }
    static void RadarEndEdit() { radar = false; ++closed; }
    static void EndEdit() { map = false; ++closed; }
    static void RadarEditKey(unsigned, bool) {}
    static void EditKey(unsigned, bool) {}
}
KEY_EDGE
static void Poll() {
EDITORS
}
static void Frame(int vk) { down = vk; Poll(); }

// Leaves the editor with one key; returns how many saves were scheduled.
static int Leave(bool& editor, int vk) {
    editor = true; saves = 0; closed = 0; CancelDeferredSettingsSave();
    Frame(0); Frame(VK_UP); Frame(0);
    assert(editor && !saves && !DeferredSettingsSavePending());
    Frame(vk); Frame(0);
    assert(!editor && closed == 1 && saves == 0);
    return DeferredSettingsSavePending() ? 1 : 0;
}

#include "settings/skeeto_settings_file_save.cpp"

int main() {
    g_menuBinding.force = false;
    // Radar edits persist as they are made; closing the editor saves nothing more.
    for (int vk : { VK_RETURN, VK_ESCAPE, (int)'Y', (int)'U', VK_OEM_3 }) assert(Leave(radar, vk) == 0);
    // The route point editor schedules one deferred save on any way out.
    for (int vk : { VK_RETURN, VK_ESCAPE, (int)'2', (int)'Y', (int)'U', VK_OEM_3 }) assert(Leave(map, vk) == 1);
}
'''


def editor_exit_saves(source: str) -> None:
    poll = block(source, r"^void MenuPollPaintKeys\(")
    editors = poll[poll.index("static bool radarWasEditing"):poll.index("static bool pOem4")]
    text = EDITORS.replace("KEY_EDGE", block(source, r"^static bool MenuKeyEdge\(")).replace("EDITORS", editors)
    with tempfile.TemporaryDirectory(prefix="skeeto-editor-exit-") as temp:
        folder = Path(temp)
        exe = folder / "editors.exe"
        compile_cpp([write_cpp(folder / "editors.cpp", text)], exe,
                    flags=CPP17, includes=[CORE])
        check_fixture(exe)


def main():
    source = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
    dispatch = locate("skeeto_menu_route_dispatch.cpp").read_text(encoding="utf-8-sig")
    wrappers = dispatch[dispatch.index("// Movement operations"):dispatch.index("} // namespace")]
    warning = locate("skeeto_notice_hud_settings.cpp").read_text(encoding="utf-8-sig")
    si_move = block(warning, r"^void ClampSiWarningHud\(") + "\n" + block(warning, r"^void SiWarningHudNudge\(")
    perf = locate("skeeto_perf_guard_settings.cpp").read_text(encoding="utf-8-sig")
    owner_moves = si_move + "\n" + block(perf, r"^void CacheOffloadHudNudge\(")
    ammo_settings = locate("skeeto_ammo_map_hud_settings.cpp").read_text(encoding="utf-8-sig")
    owner_moves += "\n" + block(ammo_settings, r"^void AmmoSegHudNudgeScreen\(")
    assert "SaveSettings" not in owner_moves
    for name in ("MenuNudgeTongueCut", "MenuNudgeOverlayHud"):
        body = block(wrappers, rf"^void {name}\(")
        assert "SaveSettings" not in body, body
    assert "RequestDeferredSettingsSave" in block(wrappers, r"^void MenuNudgeOverlayHud\(")
    routes = menu_routes.load()
    move_switch = "static MenuMoveOp MenuRouteMove(int page) {\n    switch (page) {\n" + "".join(
        f"    case {page}: return {route.move};\n" for page, route in routes.items() if route.move != "nullptr"
    ) + "    }\n    return nullptr;\n}\n"
    ids = "enum {\n" + "".join(f"    {page} = {index},\n" for index, page in enumerate(routes, 1)) + "};"
    nudge = block(source, r"^static void MenuTickHudMove\(\) \{")
    production = "\n".join((wrappers, move_switch, nudge))
    # A new movable page needs no edit here: stub any owner operation the fixture does not model.
    owners = sorted(set(re.findall(r"MenuMovePx<(\w+)>", move_switch)))
    extra = "".join(f"STUB({name}) " for name in owners
                    if not re.search(rf"\b{name}\b", FIXTURE + wrappers + owner_moves))
    text = FIXTURE.replace("PAGE_IDS", ids).replace("PRODUCTION", extra + "\n" + production)
    text = text.replace("OWNER_MOVES", owner_moves)
    ammo = locate("skeeto_ammo_hud.h").read_text(encoding="utf-8-sig")
    text = text.replace("GAUGE_TYPE", block(ammo, r"^struct AmmoGaugeSettings "))
    # NativeUiMenuNudge is called with three arguments.
    text = text.replace("STUB(NativeUiMenuNudge)", "static void NativeUiMenuNudge(int, int, bool) {}")
    with tempfile.TemporaryDirectory(prefix="skeeto-hud-move-") as temp:
        folder = Path(temp)
        exe = folder / "move.exe"
        compile_cpp([write_cpp(folder / "move.cpp", text), CORE / "hud/shared/skeeto_hud_layout.cpp"], exe,
                    flags=(*CPP17, "/FItest_support/hud_layout_clock.h"), includes=[CORE])
        check_fixture(exe)
    editor_exit_saves(source)
    print("PASS HUD move saves once for tap and hold; editor exits save once or not at all")


if __name__ == "__main__":
    main()
