"""Exercise the textured shove HUD without launching the game."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

owner = (CORE / "hud/satellite/skeeto_adren_shove_hud.cpp").read_text(encoding="utf-8-sig")
settings = (CORE / "settings/skeeto_satellite_hud_settings.cpp").read_text(encoding="utf-8-sig")
menu = (CORE / "menu/pages/skeeto_satellite_menu.cpp").read_text(encoding="utf-8-sig")
assert 'SkeetoField("shovehud_texture", g_shoveHudTexture)' in settings, "textured shove HUD must persist"
paint = block(owner, "void ShoveHudPaint")
assert "shove_hud::Draw" in paint
assert "shove_art::Acquire" in paint
assert "SurfFill(sx, tickY" not in paint
assert "ShoveHudMenuAction::ToggleTexture" in menu

PROGRAM = """
#include "hud/satellite/skeeto_shove_hud_skin.h"
#include <cassert>
#include <cstring>
#include <vector>
struct Call { int x, y, x1, y1; float s, t, u, v; };
static std::vector<Call> calls;
static bool available=true, draw=true;
static int lookups;
int SurfHudMat(const char* name) { assert(std::strcmp(name, "skeeto/shove/fatigue")==0); return ++lookups; }
bool SurfHudMatSize(int, int* w, int* h) { *w=available?512:64; *h=256; return true; }
void SurfColor(int r,int g,int b,int a) { assert(r==255 && g==255 && b==255 && a==255); }
bool SurfDrawTexturedUv(int x,int y,int x1,int y1,int,float s,float t,float u,float v) {
    assert(x1>x && y1>y && s>=0 && s<u && u<=1 && t>=0 && t<v && v<=1);
    calls.push_back({x,y,x1,y1,s,t,u,v});
    return draw;
}
int main() {
    using namespace shove_hud;
    assert(!Resolve(false) && lookups==0);
    available=false;
    assert(!Resolve(true));
    available=true;
    const int id=Resolve(true);
    draw=false;
    assert(!Draw(id, 3,9, 140,72, 27, 23,47,14,4, 6,3,.5f) && calls.size()==1);
    draw=true;
    calls.clear();
    assert(Draw(id, 3,9, 140,72, 27, 23,47,14,4, 6,3,.5f));
    assert(calls.size()==11 && calls[0].x==3 && calls[2].x1==143);
    assert(calls[0].x1==calls[1].x && calls[1].x1==calls[2].x);
    assert(calls[3].s > calls[6].s); // blue glyph comes after the empty glyph in the atlas.
    assert(calls[10].x1 < calls[9].x1 && calls[10].u < calls[9].u);
    calls.clear();
    assert(Draw(id, 0,0, 302,72, 27, 9,40,14,4, 16,16,0.f));
    assert(calls.size()==20 && calls[3].s>0.3f);
    calls.clear();
    assert(Draw(id, 0,0, 140,72, 27, 9,40,14,4, 2,0,0.f));
    assert(calls.size()==6 && calls[3].s<0.1f);
}
"""
with TemporaryDirectory(prefix="skeeto-shove-hud-") as tmp:
    folder = Path(tmp)
    exe = folder / "shove.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
