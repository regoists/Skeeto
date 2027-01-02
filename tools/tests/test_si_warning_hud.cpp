#include "clientux/listen/skeeto_silent_si.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "menu/pages/skeeto_si_warning_hud_menu.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <string>

// Other rows in the production notice HUD table.
bool g_optFinaleRescueHud, g_optTankRockNotice, g_tankRockNoticeHudAbs;
int g_tankRockNoticeMs, g_tankRockNoticeHudAlign, g_tankRockNoticeHudOffX, g_tankRockNoticeHudOffY;
int g_tankRockNoticeHudFont, g_tankRockNoticeHudScale;
bool g_optThrowNoticeHud, g_throwNoticeHudAbs, g_optCustomDirectorHud, g_optCfThrowVoice;
int g_throwNoticeHudAlign, g_throwNoticeHudOffX, g_throwNoticeHudOffY;
void NoticeHudOnTankRockDisabled() {}
void NoticeHudClampTankRockNoticeMs() {}
void ThrowNoticeHudClear() {}
void ThrowNoticeHudResetProjectiles() {}
void FinaleRescueHudReset() {}
void TankRockNoticeHudResetPos() {}
void TankRockNoticeClear() {}
void TankRockNoticeHudInvalidateFont() {}

static DWORD now = 1000, deadline;
static int saves, deferred, accepts, backs;
DWORD TestTick() { return now; }
void RequestDeferredSettingsSave(std::uint32_t when) { ++deferred; deadline = when; }
void SaveSettings() { ++saves; }
void EngClientCmd(const char* cmd) {
    if (!strcmp(cmd, "play buttons/button14")) ++accepts;
    else { assert(!strcmp(cmd, "play buttons/button11")); ++backs; }
}
int g_menuPage = kMenuPageSiWarningHud, g_menuSub;
void MenuNavigate(int page, int sub, int, int) { g_menuPage = page; g_menuSub = sub; MenuClearChoice(); }
struct MenuChrome {};
static std::wstring rows;
void MenuPagePaint::Line(int, MenuRowStyle, const wchar_t* text, COLORREF) const { rows += text; }
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() {}
static void Draw() {
    MenuChrome chrome;
    bool themed = false;
    MenuPagePaint ui{chrome, themed};
    rows.clear();
    SiWarningHudMenuPaint(ui);
}

bool g_optHudResolutionScale = false;
static bool preview, peer, surface = true, screen = true;
static int width = 1920, height = 1080, touches, epoch, measured;
static int g_hudFont = 1;
static constexpr int kSurfOwnedFontMinPx = 12;
struct Font { int linePx; } hudLayoutFontSlot, siWarnIconFontSlot;
static bool HudMenuPage(int) { return preview; }
static bool HudLayoutPeer(bool visible, int) { return visible && peer; }
static bool MenuEnsureSurf() { ++touches; return surface; }
static void HudStatusEnsureFont() {}
bool SurfGetScreenSize(int* w, int* h) { *w = width; *h = height; return screen; }
static int HudAcquireLayoutFont(int px, Font& font, int) { return font.linePx = (std::max)(px, 12); }
static int SurfUiFontEpoch() { return epoch; }
static int SurfTextWFont(unsigned long font, const wchar_t* s) { ++measured; return int(wcslen(s) * font / 2); }
struct Badge { int kind, nearSi, x, y, w, h, scale, alpha; };
static Badge badge;
static void SilentSiDrawWarningBadge(int kind, bool nearSi, int x, int y, int w, int h, int scale,
                                     unsigned long, int, int, int alpha) {
    badge = {kind, int(nearSi), x, y, w, h, scale, alpha};
}
#include "si_warning.inc"

static std::string Snapshot() {
    static SkeetoSettingsSnapshot out;
    out.Reset();
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(), out.Size()};
}
static void Check(const char* text) { assert(Snapshot().find(text) != std::string::npos); }

int main() {
    SkeetoSettingsResetAll();
    Check("client_si_spawn_hud=0\nclient_si_proximity_hud=0\nsi_warning_hud_style=0\n"
          "si_warning_hud_abs=0\nsi_warning_hud_align=4\nsi_warning_hud_off_x=0\nsi_warning_hud_off_y=72\nsi_warning_hud_scale=100\n");
    SilentSiWarningHudPaint();
    assert(!touches && !measured && !deferred);
    auto& spawn = g_silentSiSlots[1];
    auto& nearby = g_silentSiSlots[2];
    spawn.hudUntil = nearby.hudUntil = now + 200;
    spawn.zombieClass = 3;
    nearby.zombieClass = 6;
    nearby.hudProximity = true;
    assert(SiWarningHudMenuKey(2));
    SilentSiWarningHudPaint();
    assert(!touches && !measured);
    g_silentSiSettings.enabled = true;
    g_silentSiSettings.proximity = false;
    SilentSiWarningHudPaint();
    assert(badge.kind == 6 && badge.nearSi && badge.alpha == 255 && measured == 6);
    assert(badge.y == 72 && badge.x == (width - badge.w) / 2 && deferred == 1 && deadline == now + 800);
    assert(SiWarningHudMenuKey(1));
    SilentSiWarningHudPaint();
    assert(badge.kind == 3 && !badge.nearSi && deferred == 1 && measured == 6);
    assert(SiWarningHudMenuKey(2));
    assert(SiWarningHudMenuKey(3) && saves == 3);
    assert(SiWarningHudMenuAdjust(-1) && SiWarningHudMenuKey(4) && saves == 4);
    assert(SiWarningHudMenuAdjust(1) && saves == 5);
    Draw();
    assert(rows.find(L"105%") != rows.npos);
    assert(SiWarningHudMenuKey(5) && saves == 6);
    Check("si_warning_hud_style=1\nsi_warning_hud_abs=0\nsi_warning_hud_align=4\nsi_warning_hud_off_x=0\nsi_warning_hud_off_y=72\nsi_warning_hud_scale=105\n");
    now += 90;
    SiWarningHudNudge(32, -1);
    Check("si_warning_hud_off_x=872\nsi_warning_hud_off_y=71\n");
    assert(saves == 6 && deferred == 2 && deadline == now + 400);
    width = 640; height = 480;
    SilentSiWarningHudPaint();
    assert(badge.x == width - badge.w);
    Check("si_warning_hud_off_x=872\n");
    now += 120; badge = {};
    SilentSiWarningHudPaint();
    assert(!badge.kind && !spawn.hudUntil && !nearby.hudUntil);
    peer = true;
    SilentSiWarningHudPaint();
    assert(badge.kind == 1 && badge.alpha == 190);
    assert(SiWarningHudMenuKey(1));
    badge = {};
    SilentSiWarningHudPaint();
    assert(!badge.kind);
    preview = true;
    SilentSiWarningHudPaint();
    assert(badge.kind == 1 && badge.alpha == 190);
    assert(SiWarningHudMenuKey(0) && backs == 1 && g_menuPage == kMenuPageCustomHudHub);
}
