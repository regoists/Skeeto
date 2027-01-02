"""Verify the world-feedback style uses the intended cached material or original art."""
import _fixture_paths
import re
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import ROOT, block, compile_run


def main():
    base = ROOT / "src/skeeto/core"
    source = (base / "hud/world/skeeto_world_notice.cpp").read_text(encoding="utf-8-sig")
    settings = (base / "settings/skeeto_team_world_hud_settings.cpp").read_text(encoding="utf-8-sig")
    style_line = next(line for line in source.splitlines()
                      if line.startswith("unsigned g_worldNoticeTextureStyles = "))
    header = (base / "hud/satellite/skeeto_hud.h").read_text(encoding="utf-8-sig")
    enum = header[header.index("enum class WorldNoticeBadge"):header.index("extern unsigned g_worldNoticeTextureStyles")]
    menu = (base / "menu/pages/skeeto_client_feature_menu.h").read_text(encoding="utf-8-sig")
    pages = "\n".join("constexpr int " + name + " = " + value + ";"
                      for name, value in re.findall(
                          r"SKEETO_MENU_PAGE\((kMenuPageWorldNotice\w+), (\d+)\)",
                          (base / "menu/shell/skeeto_menu_page_ids.inl").read_text()))
    assert '"world_notice_texture_styles=%u\\n"' in block(settings, "static void WorldNoticeOriginalStylesSave")
    assert "g_worldNoticeTextureStyles = kWorldNoticeAllTextures;" in block(settings, "static void TeamWorldHudSettingsReset")

    # The production mask loader, behind the line splitting the registry performs.
    load_styles = ("static int g_teamHudX[8], g_teamHudY[8];\n"
                   + block(settings, "static void TeamWorldHudSettingsLoad") + "\n"
                   + "bool loadStyles(const char* line) { const char* eq = strchr(line, '=');\n"
                   + " char key[64]{}; memcpy(key, line, eq - line); TeamWorldHudSettingsLoad(key, eq + 1); return true; }\n")

    names = ("static bool WorldNoticeTryDrawBadge", "void WorldNoticeDrawMeleeSkeet",
             "void WorldNoticeDrawLevel", "void WorldNoticeDrawSkeet", "void WorldNoticeDrawTongueCut",
             "void WorldNoticeDrawCrown", "void WorldNoticeDrawRockSkeet",
             "void WorldNoticeDrawTankSlayer", "void WorldNoticeDrawBlackWhite")
    prelude = r"""
#include <windows.h>
#include <cassert>
#include <cstring>
#include <cstdio>
static int lookups, draws, classic, label, tintA, size = 128, id = 4, thickLines;
static bool drawOk = true;
static const char* path;
static unsigned long g_worldKillFont = 1, g_worldNoticeFont = 1;
int WorldNoticeKillPx(int v) { return v; }
int g_hudResolutionScalePct = 100;
namespace skfinish {
bool ready;
int hearts;
bool LastLife(int x,int y,int r,int a) {
    assert(x==100 && y==200 && (r==20 || r==28) && a==183);
    ++hearts;
    return ready;
}
}
void TeamHudFillChamfer(int, int, int, int, int) {}
int SurfHudMat(const char* mat) { ++lookups; path = mat; return id; }
bool SurfHudMatSize(int texture, int* w, int* h) {
    if (texture < 0) return false;
    *w = *h = size;
    return true;
}
bool SurfDrawTexturedUv(int x0, int y0, int x1, int y1, int tex, float s0, float t0, float s1, float t1) {
    assert(x0 < 100 && x1 > 100 && x0+x1 == 200);
    assert(y0 < 200 && y1 > 200 && y0+y1 == 400);
    assert(tex == id && s0 == 0.f && t0 == 0.f && s1 == 1.f && t1 == 1.f);
    ++draws;
    return drawOk;
}
void SurfColor(int r, int g, int b, int a) { if (r==255 && g==255 && b==255) tintA=a; }
void SurfLine(int,int,int,int) {}
void SurfOutline(int,int,int,int) {}
void SurfFill(int,int,int,int) {}
void WorldNoticeThickLine(int,int,int,int,int,int,int,int,int) { ++thickLines; }
void WorldNoticeDrawTechDiamond(int,int,int,int,int,int,int) { ++classic; }
int SurfTextWFont(unsigned long,const wchar_t*) { return 8; }
void SurfTextAt(unsigned long,int,int,COLORREF,const wchar_t*) { ++label; }
"""
    cases = r"""
void draw(int index) {
    if (index == 0) WorldNoticeDrawMeleeSkeet(100, 200, 183);
    else if (index == 1) WorldNoticeDrawLevel(100, 200, 183);
    else if (index == 2) WorldNoticeDrawSkeet(100, 200, 183);
    else if (index == 3) WorldNoticeDrawTongueCut(100, 200, 183);
    else WorldNoticeDrawCrown(100, 200, 183, index - 3);
}
int main() {
    assert(g_worldNoticeTextureStyles == kWorldNoticeAllTextures);
    const char* mats[] = {"melee_skeet", "level", "skeet", "tongue_cut", "melee_crown", "crown", "perfect_crown"};
    for (int i = 0; i < 7; ++i) {
        draw(i);
        assert(!strncmp(path, "skeeto/world_notice/", 20) && !strcmp(path+20, mats[i]));
    }
    assert(lookups == 7 && draws == 7 && classic == 0 && label == 7 && tintA == 183);
    assert(WorldNoticeMenuStyleBadge(kMenuPageWorldNoticeLevel, 2) == WorldNoticeBadge::Level);
    assert(WorldNoticeMenuStyleBadge(kMenuPageWorldNoticeLevel, 3) == WorldNoticeBadge::Count);
    assert(WorldNoticeMenuStyleBadge(kMenuPageWorldNoticeCrown, 2) == WorldNoticeBadge::Crown);
    assert(WorldNoticeMenuStyleBadge(kMenuPageWorldNoticeCrown, 3) == WorldNoticeBadge::PerfectCrown);
    g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(WorldNoticeBadge::Level);
    draw(1);
    assert(lookups == 7 && draws == 7 && classic == 1 && label == 8);
    draw(0);
    assert(lookups == 8 && draws == 8 && classic == 1);
    g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(WorldNoticeBadge::Crown);
    draw(5);
    assert(lookups == 8 && draws == 8 && classic == 2);
    draw(6);
    assert(lookups == 9 && draws == 9 && classic == 2);
    g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(WorldNoticeBadge::Level);
    id = -1;
    draw(1);
    assert(lookups == 10 && draws == 9 && classic == 3);
    id = 4; size = 32;
    draw(1);
    assert(lookups == 11 && draws == 9 && classic == 4);
    size = 128; drawOk = false;
    draw(1);
    assert(lookups == 12 && draws == 10 && classic == 5 && label == 14);
    assert(WorldNoticeMenuStyleBadge(kMenuPageWorldNoticeRockSkeet, 2) == WorldNoticeBadge::RockSkeet);
    assert(WorldNoticeMenuStyleBadge(kMenuPageWorldNoticeRockSkeet, 3) == WorldNoticeBadge::Count);
    assert(g_worldNoticeTextureStyles & WorldNoticeBadgeBit(WorldNoticeBadge::RockSkeet));
    drawOk = true;
    const int before = thickLines;
    WorldNoticeDrawRockSkeet(100, 200, 183);
    assert(!strcmp(path, "skeeto/world_notice/rock_skeet") && draws == 11 && thickLines == before);
    g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(WorldNoticeBadge::RockSkeet);
    WorldNoticeDrawRockSkeet(100, 200, 183);
    assert(lookups == 13 && draws == 11 && thickLines > before && label == 16);
    assert(g_worldNoticeTextureStyles & WorldNoticeBadgeBit(WorldNoticeBadge::PerfectCrown));
    WorldNoticeDrawTankSlayer(100, 200, 183);
    assert(draws == 12 && !strcmp(path, "skeeto/world_notice/tank_slayer"));
    g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(WorldNoticeBadge::TankSlayer);
    WorldNoticeDrawTankSlayer(100, 200, 183);
    assert(draws == 12 && classic == 6);
    WorldNoticeDrawBlackWhite(100, 200, 183, 140, WorldNoticeBadge::BlackWhite);
    assert(draws == 13 && !strcmp(path, "skeeto/world_notice/black_white"));
    g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(WorldNoticeBadge::BlackWhite);
    assert(skfinish::hearts == 0);
    const int classicLines = thickLines;
    skfinish::ready = true;
    WorldNoticeDrawBlackWhite(100, 200, 183, 140, WorldNoticeBadge::BlackWhite);
    assert(skfinish::hearts == 1 && draws == 13 && thickLines == classicLines);
    skfinish::ready = false;
    WorldNoticeDrawBlackWhite(100, 200, 183, 140, WorldNoticeBadge::BlackWhite);
    assert(draws == 13 && thickLines > classicLines);
    WorldNoticeDrawBlackWhite(100, 200, 183, 200, WorldNoticeBadge::SelfBlackWhite);
    assert(draws == 14 && !strcmp(path, "skeeto/world_notice/black_white"));
    id = -1;
    const int beforeMissing = thickLines;
    WorldNoticeDrawBlackWhite(100, 200, 183, 200, WorldNoticeBadge::SelfBlackWhite);
    assert(draws == 14 && thickLines > beforeMissing);
    g_worldNoticeTextureStyles = kWorldNoticeAllTextures;
    assert(loadStyles("world_notice_texture_styles=0"));
    assert(g_worldNoticeTextureStyles == (kWorldNoticeNewStyleMask | kWorldNoticeRockSkeetTexture));
    assert(loadStyles("world_extra_notice_texture_styles=2"));
    assert(loadStyles("world_rock_skeet_texture=0"));
    assert(loadStyles("world_notice_texture_styles=1"));
    assert(g_worldNoticeTextureStyles == (1u | WorldNoticeBadgeBit(WorldNoticeBadge::BlackWhite)));
}
"""
    with TemporaryDirectory(prefix="skeeto-world-notice-style-") as temp:
        scale = (base / "hud/shared/skeeto_world_hud_scale.h").read_text(encoding="utf-8").replace("#pragma once", "")
        compile_run(scale + prelude + enum + style_line + "\n" + load_styles + pages + "\n"
                    + block(menu, "inline constexpr WorldNoticeBadge WorldNoticeMenuBadge") + "\n"
                    + block(menu, "inline WorldNoticeBadge WorldNoticeMenuStyleBadge") + "\n"
                    + "\n".join(block(source, name) for name in names)
                    + cases, Path(temp))
    print("PASS world feedback textures, independent self/teammate art, and absent/failed textures")


if __name__ == "__main__":
    main()
