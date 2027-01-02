"""Compile the equipment icon renderer with a recording Surface stub."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_owned_hud_fonts import font_surface
from test_support.harness import compile_run


FIXTURE = r"""
#include <cassert>
#include <cwchar>
#include "hud/team/skeeto_team_hud_icons.cpp"

static TeamCardSettings cards;
const TeamCardSettings& g_teamCards = cards;
int g_hudResolutionScalePct = 100;
static int expectedPx = 18;
const wchar_t* const g_uiEnglishText[kUiTextCapacity]{};

enum class Texture { Standalone, Sheet, Missing };
static Texture texture;
static int draws, fills, labels, alpha;
struct Blit { int x0, y0, x1, y1, id; float s0, t0, s1, t1; };
static Blit last;

void SurfColor(int, int, int, int a) { alpha = a; }
void SurfFill(int, int, int, int) { ++fills; }
void SurfTextAt(unsigned long font, int, int, COLORREF, const wchar_t* text) {
    assert(font && sizes[font] == expectedPx && weights[font] == 600 && text && *text);
    assert(effects[font] == (kFontFlagAntiAlias | kFontFlagDropShadow));
    ++labels;
}
int SurfHudMat(const char* name) {
    if (texture == Texture::Standalone && !std::strcmp(name, "vgui/hud/icon_rifle")) return 1;
    if (texture == Texture::Sheet && !std::strcmp(name, "vgui/hud/iconsheet")) return 2;
    return -1;
}
bool SurfHudMatSize(int id, int* tw, int* th) {
    assert(id == 1);
    *tw = 120;
    *th = 30;
    return true;
}
bool SurfDrawTexturedUv(int x0, int y0, int x1, int y1, int id,
                       float s0, float t0, float s1, float t1) {
    ++draws;
    last = {x0, y0, x1, y1, id, s0, t0, s1, t1};
    return true;
}

int main() {
    texture = Texture::Standalone;
    TeamHudDrawWepIconLetterbox(10, 20, 80, 40, TW_M16, nullptr);
    assert(draws == 1 && last.id == 1 && alpha == 255);
    assert(last.x0 == 10 && last.y0 == 30 && last.x1 == 90 && last.y1 == 50);
    assert(last.s0 == 0.0f && last.s1 == 1.0f);

    TeamHudSetIconAlpha(96);
    TeamHudSetIconMirror(true);
    TeamHudDrawIconEx(10, 20, 80, 40, TW_M16, nullptr, false, false);
    assert(draws == 2 && alpha == 96 && last.y0 == 20 && last.y1 == 60);
    assert(last.s0 == 0.5f && last.s1 == 0.0f); // mirrored, cropped fill path
    TeamHudSetIconAlpha(255);
    TeamHudSetIconMirror(false);

    texture = Texture::Sheet;
    TeamHudDrawWepIconLetterbox(10, 20, 80, 40, TW_M16, nullptr);
    assert(draws == 3 && last.id == 2 && alpha == 255);
    assert(last.s0 == 128.0f / 512 && last.t0 == 384.0f / 512);
    assert(last.s1 == 320.0f / 512 && last.t1 == 448.0f / 512);

    texture = Texture::Missing;
    assert(!TeamHudTryDrawWepIconLetterbox(10, 20, 80, 40, TW_M16, nullptr));
    assert(draws == 3 && fills == 0 && labels == 0); // CS2 can fall through to its atlas.
    assert(!creates); // A texture hit and the non-text path need no label font.

    // A missing item can be the first HUD drawn after startup or a UI reload.
    TeamHudDrawIcon(10, 20, 32, 32, TW_Kit, nullptr);
    assert(draws == 3 && fills == 1 && labels == 1);
    TeamHudDrawWepIconLetterbox(10, 20, 80, 40, TW_M16, nullptr);
    assert(draws == 3 && fills == 1 && labels == 2);
    TeamHudDrawIcon(10, 20, 80, 40, TW_Melee, "unknown");
    assert(draws == 3 && fills == 1 && labels == 2 && creates == 1);
    TeamHudDrawWepIconLetterbox(10, 20, 80, 40, TW_Kit, nullptr);
    assert(fills == 1 && labels == 3); // Letterboxed items have no backdrop.
    SurfOwnedHudFont card;
    assert(HudAcquireLayoutFont(18, card, 600) && creates == 1); // Same raster as the team card.

    cards.font = 32;
    g_hudResolutionScalePct = 150;
    expectedPx = 40;
    TeamHudDrawIcon(10, 20, 32, 32, TW_Kit, nullptr);
    assert(creates == 2 && labels == 4 && fills == 2);
    ++g_sktFontEpoch;
    g_sktUiFontsHold = true;
    TeamHudDrawIcon(10, 20, 32, 32, TW_Kit, nullptr);
    assert(creates == 2 && labels == 4 && fills == 2);
    g_sktUiFontsHold = false;
    g_hudResolutionScalePct = 65;
    cards.font = 10;
    expectedPx = 14;
    glyphOk = false;
    for (int i = 0; i < 60; ++i) TeamHudDrawIcon(10, 20, 32, 32, TW_Kit, nullptr);
    assert(creates == 3 && labels == 4 && fills == 2);
    glyphOk = true;
    ++g_sktFontEpoch;
    TeamHudDrawIcon(10, 20, 32, 32, TW_Kit, nullptr);
    assert(creates == 4 && labels == 5 && fills == 3);
}
"""


def main():
    with TemporaryDirectory(prefix="skeeto-team-icons-") as temp:
        compile_run(font_surface() + FIXTURE, Path(temp))
    print("PASS equipment icon letterbox, mirrored fill and atlas/text fallbacks")


if __name__ == "__main__":
    main()
