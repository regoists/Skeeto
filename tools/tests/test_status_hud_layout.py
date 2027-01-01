import _fixture_paths
from tempfile import TemporaryDirectory
from pathlib import Path
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

PROGRAM = r'''
#include "hud/satellite/skeeto_instrument_layout.h"
#include "hud/shared/skeeto_director_bounds.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <initializer_list>
using namespace instrument;
static void Check(Area a, int textW, int textH) {
    const Size s = Fit({100, 50}, a, textW, textH);
    assert(Px(s.w, a.right) - Px(s.w, a.left) >= textW);
    assert(Px(s.h, a.bottom) - Px(s.h, a.top) >= textH);
}
static bool g_elimAbs = true, editing;
static int g_elimOffX, g_elimOffY, g_elimAlign, saves;
static int mapX, mapY, mapSize;
constexpr int kMenuPageElimHud = 5;
bool HudMenuPage(int) { return editing; }
bool MenuPositionEditing() { return editing; }
int HudScalePx(int value, int) { return value; }
void RequestDeferredSettingsSave(int) { ++saves; }
namespace skeeto_nav {
bool MinimapBounds(int& x, int& y, int& size) {
    x = mapX; y = mapY; size = mapSize;
    return size > 0;
}
}
// PLACEMENT
static void CheckElimPosition() {
    int x, y;
    DirectorHudBounds bounds;
    g_elimOffX = g_elimOffY = mapX = mapY = 16;
    mapSize = 258;
    const Size panel{206, 266};
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x > mapX + mapSize && y == 16);
    editing = true;
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x == 16 && y == 16);
    editing = false;
    mapX = 700;
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x == 16 && y == 16);
    mapSize = 0;
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x == 16 && y == 16);

    // Repeated map toggles change the suite anchors, never the saved origin.
    mapX = mapY = 16;
    for (int size : {0,258,0,258}) {
        mapSize = size;
        int top = size ? 290 : 22;
        bounds.threats = {24,top,433,top+38};
        bounds.director = {24,top+42,262,top+80};
        ElimPosition(1600, 900, panel, x, y, bounds);
        if (size) assert(x == 286 && y == 16);
        else assert(x == 16 && y == 114);
        assert(g_elimOffX == 16 && g_elimOffY == 16 && !saves);
    }
    mapSize = 0;
    bounds = {};
    for (RECT* row : {&bounds.director,&bounds.threats,&bounds.phase,&bounds.pressure,&bounds.local}) {
        *row = {10,10,310,80};
        ElimPosition(1600, 900, panel, x, y, bounds);
        assert(x == 16 && y == 92);
        editing = true;
        ElimPosition(1600, 900, panel, x, y, bounds);
        assert(x == 16 && y == 16);
        editing = false;
        *row = {};
    }
    bounds.mission = {0,0,310,62};
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x == 16 && y == 16);
    // Neither a vertical nor a horizontal shift alone can clear this corner.
    bounds.pressure = {0,0,220,650};
    bounds.director = {0,0,900,100};
    bounds.kills = {230,0,500,143};
    ElimPosition(900, 650, panel, x, y, bounds);
    assert(x == 232 && y == 155);
    // The only available opening is exactly one panel wide.
    bounds = {};
    bounds.local = {0,0,180,650};
    bounds.phase = {386,0,900,650};
    ElimPosition(900, 650, panel, x, y, bounds);
    assert(x == 180 && y == 16);
    bounds = {};

    // Edge, centre and corner placements, including a tight fit without a full gap.
    for (Size screen : {Size{640,400}, Size{1600,900}, Size{3840,2160}})
    for (Size p : {Size{95,62}, panel, Size{343,319}, Size{475,368}})
    for (int size : {160, screen.h * 4 / 9}) {
        mapSize = size;
        for (mapX = 0; mapX <= screen.w - size; mapX += (screen.w-size)/4)
        for (mapY = 0; mapY <= screen.h - size; mapY += (screen.h-size)/4)
        for (int ox : {0, mapX, screen.w-p.w})
        for (int oy : {0, mapY, screen.h-p.h}) {
            g_elimOffX = ox; g_elimOffY = oy;
            const auto clear = [&](int a, int b) {
                return a+p.w <= mapX || a >= mapX+size || b+p.h <= mapY || b >= mapY+size;
            };
            ElimPosition(screen.w, screen.h, p, x, y, bounds);
            assert(g_elimOffX == ox && g_elimOffY == oy && saves == 0);
            assert(x >= 0 && y >= 0 && x+p.w <= screen.w && y+p.h <= screen.h);
            if (clear(0,0) || clear(screen.w-p.w,screen.h-p.h)) assert(clear(x,y));
            if (ox+p.w <= screen.w && oy+p.h <= screen.h && clear(ox,oy))
                assert(x == ox && y == oy);
        }
    }
    // The existing one-time anchor conversion must keep the *unshifted* origin.
    g_elimAbs = false; g_elimAlign = 1;
    g_elimOffX = g_elimOffY = mapY = 16;
    mapSize = 258; mapX = 1600-16-mapSize;
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x+panel.w <= mapX && y == 16 && saves == 1);
    mapSize = 0;
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x == 1600-16-panel.w && y == 16 && saves == 1);
}
int main() {
    CheckElimPosition();
    for (int i=0; i<3; ++i) {
        assert(NetworkHeader[i].top == NetworkHeader[0].top);
        if(i) assert(NetworkHeader[i-1].right < NetworkHeader[i].left);
    }
    for (bool full : {false, true}) {
        for (int i=0; i<(full ? 3 : 2); ++i) {
            const auto left = NetworkLane(false, full, i), right = NetworkLane(true, full, i);
            assert(left.right < right.left && left.top == right.top && left.bottom == right.bottom);
            assert(left.top > NetworkHeader[0].bottom && left.bottom <= 94);
            if (i) assert(NetworkLane(true, full, i-1).bottom < right.top);
            Check(left, 145, full && !i ? 40 : 21);
        }
        const Area primary = MemoryMetric(full, 0);
        const Area dc = MemoryMetric(full, 1, 1);
        const Area ents = MemoryMetric(full, 1, 2);
        assert(primary.top < dc.top && primary.bottom <= dc.top);
        assert(dc.right < ents.left && primary.right == ents.right);
        for (int i=0; i<(full ? 6 : 2); ++i) {
            const auto area = MemoryMetric(full, i);
            assert(area.left >= 21 && area.right <= 97 && area.bottom <= 96);
            if (i) assert(MemoryMetric(full, i-1).bottom <= area.top);
            Check(area, 160, 20);
        }
    }
    assert(ElimTitle.bottom < ElimLabels.top && ElimLabels.right < ElimValues.left);
    Check(ElimLabels, 135, 8*20);
    Check(ElimValues, 95, 8*20);
}
'''
surf = (CORE / "bus/helpers/skeeto_surf_helpers.cpp").read_text(encoding="utf-8-sig")
elim = (CORE / "hud/satellite/skeeto_elim_hud.cpp").read_text(encoding="utf-8-sig")
placement = [block(surf, rf"^void {name}\(") for name in ("HudPlacePanel", "HudPlaceAbs", "HudFinalizePos")]
placement.append(block(elim, r"^static void ElimPosition\("))
PROGRAM = PROGRAM.replace("// PLACEMENT", "\n".join(placement))
with TemporaryDirectory(prefix="skeeto-status-hud-") as tmp:
    folder = Path(tmp)
    exe = folder / "status_hud.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
