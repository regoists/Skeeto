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
    with tempfile.TemporaryDirectory(prefix="skeeto-owned-hud-font-") as temp:
        compile_run(font_surface() + CASES, Path(temp))
    print("PASS fresh glyph handles for distinct sizes, shared exact matches, video hold and reload")
