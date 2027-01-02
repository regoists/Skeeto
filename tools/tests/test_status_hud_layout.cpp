#include "hud/satellite/skeeto_instrument_layout.h"
#include "hud/shared/skeeto_director_bounds.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_settings_save_schedule.h"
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
static ElimHudSettings elimHud{};
static bool editing;
static int saves;
static int mapX, mapY, mapSize;
constexpr int kMenuPageElimHud = 5;
bool HudMenuPage(int) { return editing; }
bool MenuPositionEditing() { return editing; }

static DWORD tick;
static std::uint32_t deadline;
DWORD TestTick() { return tick; }
void RequestDeferredSettingsSave(std::uint32_t when) {
    ++saves;
    deadline = when;
}

bool g_optHudResolutionScale;
static int screenH, queries;
bool SurfGetScreenSize(int* w, int* h) {
    ++queries;
    if (!screenH) return false;
    *w = 1280;
    *h = screenH;
    return true;
}

namespace skeeto_nav {
bool MinimapBounds(int& x, int& y, int& size) {
    x = mapX; y = mapY; size = mapSize;
    return size > 0;
}
}
#include "elim_position.inc"
static void CheckElimPosition() {
    elimHud.absolute = true;
    int x, y;
    DirectorHudBounds bounds;
    elimHud.x = elimHud.y = mapX = mapY = 16;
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
        assert(elimHud.x == 16 && elimHud.y == 16 && !saves);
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
            elimHud.x = ox; elimHud.y = oy;
            const auto clear = [&](int a, int b) {
                return a+p.w <= mapX || a >= mapX+size || b+p.h <= mapY || b >= mapY+size;
            };
            ElimPosition(screen.w, screen.h, p, x, y, bounds);
            assert(elimHud.x == ox && elimHud.y == oy && saves == 0);
            assert(x >= 0 && y >= 0 && x+p.w <= screen.w && y+p.h <= screen.h);
            if (clear(0,0) || clear(screen.w-p.w,screen.h-p.h)) assert(clear(x,y));
            if (ox+p.w <= screen.w && oy+p.h <= screen.h && clear(ox,oy))
                assert(x == ox && y == oy);
        }
    }
    // The existing one-time anchor conversion must keep the *unshifted* origin.
    elimHud.absolute = false; elimHud.align = 1;
    elimHud.x = elimHud.y = mapY = 16;
    mapSize = 258; mapX = 1600-16-mapSize;
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x+panel.w <= mapX && y == 16 && saves == 1);
    mapSize = 0;
    ElimPosition(1600, 900, panel, x, y, bounds);
    assert(x == 1600-16-panel.w && y == 16 && saves == 1);
}

static void CheckScaling() {
    assert(g_hudResolutionScaleRawPct == 100 && g_hudResolutionScalePct == 100);
    assert(HudClampScale(-1) == 50 && HudClampScale(214) == 200);
    assert(HudClampScale(102) == 100 && HudClampScale(103) == 105);
    assert(HudSmLayoutBase(19) == 16 && HudSmLayoutBase(40) == 30);
    screenH = 1440;
    HudRefreshResolutionScale();
    assert(queries == 1 && g_hudResolutionScaleRawPct == 135 && g_hudResolutionScalePct == 100);
    assert(HudScalePx(100, 100) == 100 && HudScalePxPanel(100, 100, true) == 135);
    g_optHudResolutionScale = true;
    HudRefreshResolutionScale();
    assert(queries == 2 && g_hudResolutionScalePct == 135);
    assert(HudScalePx(13, 153) == 27 && HudScalePxPanel(100, 100, false) == 100);
    assert(HudScalePx(0, 0) == 1 && HudFontPx(19) == 26);
    screenH = 720;
    HudRefreshResolutionScale();
    assert(g_hudResolutionScalePct == 65 && HudFontPx(17) == 12);
    screenH = 4320;
    HudRefreshResolutionScale();
    assert(g_hudResolutionScalePct == 200 && HudFontPx(120) == 192);
    screenH = 0;
    HudRefreshResolutionScale();
    assert(queries == 5 && g_hudResolutionScaleRawPct == 100 && g_hudResolutionScalePct == 100);
}

static void CheckPlacement() {
    const int xs[] = {31, 769, 31, 769, 431, 431};
    const int ys[] = {17, 17, 483, 483, 17, 483};
    int x, y;
    for (int align = 0; align < 6; ++align) {
        HudPlacePanel(1001, 601, 201, 101, align, 31, 17, &x, &y);
        assert(x == xs[align] && y == ys[align]);
    }
    HudPlacePanel(160, 80, 201, 101, 0, 31, 17, &x, &y);
    assert(x == -41 && y == -21);
    HudPlaceAbs(160, 80, 201, 101, 31, 17, &x, &y);
    assert(x == 0 && y == 0);

    int align = -1, ox = -3, oy = 901, font = 3;
    ClampHud6(&align, &ox, &oy, &font, false);
    assert(align == 0 && ox == 0 && oy == 600 && font == 10);
    align = 8; ox = -420; oy = -30; font = 90;
    ClampHud6(&align, &ox, &oy, &font, false);
    assert(align == 5 && ox == -400 && oy == 0 && font == 72);
    ox = 8000; oy = 4450;
    ClampHud6(&align, &ox, &oy, &font, true);
    assert(ox == 7680 && oy == 4320);

    bool absolute = false;
    ox = 31; oy = 17;
    tick = 0xffffff00u;
    saves = 0;
    HudFinalizePos(&absolute, &ox, &oy, 3, 1001, 601, 201, 101, &x, &y);
    assert(absolute && x == 769 && y == 483 && ox == x && oy == y);
    assert(saves == 1 && deadline == tick + 800u);
    HudFinalizePos(&absolute, &ox, &oy, 3, 600, 400, 201, 101, &x, &y);
    assert(x == 399 && y == 299 && ox == 769 && oy == 483 && saves == 1);
}

static void CheckNudging() {
    bool absolute = false;
    int ox = 11, oy = 20;
    tick = 0xffffff00u;
    queries = saves = 0;
    screenH = 720;
    HudNudgeAbs(&absolute, &ox, &oy, 5, 0, 0);
    assert(!absolute && ox == 11 && oy == 20 && !queries && !saves);
    HudNudgeAbs(&absolute, &ox, &oy, 5, -2, 4);
    assert(absolute && ox == 529 && oy == 632);
    assert(queries == 1 && saves == 1 && deadline == tick + 400u);
    tick += 10u;
    HudNudgeAbs(&absolute, &ox, &oy, 5, 3, -4);
    assert(ox == 532 && oy == 628 && queries == 1 && saves == 2 && deadline == tick + 400u);

    absolute = false;
    screenH = 0;
    ox = -30; oy = 4295;
    HudNudgeAbs(&absolute, &ox, &oy, 3, 5, 100);
    assert(!absolute && ox == 0 && oy == 4320 && queries == 2 && saves == 3);
    HudNudgeAbs(nullptr, &ox, nullptr, 0, 8000, -4);
    assert(ox == 7680 && queries == 2 && saves == 4);
}

int main() {
    CheckElimPosition();
    CheckScaling();
    CheckPlacement();
    CheckNudging();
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
