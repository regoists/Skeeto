"""Exercise the adjustable HUD font owner independently of the shared pool."""
from pathlib import Path
import tempfile

from test_chapstats_pages import ROOT, block
from test_last_music import compile_run


FIXTURE = r"""
#include <windows.h>
#include <cassert>
#include <cstring>
#include "bus/helpers/skeeto_surf_helpers.h"
static void* g_surf=(void*)1;
static bool g_sktUiFontsHold=false;
static int g_sktFontEpoch=1;
static int creates=0, resizes=0;
static int sizes[32]{};
static const char* faces[32]{};
static int lineReads=0;
static bool glyphOk=true;
unsigned long SurfMakeGameFontRaw(int tall,int,int,const char* face) {
    const auto id=++creates;
    if(!glyphOk) return 0;
    sizes[id]=tall;
    faces[id]=face;
    return id;
}
static bool SurfReconfigureOwnedFont(unsigned long id,int tall,int,int,const char* face) {
    ++resizes;
    if(!glyphOk) return false;
    sizes[id]=tall;
    faces[id]=face;
    return true;
}
static int SurfOwnedFontLinePx(unsigned long id,int) {
    ++lineReads;
    return sizes[id]+3;
}
"""
CASES = r"""
int main(){
    // The old allocator stops growing after six sizes of the same font.
    for(int px=12;px<=22;px+=2)
        assert(SurfAcquireVguiFont(px,650,1));
    const auto approximate=SurfAcquireVguiFont(34,650,1);
    assert(approximate && sizes[approximate]==22 && creates==6);

    SurfOwnedHudFont killFeed{}, ammo{};
    const auto k=SurfAcquireOwnedHudFont(killFeed,17,650,1,"Microsoft YaHei");
    const auto a=SurfAcquireOwnedHudFont(ammo,40,800,2);
    assert(k && a && k!=a && sizes[k]==18 && sizes[a]==40 && creates==8);
    assert(killFeed.linePx==21 && ammo.linePx==43 && faces[a]==nullptr);
    for(int px=18;px<=72;++px) {
        assert(SurfAcquireOwnedHudFont(killFeed,px,650,1,"Microsoft YaHei")==k);
        assert(sizes[k]==((px+1)&~1));
        assert(killFeed.linePx==sizes[k]+3 && std::strcmp(faces[k],"Microsoft YaHei")==0);
        assert(sizes[a]==40 && sizes[approximate]==22 && creates==8);
    }
    assert(SurfAcquireOwnedHudFont(ammo,64,800,2)==a && sizes[a]==64);
    const int before=resizes;
    const int beforeLineReads=lineReads;
    assert(SurfAcquireOwnedHudFont(ammo,64,800,2)==a && resizes==before && lineReads==beforeLineReads);
    g_sktUiFontsHold=true;
    assert(!SurfAcquireOwnedHudFont(ammo,70,800,2) && resizes==before);
    g_sktUiFontsHold=false;
    assert(SurfAcquireOwnedHudFont(ammo,70,800,2)==a && sizes[a]==70);
    ++g_sktFontEpoch;
    assert(SurfAcquireOwnedHudFont(ammo,70,800,2)==a && creates==8);
    glyphOk=false;
    assert(!SurfAcquireOwnedHudFont(ammo,72,800,2));
    const int failed=resizes;
    for(int i=0;i<20;++i) assert(!SurfAcquireOwnedHudFont(ammo,72,800,2));
    assert(resizes==failed && creates==8);
    glyphOk=true;
    assert(SurfAcquireOwnedHudFont(ammo,74,800,2)==a && sizes[a]==74);
}
"""
if __name__ == "__main__":
    surf = (ROOT / "src/skeeto/core/bus/helpers/skeeto_surf_helpers.cpp").read_text(encoding="utf-8")
    pool_start = surf.index("struct SurfFontCacheEntry {")
    pool_stop = surf.index("// Six exact name sizes", pool_start)
    family_start = surf.index("static constexpr int kSurfFontFamilyMax")
    implementation = "\n".join((
        surf[pool_start:pool_stop],
        surf[family_start:surf.index(";", family_start) + 1],
        block(surf, r"^static int SurfNormalizeVguiFontTall\([^;\n]+\{"),
        block(surf, r"^unsigned long SurfAcquireVguiFont\([^;\n]+\{"),
        block(surf, r"^unsigned long SurfAcquireOwnedHudFont\("),
    ))
    with tempfile.TemporaryDirectory(prefix="skeeto-owned-hud-font-") as temp:
        compile_run(FIXTURE + implementation + CASES, Path(temp))
    print("PASS shared-pool saturation, requested sizes, independent handles, refresh and failure budget")
