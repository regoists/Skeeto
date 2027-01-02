#include "hud/satellite/skeeto_killstreak_skin.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <cstring>
#include "hud/shared/skeeto_hud_finish.h"
#include <atomic>
#include "shared/skeeto_animation_clock.h"

// Drive the actual event and Paint paths with independent animation and uptime clocks.
static DWORD tick = 9000;
static std::uint32_t animation = 2000;
#define GetTickCount() tick
#define SkeetoAnimationMs() animation
#include "hud/satellite/skeeto_killstreak_hud.cpp"
#undef SkeetoAnimationMs
#undef GetTickCount

static bool available = true, drawn = true;
static int lookups, draws, opacity, texHeight;
static const char* material;
int SurfHudMat(const char* name) { ++lookups; material = name; return 12; }
bool SurfHudMatSize(int id, int* w, int* h) {
    assert(id == 12);
    *w = available ? 1024 : 64;
    *h = texHeight;
    return true;
}
void SurfColor(int r, int g, int b, int a) { assert(r == 255 && g == 255 && b == 255); opacity = a; }
bool SurfDrawTexturedUv(int x, int y, int x1, int y1, int id, float s, float t, float u, float v) {
    assert(x == 8 && y == 10 && x1 == 368 && y1 > y && id == 12);
    assert(s == 0 && t == 0 && u == 1 && v > .5f && v <= 1);
    ++draws;
    return drawn;
}
void* g_engine = &tick;
std::atomic_bool g_run{true};
bool g_optHudResolutionScale;
bool EngInGame() { return true; }
bool EngDrawingLoading() { return false; }
bool SkeetoFeaturesOn() { return true; }
bool HudLayoutPeer(bool, int) { return false; }
bool MenuEnsureSurf() { return true; }
bool SurfGetScreenSize(int*, int*) { return false; }
void RequestDeferredSettingsSave(std::uint32_t) {}
void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) { assert(false); }
int SurfTextWFont(unsigned long, const wchar_t*) { assert(false); return 0; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&, int, int, int, const char*) { return 0; }
namespace skfinish {
void Plate(int, int, int, int, COLORREF, int) { assert(false); }
int DigitsWidth(int, const wchar_t*) { assert(false); return 0; }
bool Digits(int, int, int, COLORREF, const wchar_t*, int) { assert(false); return false; }
bool Icon(Mark, int, int, int, COLORREF, int) { assert(false); return false; }
}

static bool preview;
bool HudMenuPage(int) { return preview; }
void SkeetoGameRoot(char* root, size_t) { *root = 0; }
static int plays;
void PlayHitSound(const char* path) { ++plays; assert(!strcmp(path, "skeeto/streak/b.mp3")); }
static bool hasFiles;
int DlcForEachGameGlob(const char*, void (*fn)(const char*, void*), void* ctx) {
    if (!hasFiles) return 0;
    fn("a.mp3", ctx);
    fn("A.MP3", ctx);
    fn("b.mp3", ctx);
    return 3;
}
void Log(const char*, ...) {}

static void settings() {
    const auto& hud = g_killStreakHud;
    SkeetoSettingsResetAll();
    assert(!KillStreakHudWanted() && !hud.enabled && !hud.sound);
    assert(hud.style == 1 && hud.windowSec == 8 && hud.titleFont == 16 && hud.countFont == 34);
    preview = true;
    assert(KillStreakHudWanted() && !KillStreakHudActiveAt(animation));
    preview = false;
    SkeetoSettingsLoadLine("killstreakhud=1");
    SkeetoSettingsLoadLine("killstreakhud_style=0");
    SkeetoSettingsLoadLine("killstreakhud_window=0");
    SkeetoSettingsLoadLine("killstreakhud_scale=107");
    SkeetoSettingsLoadLine("killstreakhud_font_title=-7");
    SkeetoSettingsLoadLine("killstreakhud_font_count=999");
    assert(KillStreakHudWanted() && !hud.style && !hud.windowSec && hud.scale == 105);
    assert(hud.titleFont == 10 && hud.countFont == 72);
    KillStreakHudAdjust(KillStreakAdjustment::Style, -1);
    KillStreakHudAdjust(KillStreakAdjustment::Window, 1);
    assert(hud.windowSec == 3 && hud.style == 2);
    SkeetoSettingsLoadLine("killstreakhud_style=99");
    SkeetoSettingsLoadLine("killstreakhud_window=7");
    assert(hud.style == 1 && hud.windowSec == 8);
    assert(!KillStreakToggleSound() && !hud.sound);
    hasFiles = true;
    assert(KillStreakToggleSound() && hud.sound && !plays);
    assert(KillStreakCycleSound() && plays == 1);
    static SkeetoSettingsSnapshot state;
    assert(SkeetoSettingsSaveAll(state));
    assert(strstr(state.Data(), "killstreakhud_sound=1\nkillstreakhud_sound_file=skeeto/streak/b.mp3\nkillstreakhud_abs=0\n"));
    KillStreakHudOnSpecialDeath("Smoker");
    KillStreakHudOnSpecialDeath("Hunter");
    KillStreakHudOnSpecialDeath("Survivor");
    assert(!KillStreakHudActiveAt(animation));
    KillStreakHudOnSpecialDeath("Tank");
    assert(KillStreakHudActiveAt(animation));
    KillStreakHudAdjust(KillStreakAdjustment::Window, 1);
    assert(!KillStreakHudActiveAt(animation));
    KillStreakHudToggle();
    assert(!KillStreakHudWanted() && hud.sound);
    SkeetoSettingsResetAll();
    assert(!hud.sound && !hud.soundFile[0] && hud.scale == 100);
    assert(hud.titleFont == 16 && hud.countFont == 34);
}
static void triple() {
    KillStreakHudClear();
    KillStreakHudOnSpecialDeath("Smoker");
    KillStreakHudOnSpecialDeath("Hunter");
    KillStreakHudOnSpecialDeath("Tank");
}

static void rollover() {
    SkeetoSettingsLoadLine("killstreakhud=1");
    SkeetoSettingsLoadLine("killstreakhud_sound=1");
    SkeetoSettingsLoadLine("killstreakhud_sound_file=skeeto/streak/b.mp3");
    for (std::uint32_t start : {0u, 0u - 2000u, 0u - 1500u}) {
        animation = start;
        tick = 700;
        triple();
        assert(KillStreakHudActiveAt(start));
        KillStreakHudPaint();
        assert(KillStreakHudActiveAt(start + 1999u));
        assert(!KillStreakHudActiveAt(start + 2000u));
        animation += 2000u;
        KillStreakHudPaint();
        assert(!KillStreakHudActiveAt(start));
    }

    for (DWORD gap : {7999ul, 8000ul}) {
        KillStreakHudClear();
        tick = 0ul - 7000ul;
        KillStreakHudOnSpecialDeath("Smoker");
        KillStreakHudOnSpecialDeath("Hunter");
        tick += gap;
        KillStreakHudOnSpecialDeath("Tank");
        assert(KillStreakHudActiveAt(animation) == (gap < 8000));
    }

    // Tick zero is a legal first kill, and a scheduled sound may fall on either side of it.
    animation = 3000;
    for (DWORD start : {0ul, 0ul - 1000ul, 0ul - 500ul}) {
        tick = start;
        triple();
        assert(KillStreakHudActiveAt(animation));
        plays = 0;
        KillStreakHudPaint();
        assert(plays == 0);
        tick += 999;
        KillStreakHudPaint();
        assert(plays == 0);
        ++tick;
        KillStreakHudPaint();
        KillStreakHudPaint();
        assert(plays == 1);
    }
    // No Paint while the HUD is hidden. Returning inside the notice still
    // plays once. Returning at or after expiry cannot replay an old sound.
    for (DWORD gap : {1999ul, 2000ul, 5000ul}) {
        triple();
        const int before = plays;
        animation += gap;
        tick += gap;
        KillStreakHudPaint();
        KillStreakHudPaint();
        assert(plays == before + (gap < 2000));
        assert(KillStreakHudActiveAt(animation) == (gap < 2000));
        KillStreakHudOnSpecialDeath("Tank");
        assert(KillStreakHudActiveAt(animation)); // still inside the eight-second streak
    }
    const int beforeDisable = plays;
    triple();
    KillStreakHudToggle();
    tick += 1000;
    KillStreakHudPaint();
    assert(plays == beforeDisable && !KillStreakHudWanted());
    KillStreakHudToggle();
    triple();
    SkeetoSettingsResetAll();
    tick += 1000;
    KillStreakHudPaint();
    assert(plays == beforeDisable && !KillStreakHudWanted());
}

int main() {
    settings();
    rollover();
    using namespace killstreak_hud;
    static_assert(kDefaultStyle == 1);
    static_assert(NextStyle(0, -1) == 2 && NextStyle(2, -1) == 1);
    static_assert(NextStyle(1) == 2 && NextStyle(2) == 0 && NextStyle(0) == 1);
    static_assert(NormalizeStyle(-1) == 1 && NormalizeStyle(9) == 1);
    assert(!Resolve(0) && lookups == 0);
    texHeight = 256;
    available = false;
    assert(!Resolve(1) && draws == 0);
    available = true;
    auto red = Resolve(1);
    assert(red && strstr(material, "style_1") && red.plate->subtitle.bottom > red.plate->title.bottom);
    assert(Height(red, 360) >= 72 && Height(red, 360) <= 80);
    assert(Draw(red, 8, 10, 360, Height(red, 360), 140) && draws == 1 && opacity == 140);
    assert(!Resolve(2)); // Reject an error/wrong-sized material.
    texHeight = 512;
    auto violet = Resolve(2);
    assert(violet && strstr(material, "style_2") && violet.plate->subtitle.bottom == 0);
    assert(violet.plate->count.right < violet.plate->title.left);
    assert(Height(violet, 360) > 100 && Height(violet, 360) < 120);
    drawn = false;
    assert(!Draw(violet, 8, 10, 360, Height(violet, 360), 255) && draws == 2);
}
