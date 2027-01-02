// Exercise the production time source boundary, event slots, settings and Paint in one x86 fixture.
#include "shared/skeeto_animation_clock.h"
#define SkeetoAnimationMs TestTick
#include "hud/world/skeeto_tank_rock_notice.cpp"
#undef SkeetoAnimationMs
#include "menu/pages/skeeto_boss_alert_menu.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "menu/shell/skeeto_menu_page.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_notice_hud_settings.h"
#include <cassert>
#include "test_support/guarded_entity.h"
#include <cstdarg>
#include <initializer_list>
#include <string>

static DWORD now = 1000, deferredAt;
static int saves, deferrals, accepts, backs, fonts, surfaces, samples, queries, bars, lastX, lastY;
static float remaining;
static bool active = true, preview, peer, held, fontReady = true;
static int choice, g_menuPage = kMenuPageTankRockNotice, g_menuSub;
static int entity[] = {49, 8};
static const char* ability = "ability_throw";
static std::string logLines;
DWORD TestTick() { return now; }
void RequestDeferredSettingsSave(std::uint32_t at) { ++deferrals; deferredAt = at; }
void SaveSettings() { ++saves; }
void Log(const char* fmt, ...) {
    char line[160]{};
    va_list args;
    va_start(args, fmt);
    vsprintf_s(line, fmt, args);
    va_end(args);
    logLines += line;
    logLines += '\n';
}
int MenuChoiceDigit() { return choice; }
bool MenuSelectChoice(int digit) { choice = digit; return true; }
static void MenuNavigate(int page) { g_menuPage = page; choice = 0; }
static void EngClientCmd(const char* cmd) {
    if (!strcmp(cmd, "play buttons/button14")) ++accepts;
    else { assert(!strcmp(cmd, "play buttons/button11")); ++backs; }
}
#define MenuFontAdjustHeld() held
#include "tank_rock_menu.inc"
#undef MenuFontAdjustHeld

// Other notice HUD rows and engine services.
bool g_optHudResolutionScale = false;
bool g_optFinaleRescueHud, g_optThrowNoticeHud, g_throwNoticeHudAbs, g_optCustomDirectorHud, g_optCfThrowVoice;
int g_throwNoticeHudAlign, g_throwNoticeHudOffX, g_throwNoticeHudOffY;
void ThrowNoticeHudClear() {}
void ThrowNoticeHudResetProjectiles() {}
void FinaleRescueHudReset() {}
std::atomic_bool g_run{true};
void* g_engine = entity;
int g_offAnimSequence = 0, g_offZombieClass = 4;
bool SkeetoFeaturesOn() { return active; }
bool EngInGame() { return true; }
bool EngDrawingLoading() { return false; }
int EvInt(void* ev, const char*, int) { return *static_cast<int*>(ev); }
const char* EvStr(void*, const char*, const char*) { ++queries; return ability; }
int EngPlayerForUserID(int id) { ++samples; return id; }
static void* current = entity;
void* EntGet(int) { return current; }
bool EntReadable(void* p) { return p == current; }
static int resolutions;
void sequence_activity::ResolveOnce() { ++resolutions; }
sequence_activity::Sample sequence_activity::Read(void*, int seq) { return {seq + 1, false}; }

bool HudMenuPage(int) { return preview; }
bool HudLayoutPeer(bool enabled, int) { return enabled && peer; }
bool MenuEnsureSurf() { ++surfaces; return true; }
bool SurfGetScreenSize(int* w, int* h) { *w = 1920; *h = 1080; return true; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&, int, int, int, const char*) {
    ++fonts; return fontReady ? fonts : 0;
}
int SurfTextWFont(unsigned long, const wchar_t*) { return 40; }
void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) {}
void skfinish::Plate(int x, int y, int, int, COLORREF, int) { lastX = x; lastY = y; }
void skfinish::Meter(int, int, int, int, float ratio, COLORREF, int) { ++bars; remaining = ratio; }
int skfinish::DigitsWidth(int, const wchar_t*) { return 50; }
bool skfinish::Digits(int, int, int, COLORREF, const wchar_t*, int) { return true; }

static std::string Snapshot() {
    static SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(), out.Size()};
}
static void Arm(int id) { TankRockNoticeOnAbilityUse(&id); }

static void CheckWrap() {
    SkeetoSettingsResetAll();
    SkeetoSettingsLoadLine("tank_rock_notice=1");
    // Both a zero deadline and a post-wrap deadline retain the full duration.
    for (DWORD start : {0u, 0u - 2200u, 0xfffffff0u}) {
        now = start;
        Arm(90);
        assert(TankRockNoticeAnyLive());
        const int drawn = bars;
        TankRockNoticePaint();
        assert(bars == drawn + 1 && remaining == 1.f);
        now += 1100;
        TankRockNoticePaint();
        assert(bars == drawn + 2 && remaining == .5f);
        now += 1099;
        assert(TankRockNoticeAnyLive());
        ++now;
        TankRockNoticePaint();
        assert(bars == drawn + 2 && !TankRockNoticeAnyLive());
    }

    now = 0xffffffe0u;
    for (int id = 1; id <= 4; ++id) {
        Arm(id);
        now += 16;
    }
    Arm(5);
    assert(TankRockNoticeLiveCount() == 4);
    const int before = resolutions;
    TankRockNoticePaint();
    TankRockNoticePaint();
    assert(resolutions == before + 1);
    TankRockNoticeClearUser(1);
    assert(TankRockNoticeLiveCount() == 4);
    TankRockNoticeClearUser(2);
    Arm(4);
    assert(TankRockNoticeLiveCount() == 3);
    TankRockNoticeClearUser(3);
    TankRockNoticeClearUser(5);
    TankRockNoticeOnRockKilled();
    assert(!TankRockNoticeAnyLive());
}

int main() {
    SkeetoSettingsResetAll();
    const auto& hud = g_tankRockNoticeHud;
    const std::string defaults = Snapshot();
    assert(defaults.find("tank_rock_notice=0\ntank_rock_notice_ms=2200\ntankrocknoticehud_abs=0\n"
        "tankrocknoticehud_align=4\ntankrocknoticehud_offset_x=0\ntankrocknoticehud_offset_y=56\n"
        "tankrocknoticehud_font=18\ntankrocknoticehud_scale=100\n") != defaults.npos);
    Arm(11);
    TankRockNoticePaint();
    assert(!queries && !surfaces && !samples && !deferrals && !TankRockNoticeAnyLive());
    preview = true;
    TankRockNoticePaint();
    assert(!resolutions && !samples && bars == 3 && fonts == 1 && deferrals == 1 && deferredAt == now + 800);
    assert(hud.position.absolute && hud.position.y == 56);
    preview = false;
    assert(TankRockNoticeMenuKey(1) && hud.enabled && saves == 1 && accepts == 1);
    ability = "other";
    Arm(11);
    ability = "ability_throw";
    active = false;
    Arm(11);
    active = true;
    Arm(0);
    assert(!TankRockNoticeAnyLive());
    Arm(11);
    TankRockNoticePaint();
    assert(samples == 1 && bars == 4 && fonts == 1 && remaining == 1.f);
    assert(lastX == hud.position.x && lastY == hud.position.y);

    // An active throw keeps its duration. Font reload may retry next frame.
    assert(TankRockNoticeMenuKey(2) && saves == 1);
    held = true;
    assert(TankRockNoticeMenuAdjust(1) && hud.durationMs == 2800 && hud.font == 18);
    now += 1100;
    TankRockNoticeHudInvalidateFont();
    fontReady = false;
    TankRockNoticePaint();
    assert(fonts == 2 && bars == 4 && samples == 1);
    fontReady = true;
    TankRockNoticePaint();
    assert(fonts == 3 && bars == 5 && remaining == .5f && samples == 1);
    assert(TankRockNoticeMenuKey(3) && TankRockNoticeMenuAdjust(-1));
    assert(hud.font == 16 && hud.scale == 100);
    held = false;
    assert(TankRockNoticeMenuAdjust(1) && hud.scale == 105);
    assert(TankRockNoticeMenuKey(4) && TankRockNoticeMenuAdjust(1) && hud.font == 18);
    TankRockNoticeHudNudgeScreen(28, -4);
    assert(hud.position.x == lastX + 28 && hud.position.y == 52 && deferredAt == now + 400);
    assert(TankRockNoticeMenuKey(5) && !hud.position.absolute && hud.position.y == 56);
    assert(saves == 6 && accepts == 2 && logLines.find("pos reset\nmenu: tankRockNotice=1") != logLines.npos);
    assert(!TankRockNoticeMenuKey(6));

    Arm(22);
    TankRockNoticeOnRockKilled();
    TankRockNoticePaint();
    assert(bars == 7 && samples == 2 && fonts == 4 && remaining == 1.f);
    TankRockNoticeClearUser(11);
    TankRockNoticeOnRockKilled();
    assert(!TankRockNoticeAnyLive());
    peer = true;
    TankRockNoticePaint();
    assert(bars == 10 && samples == 2);
    peer = false;
    Arm(33);
    assert(TankRockNoticeMenuKey(1) && !hud.enabled && !TankRockNoticeAnyLive());
    TankRockNoticePaint();
    assert(bars == 10 && samples == 2);
    assert(TankRockNoticeMenuKey(1) && !TankRockNoticeAnyLive());
    Arm(44);
    SkeetoSettingsLoadLine("tank_rock_notice=0");
    assert(!TankRockNoticeAnyLive());
    SkeetoSettingsLoadLine("tank_rock_notice=1");
    SkeetoSettingsLoadLine("tank_rock_notice_ms=52");
    assert(hud.durationMs == 400);
    SkeetoSettingsLoadLine("tank_rock_notice_ms=20000");
    SkeetoSettingsLoadLine("tankrocknoticehud_font=100");
    SkeetoSettingsLoadLine("tankrocknoticehud_scale=102");
    ClampTankRockNoticeHud();
    assert(hud.durationMs == 10000 && hud.font == 72 && hud.scale == 100);
    assert(TankRockNoticeMenuKey(2) && TankRockNoticeMenuAdjust(-1) && hud.durationMs == 1800);

    Arm(55);
    now += 1799;
    assert(TankRockNoticeAnyLive());
    ++now;
    assert(!TankRockNoticeAnyLive());
    Arm(66);
    TankRockNoticeClear();
    assert(!TankRockNoticeAnyLive() && hud.enabled);
    Arm(77);
    SkeetoSettingsResetAll();
    assert(!TankRockNoticeAnyLive() && Snapshot() == defaults);
    assert(TankRockNoticeMenuKey(0) && backs == 1 && !TankRockNoticeMenuAdjust(1));
    CheckWrap();
    GuardedEntity memory;
    memcpy(memory.data, entity, sizeof(entity));
    current = memory.data;
    TankRockNoticeSlot slot{};
    slot.userId = 22;
    for (int* field : {&g_offZombieClass, &g_offAnimSequence}) {
        const int saved = *field;
        *field = memory.end - 1;
        TankRockNoticeSampleKind(slot);
        assert(!slot.kind);
        *field = saved;
    }
    TankRockNoticeSampleKind(slot);
    assert(slot.kind);
    current = entity;
}
