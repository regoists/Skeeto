"""Exercise style selection and complete-plate rendering for the special-infected streak HUD."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

owner = (CORE / "hud/satellite/skeeto_killstreak_hud.cpp").read_text(encoding="utf-8-sig")
paint = block(owner, "void KillStreakHudPaint")
assert paint.index("killstreak_hud::Resolve") < paint.index("killstreak_hud::Draw") < paint.index("skfinish::Plate")

PROGRAM = r"""
#include "hud/satellite/skeeto_killstreak_skin.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <cstring>
#include "hud/shared/skeeto_hud_finish.h"
#include <atomic>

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
// The owner and field table are linked intact. No engine calls are needed for these paths.
void* g_engine = nullptr;
std::atomic_bool g_run{true};
bool g_optHudResolutionScale;
bool EngInGame() { return true; }
bool EngDrawingLoading() { return false; }
bool SkeetoFeaturesOn() { return true; }
bool HudLayoutPeer(bool, int) { return false; }
bool MenuEnsureSurf() { return false; }
bool SurfGetScreenSize(int*, int*) { return false; }
void RequestDeferredSettingsSave(std::uint32_t) {}
void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) { assert(false); }
int SurfTextWFont(unsigned long, const wchar_t*) { assert(false); return 0; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&, int, int, int, const char*) { assert(false); return 0; }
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
    assert(KillStreakHudWanted() && !KillStreakHudActiveAt(0));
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
    assert(!KillStreakHudActiveAt(0));
    KillStreakHudOnSpecialDeath("Tank");
    assert(KillStreakHudActiveAt(0));
    KillStreakHudAdjust(KillStreakAdjustment::Window, 1);
    assert(!KillStreakHudActiveAt(0));
    KillStreakHudToggle();
    assert(!KillStreakHudWanted() && hud.sound);
    SkeetoSettingsResetAll();
    assert(!hud.sound && !hud.soundFile[0] && hud.scale == 100);
    assert(hud.titleFont == 16 && hud.countFont == 34);
}
int main() {
    settings();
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
"""
with TemporaryDirectory(prefix="skeeto-killstreak-hud-") as tmp:
    folder = Path(tmp)
    exe = folder / "streak.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM),
                 CORE / "hud/satellite/skeeto_killstreak_hud.cpp",
                 CORE / "hud/shared/skeeto_hud_layout.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "shared/skeeto_ui_text.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp"],
                exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE])
    check_fixture(exe)
