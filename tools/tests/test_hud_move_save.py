"""Continuous HUD moves schedule one deferred save, matching the speed control."""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import locate
from test_support.harness import CORE, block, check_fixture, compile_cpp, write_cpp

FIXTURE = r'''
#include <Windows.h>
#include <cassert>
#include "settings/skeeto_settings_save_schedule.h"

static DWORD now = 1000;
static DWORD TestTick() { return now; }
#define GetTickCount TestTick

static int saves = 0;
void Log(const char*, ...) {}
static void SaveSettings() { ++saves; }
static void Pump() { if (ConsumeDeferredSettingsSaveIfDue()) SaveSettings(); }

static bool g_menuVisible = true, g_menuParked = false;
static int g_menuPage = 0;
static const int kMenuPageElimHud=1, kMenuPageWorldClock=2, kMenuPageChatUiPosition=3, kMenuPageSpeed=4;
static const int kMenuPageRoundTimer=5, kMenuPageTeamHealth=6, kMenuPageDirectorHud=7, kMenuPageExtraAmmoHud=8;
static const int kMenuPageItemHud=9, kMenuPageMapProgressHud=10, kMenuPageControlHud=11, kMenuPageRescueProgressHud=12;
static const int kMenuPageTankTargetHud=13, kMenuPageDamageSourceHud=14, kMenuPageFriendlyFireHud=15, kMenuPageSiAggroHud=16;
static const int kMenuPageWitchRageHud=17, kMenuPageBossDmgBoardHud=18, kMenuPageDamageKillHud=19, kMenuPageIgniteHud=20;
static const int kMenuPageWitchHpHud=21, kMenuPageInteractHud=22, kMenuPageAmmoGfxHud=23, kMenuPageAdrenalineHud=24;
static const int kMenuPageShoveHud=25, kMenuPageFireGateHud=26, kMenuPageHazardHud=27, kMenuPageFinaleHud=28;
static const int kMenuPageLastMusic=29, kMenuPageTankSpawnNotice=30, kMenuPageDirectorPhaseHud=31, kMenuPageRouteProgressHud=32;
static const int kMenuPageKillStreakHud=33, kMenuPageNetGraphHud=34, kMenuPageMemoryHud=35, kMenuPageCacheOffload=36;
static const int kMenuPageSiPresenceHud=37, kMenuPageBossPresenceHud=38, kMenuPageThrowNoticeHud=39, kMenuPageVoiceHud=40;
static const int kMenuPageUpgradeAmmoHud=41, kMenuPageBwSelfHud=42, kMenuPageKillFeed=43, kMenuPageMateLast=44;
static const int kMenuPageMateLow=45, kMenuPageMateSave=46, kMenuPageWitchStartleHud=47, kMenuPageLaserRoundNotice=48;
static const int kMenuPageSupplyScanHud=49, kMenuPageLocalDirector=50, kMenuPageTankRockNotice=51, kMenuPageSiWarningHud=52;
static const int kMenuPageTongueCutHud=53, kMenuPageChapStatsScoreHud=54;
static int g_ammoGfxStyle = 1;
static bool g_optCacheOffload = false;
static bool g_routeProgressAbs=false, g_cacheHudAbs=false, g_siWarnAbs=true, g_tongueCutAbs=true;
static int g_routeProgressX=0, g_routeProgressY=0, g_cacheHudOffX=0, g_cacheHudOffY=0, g_cacheHudAlign=0;
static int g_siWarnOffX=10, g_siWarnOffY=10, g_siWarnAlign=0;
static int g_tongueCutOffX=10, g_tongueCutOffY=10, g_tongueCutAlign=0;
static int g_ammoSegOffX=10, g_ammoSegOffY=10;
static bool g_ammoSegAbs=true;
static int overlayX=10, overlayY=10;
static const int kOverlayHudOffsetLimit = 400;
static int held = 0;
static SHORT TestKey(int vk) { return (held && vk == VK_RIGHT) ? (SHORT)0x8000 : 0; }
#define GetAsyncKeyState TestKey

static int HudPositionStep(bool) { return 1; }
static int ClampAdd(int v, int d, int lo, int hi) { v += d; if (v < lo) v = lo; if (v > hi) v = hi; return v; }
static void HudNudgeAbs(bool* abs, int* ox, int* oy, int, int dx, int dy) {
    if (abs) *abs = true;
    if (ox) *ox += dx;
    if (oy) *oy += dy;
    RequestDeferredSettingsSave(GetTickCount() + 400);
}
static void ClampAmmoSegHud() {}
static void ClampSiWarningHud() {}
static void ClampTongueCutHud() {}
static void AmmoSegHudNudgeScreen(int dx, int dy) { HudNudgeAbs(&g_ammoSegAbs, &g_ammoSegOffX, &g_ammoSegOffY, 0, dx, dy); }
static void SpeedNudgeScreen(int dx, int dy) { HudNudgeAbs(nullptr, &overlayX, &overlayY, 0, dx, dy); }
struct Placement { int& offsetX; int& offsetY; };
struct Item { Placement placement; };
static Item overlayItem{{overlayX, overlayY}};
static const Item* OverlayHudRootMenuItemForPage(int page) { return page == 90 ? &overlayItem : nullptr; }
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
static struct { int adjustSelection; } LastMusicMenuOptions() { return {0}; }

#include "settings/skeeto_settings_file_save.cpp"

PRODUCTION

static void Hold(int page, int ms) {
    g_menuPage = page;
    held = 1;
    const DWORD start = now;
    while (now - start < (DWORD)ms) { MenuTickElimNudge(); Pump(); ++now; }
    held = 0;
    MenuTickElimNudge();
}
static void Settle() { now += 400; Pump(); now += 1; Pump(); }

int main() {
    // One move, then wait past the deadline.
    g_menuPage = kMenuPageSpeed; overlayX = 10; now = 1000; saves = 0;
    held = 1; MenuTickElimNudge(); held = 0; MenuTickElimNudge();
    Settle();
    assert(saves == 1 && overlayX == 11);

    g_menuPage = kMenuPageAmmoGfxHud; g_ammoSegOffX = 10; now = 1000; saves = 0;
    held = 1; MenuTickElimNudge(); held = 0; MenuTickElimNudge();
    Settle();
    assert(saves == 1 && g_ammoSegOffX == 11);

    g_menuPage = kMenuPageSiWarningHud; g_siWarnOffX = 10; now = 1000; saves = 0;
    held = 1; MenuTickElimNudge(); held = 0; MenuTickElimNudge();
    Settle();
    assert(saves == 1 && g_siWarnOffX == 11);

    g_menuPage = kMenuPageTongueCutHud; g_tongueCutOffX = 10; now = 1000; saves = 0;
    held = 1; MenuTickElimNudge(); held = 0; MenuTickElimNudge();
    Settle();
    assert(saves == 1 && g_tongueCutOffX == 11);

    overlayX = 10; now = 1000; saves = 0;
    held = 1; g_menuPage = 90; MenuTickElimNudge(); held = 0; MenuTickElimNudge();
    Settle();
    assert(saves == 1 && overlayX == 11);

    // Hold for one second, then settle: still one save, and the coordinate moved.
    overlayX = 10; now = 1000; saves = 0; Hold(kMenuPageSpeed, 1000); Settle();
    assert(saves == 1);
    assert(overlayX > 11);
    const int speedX = overlayX;
    g_ammoSegOffX = 10; now = 1000; saves = 0; Hold(kMenuPageAmmoGfxHud, 1000); Settle();
    assert(saves == 1 && g_ammoSegOffX == speedX);
    g_siWarnOffX = 10; now = 1000; saves = 0; Hold(kMenuPageSiWarningHud, 1000); Settle();
    assert(saves == 1 && g_siWarnOffX == speedX);
    g_tongueCutOffX = 10; now = 1000; saves = 0; Hold(kMenuPageTongueCutHud, 1000); Settle();
    assert(saves == 1 && g_tongueCutOffX == speedX);
    overlayX = 10; now = 1000; saves = 0; Hold(90, 1000); Settle();
    assert(saves == 1 && overlayX == speedX);

    // A second move before the deadline still ends as one save.
    g_siWarnOffX = 10; now = 1000; saves = 0;
    held = 1; g_menuPage = kMenuPageSiWarningHud; MenuTickElimNudge();
    held = 0; MenuTickElimNudge();
    now = 1100; held = 1; MenuTickElimNudge(); held = 0; MenuTickElimNudge();
    Settle();
    assert(saves == 1 && g_siWarnOffX == 12);
    // Tick rollover still schedules one save and keeps the new coordinate.
    g_siWarnOffX = 10; now = 0xFFFFFFF0u; saves = 0;
    held = 1; MenuTickElimNudge(); held = 0; MenuTickElimNudge();
    now = 0xFFFFFFF0u + 400u; Pump();
    assert(saves == 1 && g_siWarnOffX == 11);
}
'''


def main():
    source = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
    routes = block(source, r"^static void \(\*MenuHudMoveNudge\(int page\)\)\(int, int\) \{")
    nudge = block(source, r"^static void MenuTickElimNudge\(\) \{")
    for branch in ("ammoseg", "siwarn", "tonguecut"):
        line = next(line for line in nudge.splitlines() if f"else if ({branch})" in line or f"if ({branch})" in line)
        assert "SaveSettings" not in line, line
    overlay = nudge[nudge.index("else if (overlayhud)"):nudge.index("else if (lastnotice)")]
    assert "SaveSettings" not in overlay and "RequestDeferredSettingsSave" in overlay
    text = FIXTURE.replace("PRODUCTION", routes + "\n" + nudge)
    # NativeUiMenuNudge is called with three arguments.
    text = text.replace("STUB(NativeUiMenuNudge)", "static void NativeUiMenuNudge(int, int, bool) {}")
    with tempfile.TemporaryDirectory(prefix="skeeto-hud-move-") as temp:
        folder = Path(temp)
        exe = folder / "move.exe"
        compile_cpp([write_cpp(folder / "move.cpp", text)], exe,
                    flags=("/nologo", "/EHsc", "/std:c++17", "/utf-8"), includes=[CORE])
        check_fixture(exe)
    print("PASS HUD move saves once for tap and hold")


if __name__ == "__main__":
    main()
