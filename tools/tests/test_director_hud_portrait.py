"""Check the Director HUD death marker on the shared survivor portrait path."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import ROOT, compile_run


BOUNDARIES = r"""
#include <cassert>
#include <cstdint>

struct TeamHudSlot { bool present, dead, incap; uint32_t steamAccount; int character; };
static bool missing;
static int red, green, blue, alpha, drawnId, drawnRed, drawnGreen, drawnBlue, drawnAlpha;
static int fills, lines;
static uint32_t account;
static int character;
static bool incap;
int TeamHudBindPlayerFace(uint32_t a, int ch, bool down) {
    account = a; character = ch; incap = down;
    return missing ? -1 : a ? 101 : 102;
}
void SurfColor(int r, int g, int b, int a) { red = r; green = g; blue = b; alpha = a; }
void SurfDrawTextured(int, int, int, int, int id) {
    drawnId = id; drawnRed = red; drawnGreen = green; drawnBlue = blue; drawnAlpha = alpha;
}
void SurfFill(int, int, int, int) { ++fills; }
void SurfLine(int x0, int y0, int x1, int y1) {
    assert(x0 >= 10 && x0 < 46 && x1 >= 10 && x1 < 46);
    assert(y0 >= 20 && y0 < 56 && y1 >= 20 && y1 < 56);
    assert(x0 < x1 && (lines == 0 ? y0 < y1 : y0 > y1));
    ++lines;
}
int HudScalePx(int px, int) { return px; }
"""

CASES = r"""
int main() {
    TeamHudSlot player{true, false, false, 9, 2};
    const auto check = [&](const TeamHudSlot* slot, int id, int markerLines) {
        drawnId = fills = lines = 0;
        paint(slot, 1, 10, 20, 36, 100);
        assert(drawnId == id && lines == markerLines);
    };
    check(&player, 101, 0);
    assert(drawnRed == 255 && drawnGreen == 255 && drawnBlue == 255 && drawnAlpha == 255);
    player.incap = true;
    check(&player, 101, 0);
    assert(incap && account == 9 && character == 2);
    player.incap = false;
    player.dead = true;
    check(&player, 101, 2);
    assert(drawnRed < 160 && drawnGreen < 160 && drawnBlue < 160);
    player.steamAccount = 0;
    check(&player, 102, 2);
    missing = true;
    check(&player, 0, 2);
    assert(fills == 1);
    missing = false;
    player.dead = false;
    check(&player, 102, 0);
    assert(drawnRed == 255 && drawnAlpha == 255);
    check(nullptr, 102, 0);
    assert(drawnAlpha == 90 && character == 1);
}
"""


def main():
    path = ROOT / "src/skeeto/core/hud/satellite/skeeto_hud_nest_paint.cpp"
    source = path.read_text(encoding="utf-8-sig")
    start = source.index("\t\tconst bool present = sp && sp->present;", source.index("void DirectorHudPaint()"))
    end = source.index("\n\t}\n\tif (preview)", start)
    production = "void paint(const TeamHudSlot* sp, int c, int fx, int fy, int face, int sc) {\n" + source[start:end] + "\n}\n"
    with TemporaryDirectory(prefix="skeeto-director-portrait-") as temp:
        compile_run(BOUNDARIES + production + CASES, Path(temp))
    print("PASS Director HUD portrait: alive, incapacitated, dead, missing texture, revived and preview")


if __name__ == "__main__":
    main()
