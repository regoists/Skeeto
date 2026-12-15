"""Verify shared stock SI portraits and their HUD adapters."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import ROOT, block, compile_run


SOURCE = r"""
#include <Windows.h>
#include <cassert>
#include <cstring>
#include "hud/skeeto_infected_portrait.h"
#include "killfeed/skeeto_killfeed_types.h"

const char* loaded = nullptr;
int material = 97, lookups = 0, draws = 0;
COLORREF tint = 0;
int opacity = 0;
int SurfHudMat(const char* name) { loaded = name; ++lookups; return material; }
void SurfColor(int r, int g, int b, int a) { tint = RGB(r, g, b); opacity = a; }
void SurfDrawTextured(int l, int t, int r, int b, int tex) {
    assert(l == 78 && t == 178 && r == 122 && b == 222 && tex == material);
    ++draws;
}
int HudScalePx(int px, int) { return px; }
"""

CASES = r"""
int main() {
    const char* names[] = {"smoker", "boomer", "hunter", "spitter", "jockey", "charger"};
    for (int zc = 1; zc <= 6; ++zc) {
        assert(HudBindInfectedPortrait(zc) == material);
        assert(!strcmp(loaded + strlen("vgui/hud/zombieteamimage_"), names[zc - 1]));
    }
    assert(HudBindInfectedPortrait(8) == material && !strcmp(loaded, "vgui/hud/zombieteamimage_tank"));
    for (const auto zc : {-1, 0, 7, 9, 255}) assert(HudBindInfectedPortrait(zc) < 0);
    assert(lookups == 7); // Unsupported classes never touch the material cache.
    for (int kind : {kKfVicPlayer, kKfVicWitch}) assert(KillFeedBindVictimPortrait(kind) < 0);
    assert(lookups == 7);
    assert(KillFeedBindVictimPortrait(kKfVicHunter) == 97 && strstr(loaded, "_hunter"));
    assert(KillFeedBindVictimPortrait(kKfVicSmoker) == 97 && strstr(loaded, "_smoker"));
    assert(KillFeedBindVictimPortrait(kKfVicBoomer) == 97 && strstr(loaded, "_boomer"));
    assert(KillFeedBindVictimPortrait(kKfVicSpitter) == 97 && strstr(loaded, "_spitter"));
    assert(KillFeedBindVictimPortrait(kKfVicJockey) == 97 && strstr(loaded, "_jockey"));
    assert(KillFeedBindVictimPortrait(kKfVicCharger) == 97 && strstr(loaded, "_charger"));
    assert(KillFeedBindVictimPortrait(kKfVicTank) == 97 && strstr(loaded, "_tank"));
    SilentSiDrawWarningIcon(1, false, 100, 200, 100, 170, RGB(222, 158, 52));
    assert(draws == 1 && opacity == 170 && tint == RGB(222, 158, 52)); // Tongue ready
    SilentSiDrawWarningIcon(4, true, 100, 200, 100, 255, CLR_INVALID);
    assert(draws == 2 && opacity == 255 && tint == RGB(255, 255, 255)); // Preserve stock color
    material = -1;
    SilentSiDrawWarningIcon(2, true, 100, 200, 100, 255, CLR_INVALID);
    assert(draws == 2); // Caller retains its text when no texture can be bound.
}
"""


def main():
    path = ROOT / "src/skeeto/core/clientux/listen/skeeto_silent_si.cpp"
    warning = block(path.read_text(encoding="utf-8-sig"), "void SilentSiDrawWarningIcon")
    killfeed = ROOT / "src/skeeto/core/killfeed/skeeto_killfeed_mod.cpp"
    victim = block(killfeed.read_text(encoding="utf-8-sig"), "int KillFeedBindVictimPortrait")
    with TemporaryDirectory(prefix="skeeto-infected-portraits-") as temp:
        compile_run(SOURCE + "#include <initializer_list>\n" + warning + "\n" + victim + "\n" + CASES, Path(temp))
    print("PASS stock infected portraits, unsupported classes, warning and tongue tint")


if __name__ == "__main__":
    main()
