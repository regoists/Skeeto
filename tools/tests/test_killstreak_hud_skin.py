"""Exercise style selection and complete-plate rendering for the special-infected streak HUD."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

owner = (CORE / "hud/satellite/skeeto_killstreak_hud.cpp").read_text(encoding="utf-8-sig")
table = block(owner, "static const SkeetoSettingsField kKillStreakFields")
# The field table restores the storage initializer, saves the row and normalizes on load.
assert 'SkeetoField("killstreakhud_style", g_killStreakHudStyle)' in table and "killstreak_hud::NormalizeStyle(v)" in table
assert "int g_killStreakHudStyle = killstreak_hud::kDefaultStyle;" in owner
assert "g_killStreakHudStyle = killstreak_hud::kDefaultStyle;" in block(owner, "void KillStreakSettingsResetDefaults")
paint = block(owner, "void KillStreakHudPaint")
assert paint.index("killstreak_hud::Resolve") < paint.index("killstreak_hud::Draw") < paint.index("skfinish::Plate")
menu = (CORE / "menu/pages/skeeto_stock_hud_menu.cpp").read_text(encoding="utf-8-sig")
assert "KillStreakHudMenuAction::CycleStyle" in menu and "CycleKillStreakHudStyle(dir);" in menu

PROGRAM = r"""
#include "hud/satellite/skeeto_killstreak_skin.h"
#include <cassert>
#include <cstring>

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
int main() {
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
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
