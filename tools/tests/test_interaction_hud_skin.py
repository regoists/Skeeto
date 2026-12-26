"""Verify interaction HUD style selection, fill clipping and original-drawing fallback."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

PROGRAM = r"""
#include "hud/shared/skeeto_interaction_skin.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/shared/skeeto_world_hud_scale.h"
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

static int labels, panels, fills, meters, width;
static unsigned long g_teamWorldFont = 14;
unsigned long SurfAcquireWorldNamesFont(int tall, int* line) { *line = tall; return tall; }
int SurfTextWFont(unsigned long font, const wchar_t*) { return 4 * font; }
void SurfTextAt(unsigned long font, int, int, COLORREF, const wchar_t*) {
    assert(font >= 12 && font <= 22); ++labels;
}
void SurfFill(int x, int y, int r, int b) { assert(r > x && b > y); ++fills; }
namespace skfinish {
void Plate(int, int, int w, int h, COLORREF, int a) {
    assert(w > 0 && h > 0 && a > 0 && a <= 110); ++panels;
}
void Meter(int, int, int w, int h, float f, COLORREF, int) {
    assert(w > 0 && h > 0 && f == .5f); ++meters; width = w;
}
bool Icon(Mark, int, int, int, COLORREF, int) { return available; }
}
#define UiText(id,text) text
%WORLD%
#undef UiText
int main() {
    using namespace interaction_hud;
    assert(kDefaultStyle == 2);
    assert(NormalizeStyle(-1) == 2 && NormalizeStyle(3) == 3);
    assert(NextStyle(0, -1) == 3 && NextStyle(3, -1) == 2);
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
    for (float factor : {.5f, 1.f, 1.25f}) {
        WorldHudScale scale{factor};
        for (bool present : {true, false}) {
            available = present;
            for (int mode : {0, 1, 2, 3}) {
                g_worldInteractionStyle = mode;
                meters = draws = labels = fills = 0;
                WorldNoticeDrawActionProgress(300, 400, -1.f, 0.f, scale);
                assert(!meters && !draws && !labels && !fills);
                WorldNoticeDrawActionProgress(300, 400, .5f, 1.2f, scale);
                assert(labels == 1);
                if (mode == 3) assert(!draws && !meters && fills > 0);
                else if (present && mode) assert(draws == 2 && !meters);
                else assert(!draws && meters == 1 && width == scale.Px(86));
            }
            labels = panels = 0;
            WorldNoticeDrawTrophy(120, 90, 220, L"TANK", scale.Badge());
            WorldNoticeDrawRescue(120, 90, 220, scale.Badge());
            WorldNoticeDrawFriendlyFire(120, 90, 220, scale.Badge());
            WorldNoticeDrawBile(120, 90, 220, scale.Badge());
            WorldNoticeDrawWitchStartle(120, 90, 220, scale.Badge());
            assert(labels == 4 && panels == 1);
        }
    }
}
"""

world = (CORE / "hud/world/skeeto_world_notice.cpp").read_text(encoding="utf-8-sig")
PROGRAM = PROGRAM.replace("%WORLD%", "\n".join(
    block(world, rf"^(?:static )?void WorldNotice{fn}\(") for fn in
    ("Caption", "DrawTrophy", "DrawRescue", "DrawFriendlyFire", "DrawActionProgress", "DrawBile", "DrawWitchStartle")))

# Exercise the production table rows, not just the enum.
for file, key, var in [
    ("skeeto_team_world_hud_settings.cpp", "world_action_progress_style", "g_worldInteractionStyle"),
    ("skeeto_satellite_hud_settings.cpp", "interacthud_style", "g_selfInteractionStyle"),
]:
    settings = (CORE / "settings" / file).read_text(encoding="utf-8-sig")
    row = next(line for line in settings.splitlines() if f'SkeetoField("{key}", {var})' in line)
    PROGRAM = PROGRAM.replace("int main() {", f"""
int {var} = interaction_hud::kDefaultStyle;
static const SkeetoSettingsField k_{var}[] = {{ {row.strip()} }};
static int Parse_{var}(const char* value) {{
    SkeetoSettingsFieldsLoad(k_{var}, 1, "{key}", value, true);
    return {var};
}}
int main() {{
    assert({var} == 2 && Parse_{var}("0") == 0);
    assert(Parse_{var}("1") == 1);
    assert(Parse_{var}("3") == 3);
    assert(Parse_{var}("99") == 2);
""", 1)
PROGRAM = '#include "settings/skeeto_settings_fields.cpp"\n' + PROGRAM

with TemporaryDirectory(prefix="skeeto-interaction-hud-") as tmp:
    folder = Path(tmp)
    exe = folder / "interaction.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
