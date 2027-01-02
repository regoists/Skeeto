"""Replay world-feedback art, Tank rock tickets, their menu edits and persisted settings."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, compile_run, write_cpp


def check_world_state(folder: Path, source: str, settings: str):
    # Exercise event publication, Paint and expiry together. The action-progress
    # renderer has its own suite fixture and must never run in these marker cases.
    flags = source[source.index("bool g_optWorldFriendlyFire ="):source.index("int g_worldInteractionStyle =")]
    storage = source[source.index("bool g_optWorldRockSkeet ="):source.index("// Small captions")]
    controls = settings[settings.index("static bool s_worldBlackWhite"):settings.index("static void TeamHudCardPositionSave")]
    option = next(line.strip() for line in settings.splitlines() if 'SkeetoField("world_black_white"' in line)
    rescue = (CORE / "hud/world/skeeto_rescue_notice.cpp").read_text(encoding="utf-8-sig")
    paint = block(source, r"^void WorldNoticePaint\(")
    actions = block(paint, r"^\tif \(actions\) \{")
    write_cpp(folder / "world_notice_state.inc", "\n".join((
        flags, storage, controls, "static const auto badgeField = " + option.removesuffix(",") + ";",
        rescue[rescue.index("bool g_optWorldRescue ="):rescue.index("static bool WorldNoticeEventIsLocal")],
        rescue[rescue.index("static bool RescueTrackWanted()"):rescue.index("static bool WorldNoticeReadLocalPin")],
        block(rescue, r"^static void WorldNoticeTriggerRescue\("),
        block(source, r"^static int WorldNoticeFade\("),
        block(source, r"^static void WorldNoticePaintBlackWhite\("),
        block(source, r"^bool WorldNoticeWanted\("),
        paint.replace(actions, "if (actions) assert(false);"),
        source[source.index("void WorldNoticeSetFriendlyFire("):],
    )))
    exe = folder / "world_state.exe"
    compile_cpp([Path(__file__).with_name("test_world_notice_state.cpp")], exe,
                flags=(*CPP17, "/O2"), includes=[folder, CORE])
    check_fixture(exe, folder)


def check_tank_rock(folder: Path):
    menu = (CORE / "menu/pages/skeeto_boss_alert_menu.cpp").read_text(encoding="utf-8-sig")
    write_cpp(folder / "tank_rock_menu.inc", block(menu, "bool TankRockNoticeMenuKey")
              + "\n" + block(menu, "bool TankRockNoticeMenuAdjust"))
    exe = folder / "tank_rock.exe"
    compile_cpp([Path(__file__).with_name("test_tank_rock_notice.cpp"),
                 CORE / "settings/skeeto_notice_hud_settings.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp",
                 CORE / "hud/shared/skeeto_hud_layout.cpp",
                 CORE / "shared/skeeto_ui_text.cpp"],
                exe, flags=(*CPP17, "/O2", "/FItest_support/hud_layout_clock.h"), includes=[folder, CORE])
    check_fixture(exe, folder)


def main():
    base = CORE
    source = (base / "hud/world/skeeto_world_notice.cpp").read_text(encoding="utf-8-sig")
    settings = (base / "settings/skeeto_team_world_hud_settings.cpp").read_text(encoding="utf-8-sig")
    menu = (base / "menu/pages/skeeto_world_hud_menu.cpp").read_text(encoding="utf-8-sig")
    voice = (base / "menu/pages/skeeto_voice_menu.cpp").read_text(encoding="utf-8-sig")
    styles = settings[settings.index("static void ClearHiddenRockSkeetNotice()"):
                      settings.index("static bool s_worldBlackWhite")]
    rows = settings[settings.index("SkeetoField<WorldNoticeBadge::"):settings.index('SkeetoField("world_ff_notice",')]
    fields = "static const SkeetoSettingsField fields[] = {\n" + rows + "};\n"

    names = ("static bool WorldNoticeTryDrawBadge", "void WorldNoticeDrawMeleeSkeet",
             "void WorldNoticeDrawLevel", "void WorldNoticeDrawSkeet", "void WorldNoticeDrawTongueCut",
             "void WorldNoticeDrawCrown", "void WorldNoticeDrawRockSkeet",
             "void WorldNoticeDrawTankSlayer", "void WorldNoticeDrawBlackWhite")
    prelude = r"""
#include "hud/world/skeeto_world_notice.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/shared/skeeto_interaction_skin.h"
#include "settings/skeeto_settings_fields.cpp"
#include "menu/pages/skeeto_world_hud_menu.h"
#include "menu/pages/skeeto_voice_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include <cassert>
#include <cstring>
#include <cstdio>
static int saves, choice, clears;
static int g_menuPage, g_menuSub, g_bwSelfHudScale = 100;
void StaggerHudCycleStyle() { assert(false); }
bool g_optWorldRockSkeet;
int g_worldInteractionStyle = 2;
void WorldNoticeClearRockSkeet() { ++clears; }
void SaveSettings() { ++saves; }
void SiHeadMarkAdjustColor(int) { assert(false); }
void MenuBumpHudScale(int&, int) { assert(false); }
int MenuChoiceDigit() { return choice; }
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
    WorldNoticeToggleTexture(WorldNoticeBadge::Level);
    draw(1);
    assert(lookups == 7 && draws == 7 && classic == 1 && label == 8);
    draw(0);
    assert(lookups == 8 && draws == 8 && classic == 1);
    WorldNoticeToggleTexture(WorldNoticeBadge::Crown);
    draw(5);
    assert(lookups == 8 && draws == 8 && classic == 2);
    draw(6);
    assert(lookups == 9 && draws == 9 && classic == 2);
    WorldNoticeToggleTexture(WorldNoticeBadge::Level);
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
    WorldNoticeToggleTexture(WorldNoticeBadge::RockSkeet);
    WorldNoticeDrawRockSkeet(100, 200, 183);
    assert(lookups == 13 && draws == 11 && thickLines > before && label == 16);
    assert(g_worldNoticeTextureStyles & WorldNoticeBadgeBit(WorldNoticeBadge::PerfectCrown));
    WorldNoticeDrawTankSlayer(100, 200, 183);
    assert(draws == 12 && !strcmp(path, "skeeto/world_notice/tank_slayer"));
    WorldNoticeToggleTexture(WorldNoticeBadge::TankSlayer);
    WorldNoticeDrawTankSlayer(100, 200, 183);
    assert(draws == 12 && classic == 6);
    WorldNoticeDrawBlackWhite(100, 200, 183, 140, WorldNoticeBadge::BlackWhite);
    assert(draws == 13 && !strcmp(path, "skeeto/world_notice/black_white"));
    WorldNoticeToggleTexture(WorldNoticeBadge::BlackWhite);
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
    SkeetoSettingsFieldsReset(fields, _countof(fields));
    assert(g_worldNoticeTextureStyles == 2047 && !clears);
    saves = 0;
    g_menuPage = kMenuPageBwSelfHud;
    choice = 2;
    assert(BwSelfHudMenuAdjustImpl(-1) && saves == 1);
    assert(g_worldNoticeTextureStyles == 1023);
    g_menuPage = kMenuPageWorldNoticeBlackWhite;
    assert(WorldHudPagesMenuAdjust(1) && saves == 2);
    assert(g_worldNoticeTextureStyles == 511);
    choice = 3;
    assert(!WorldHudPagesMenuAdjust(-1) && saves == 2);

    auto load = [](const char* key, const char* value) {
        SkeetoSettingsFieldsLoad(fields, _countof(fields), key, value, true);
    };
    load("world_notice_texture_styles", "0");
    assert(g_worldNoticeTextureStyles == 384);
    load("world_extra_notice_texture_styles", "2");
    load("world_rock_skeet_texture", "0");
    load("world_notice_texture_styles", "1");
    load("world_extra_notice_texture_styles", "8");
    load("world_notice_texture_styles", "128");
    load("world_notice_texture_styles", "-1");
    load("world_rock_skeet_texture", "bad");
    load("WORLD_ROCK_SKEET_TEXTURE", "1");
    assert(g_worldNoticeTextureStyles == (1u | WorldNoticeBadgeBit(WorldNoticeBadge::BlackWhite)));
    load("world_rock_skeet_texture", "-1");
    assert(g_worldNoticeTextureStyles == 641);
    load("world_rock_skeet_notice", "1");
    assert(!clears);
    load("world_rock_skeet_notice", "0");
    assert(clears == 1 && saves == 2);
    static SkeetoSettingsSnapshot out;
    SkeetoSettingsFieldsSave(out, fields, _countof(fields));
    assert(out.Valid() && !strcmp(out.Data(),
        "world_notice_texture_styles=1\nworld_rock_skeet_notice=0\n"
        "world_rock_skeet_texture=1\nworld_extra_notice_texture_styles=2\n"));
    SkeetoSettingsFieldsReset(fields, _countof(fields));
    assert(g_worldNoticeTextureStyles == 2047 && clears == 1 && saves == 2);
}
"""
    with TemporaryDirectory(prefix="skeeto-world-notice-style-") as temp:
        scale = (base / "hud/shared/skeeto_world_hud_scale.h").read_text(encoding="utf-8").replace("#pragma once", "")
        compile_run(scale + prelude + styles + fields
                    + block(menu, "static constexpr WorldNoticeBadge WorldNoticeMenuBadge") + "\n"
                    + block(menu, "static WorldNoticeBadge WorldNoticeMenuStyleBadge") + "\n"
                    + block(menu, "bool WorldHudPagesMenuAdjust") + "\n"
                    + block(voice, "static bool BwSelfHudMenuAdjustImpl") + "\n"
                    + "\n".join(block(source, name) for name in names)
                    + cases, Path(temp))
        check_world_state(Path(temp), source, settings)
        check_tank_rock(Path(temp))
    print("PASS world feedback textures, independent self/teammate art, fallback and Tank rock ticket lifecycle")


if __name__ == "__main__":
    main()
