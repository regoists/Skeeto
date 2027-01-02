"""Check that an HFont keeps one raster size and is reused on repeat requests."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import ROOT, block
from test_support.harness import compile_run


FIXTURE = r"""
#include <windows.h>
#include <algorithm>
#include <cassert>
#include <cstring>
#include <map>
#include <string_view>
#include <tuple>
#include "bus/helpers/skeeto_surf_helpers.h"
static void* g_surf=(void*)1;
static bool g_sktUiFontsHold=false;
static int g_sktFontEpoch=1;
static int creates=0, resizes=0;
static int sizes[128]{}, weights[128]{}, effects[128]{};
static const char* faces[128]{};
static int lineReads=0;
static bool glyphOk=true;
unsigned long SurfMakeGameFontRaw(int tall,int weight,int flags,const char* face) {
    const auto id=++creates;
    if(!glyphOk) return 0;
    sizes[id]=tall;
    faces[id]=face;
    weights[id]=weight;
    effects[id]=flags;
    return id;
}
static bool SurfReconfigureOwnedFont(unsigned long id,int tall,int weight,int flags,const char* face) {
    ++resizes;
    if(!glyphOk) return false;

    // Model a Surface atlas that still has the first glyph raster keyed by HFont.
    assert(sizes[id]==tall && ((!faces[id] && !face) || (faces[id] && face && !std::strcmp(faces[id],face))) && weights[id]==weight && effects[id]==flags);
    return true;
}
static int SurfOwnedFontLinePx(unsigned long id,int) {
    ++lineReads;
    return sizes[id]+3;
}
"""
CASES = r"""
int main(){
    const auto fixedSmall=SurfAcquireFixedFont<18,650,1>();
    const auto large=SurfAcquireFixedFont<34,650,1>();
    const auto heavy=SurfAcquireFixedFont<34,700,1>();
    const auto shadow=SurfAcquireFixedFont<34,650,2>();
    assert(fixedSmall && large && heavy && shadow && creates==4);
    assert((SurfAcquireFixedFont<34,650,1>()==large));
    assert(sizes[fixedSmall]==18 && sizes[large]==34 && weights[heavy]==700 && effects[shadow]==2);

    // More simultaneous HUD roles than the old shared pool could hold.
    SurfOwnedHudFont roles[40]{};
    for(int i=0;i<40;++i){
        const auto font=HudAcquireLayoutFont(12+i,roles[i],650);
        assert(font && sizes[font]==12+i && roles[i].linePx==15+i);
    }
    assert(creates==44);

    SurfOwnedHudFont killFeed{}, preview{};
    const auto smallText=SurfAcquireOwnedHudFont(killFeed,17,650,1,"Microsoft YaHei");
    const auto largeText=SurfAcquireOwnedHudFont(killFeed,53,650,1,"Microsoft YaHei");
    assert(smallText && largeText && smallText!=largeText);
    assert(sizes[smallText]==17 && sizes[largeText]==53 && killFeed.linePx==56);
    assert(SurfAcquireOwnedHudFont(preview,53,650,1,"Microsoft YaHei")==largeText);
    const int before=creates;
    const int beforeRead=lineReads;
    for(int i=0;i<100;++i){
        assert(SurfAcquireOwnedHudFont(killFeed,17,650,1,"Microsoft YaHei")==smallText);
        assert(SurfAcquireOwnedHudFont(killFeed,53,650,1,"Microsoft YaHei")==largeText);
    }
    assert(creates==before && !resizes && lineReads==beforeRead);
    g_sktUiFontsHold=true;
    assert(!SurfAcquireOwnedHudFont(killFeed,74,650,1,"Microsoft YaHei") && creates==before);
    g_sktUiFontsHold=false;
    ++g_sktFontEpoch;
    assert(SurfAcquireOwnedHudFont(preview,53,650,1,"Microsoft YaHei")==largeText);
    assert(SurfAcquireOwnedHudFont(killFeed,53,650,1,"Microsoft YaHei")==largeText);
    assert(creates==before && resizes==1);
    glyphOk=false;
    for(int i=0;i<20;++i){
        assert(!SurfAcquireOwnedHudFont(killFeed,74,650,1,"Microsoft YaHei"));
        assert(!SurfAcquireOwnedHudFont(preview,74,650,1,"Microsoft YaHei"));
    }
    assert(creates==before+1 && !killFeed.linePx && !preview.linePx);
    glyphOk=true;
    ++g_sktFontEpoch;
    assert(SurfAcquireOwnedHudFont(preview,74,650,1,"Microsoft YaHei") && creates==before+2);
    int nameLine=0;
    const auto name=SurfAcquireWorldNamesFont(16,&nameLine);
    assert(name && nameLine==19 && !SurfAcquireWorldNamesFont(17,&nameLine));
    const auto alternate=SurfAcquireOwnedHudFont(killFeed,53,650,1,"Arial");
    assert(alternate && alternate!=largeText);
    assert(SurfAcquireOwnedHudFont(killFeed,53,650,1,"Microsoft YaHei")==largeText);
}
"""


ROLE_CASES = r"""
int main() {
    TeamHudEnsurePortraitFont();
    assert(creates == 1 && !g_teamFont && !g_teamFontLg);
    assert(sizes[g_teamFontSm] == 18 && weights[g_teamFontSm] == 600);
    TeamHudEnsureFonts();
    assert(creates == 3 && sizes[g_teamFont] == 22 && weights[g_teamFont] == 700);
    assert(sizes[g_teamFontLg] == 34 && weights[g_teamFontLg] == 800);
    KillStreakHudEnsureFonts();
    const auto initialTitle = streakFonts.title;
    const auto initialCount = streakFonts.count;
    assert(creates == 5 && sizes[initialTitle] == 16 && sizes[initialCount] == 34);
    assert(weights[initialTitle] == 800 && weights[initialCount] == 900);
    assert(effects[initialTitle] & kFontFlagOutline);
    for (int i = 0; i < 60; ++i) {
        TeamHudEnsureFonts();
        KillStreakHudEnsureFonts();
    }
    assert(creates == 5 && !resizes);

    g_sktUiFontsHold = true;
    ++g_sktFontEpoch;
    TeamHudInvalidateFonts();
    KillStreakHudInvalidateFont();
    TeamHudEnsureFonts();
    KillStreakHudEnsureFonts();
    assert(!g_teamFont && !g_teamFontSm && !g_teamFontLg);
    assert(!streakFonts.title && !streakFonts.count);
    g_sktUiFontsHold = false;
    TeamHudEnsureFonts();
    KillStreakHudEnsureFonts();
    assert(creates == 5 && resizes == 5);
    assert(streakFonts.title == initialTitle && streakFonts.count == initialCount);

    streakHud.titleFont = 18;
    KillStreakHudEnsureFonts();
    assert(sizes[streakFonts.title] == 18 && streakFonts.count == initialCount);
    const auto nextTitle = streakFonts.title;
    streakHud.countFont = 36;
    KillStreakHudEnsureFonts();
    assert(sizes[streakFonts.count] == 36 && streakFonts.title == nextTitle);
    g_hudResolutionScalePct = 200;
    TeamHudEnsureFonts();
    KillStreakHudEnsureFonts();
    assert(sizes[g_teamFont] == 44 && sizes[g_teamFontSm] == 36 && sizes[g_teamFontLg] == 36);
    assert(sizes[streakFonts.title] == 36 && sizes[streakFonts.count] == 72);
}
"""


def hud_roles() -> str:
    core = ROOT / "src/skeeto/core"
    team = (core / "hud/team/skeeto_team_hud.cpp").read_text(encoding="utf-8-sig")
    streak = (core / "hud/satellite/skeeto_killstreak_hud.cpp").read_text(encoding="utf-8-sig")
    layout = (core / "hud/shared/skeeto_hud_layout.cpp").read_text(encoding="utf-8-sig")
    return "\n".join((
        '#include "hud/team/skeeto_team_hud_fonts.h"',
        'int g_hudResolutionScalePct = 100;',
        'static TeamCardSettings cards; const TeamCardSettings& g_teamCards = cards;',
        block(layout, r"^int HudFontPx\("),
        team[team.index("static unsigned long g_teamFont ="):team.index("static void TeamHudDrawSiMark(")],
        '#include "hud/satellite/skeeto_killstreak_hud.h"',
        "static KillStreakHudSettings streakHud{};",
        block(streak, "struct KillStreakFonts") + ";",
        "static KillStreakFonts streakFonts;",
        block(streak, r"^static void KillStreakHudEnsureFonts\("),
        block(streak, r"^void KillStreakHudInvalidateFont\("),
    ))


def font_surface() -> str:
    """Run production font caching against the recording glyph backend."""
    surf = (ROOT / "src/skeeto/core/bus/helpers/skeeto_surf_helpers.cpp").read_text(encoding="utf-8")
    implementation = "\n".join((
        block(surf, r"^unsigned long SurfAcquireOwnedHudFont\("),
        block(surf, r"^unsigned long HudAcquireLayoutFont\("),
        block(surf, r"^unsigned long SurfAcquireWorldNamesFont\("),
    ))
    return FIXTURE + implementation + "\n"


if __name__ == "__main__":
    surface = font_surface()
    for cases in (CASES, hud_roles() + ROLE_CASES):
        with tempfile.TemporaryDirectory(prefix="skeeto-owned-hud-font-") as temp:
            compile_run(surface + cases, Path(temp))
    print("PASS exact font sharing, team portrait and streak roles, video hold and reload")
