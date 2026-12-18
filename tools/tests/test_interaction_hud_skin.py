"""Verify interaction HUD style selection, fill clipping and original-drawing fallback."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

PROGRAM = r"""
#include "hud/shared/skeeto_interaction_skin.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <initializer_list>

static int lookups, draws, fillEnd;
static bool available = true;
static float fillUv;
static const char* material;
int SurfHudMat(const char* name) { ++lookups; material = name; return 12; }
bool SurfHudMatSize(int id, int* w, int* h) {
    assert(id == 12);
    *w = available ? 1024 : 64;
    *h = available ? 256 : 64;
    return true;
}
void SurfColor(int, int, int, int) {}
bool SurfDrawTexturedUv(int x0, int, int x1, int, int id, float, float t0, float u1, float) {
    assert(id == 12 && x1 > x0);
    ++draws;
    if (t0 > 0.8f) { fillEnd = x1; fillUv = u1; }
    return true;
}

int main() {
    using namespace interaction_hud;
    assert(kDefaultStyle == 2);
    assert(NormalizeStyle(-1) == 2 && NormalizeStyle(3) == 3);
    assert(NextStyle(1) == 2 && NextStyle(2) == 3 && NextStyle(3) == 0 && NextStyle(0) == 1);
    assert(!Resolve(3) && lookups == 0);
    assert(!Resolve(0) && lookups == 0);
    available = false;
    assert(!Resolve(1) && draws == 0);
    available = true;
    for (int mode : {1, 2}) {
        auto skin = Resolve(mode);
        assert(skin && strstr(material, mode == 1 ? "style_1" : "style_2"));
        const int height = Height(skin, 200);
        assert(height > 20 && height < 40);
        draws = 0;
        assert(Draw(skin, 10, 20, 200, height, 0.f) && draws == 1);
        draws = 0;
        assert(Draw(skin, 10, 20, 200, height, 0.5f) && draws == 2);
        assert(std::abs(fillUv - 0.5f) < 0.001f);
        const int half = fillEnd;
        assert(Draw(skin, 10, 20, 200, height, 1.f));
        assert(fillUv == 1.f && fillEnd > half && fillEnd < 210);
    }
}
"""

# Exercise the real registry predicates and parsers, not just the enum.
for owner, file, key, var in [
    ("TeamWorld", "skeeto_team_world_hud_settings.cpp", "world_action_progress_style", "g_worldInteractionStyle"),
    ("Satellite", "skeeto_satellite_hud_settings.cpp", "interacthud_style", "g_selfInteractionStyle"),
]:
    settings = (CORE / "settings" / file).read_text(encoding="utf-8-sig")
    owned = block(settings, f"static bool {owner}HudKeyOwned")
    load = next(line for line in settings.splitlines() if f'"{key}=%d"' in line)
    save = block(settings, f"static void {owner}HudSettingsSave")
    reset = block(settings, f"void {owner}HudSettingsResetDefaults")
    assert f'"{key}=%d\\n"' in save and f"{var}," in save
    assert f"{var} = interaction_hud::kDefaultStyle;" in reset
    PROGRAM = PROGRAM.replace("int main() {", f"""
{owned}
int {var} = interaction_hud::kDefaultStyle;
static bool Parse{owner}(const char* line) {{ int v = 0; {load} return false; }}
int main() {{
    assert({owner}HudKeyOwned("{key}"));
    assert({var} == 2 && Parse{owner}("{key}=0") && {var} == 0);
    assert(Parse{owner}("{key}=1") && {var} == 1);
    assert(Parse{owner}("{key}=3") && {var} == 3);
    assert(Parse{owner}("{key}=99") && {var} == 2);
""", 1)

with TemporaryDirectory(prefix="skeeto-interaction-hud-") as tmp:
    folder = Path(tmp)
    exe = folder / "interaction.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
