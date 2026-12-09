#pragma once
#include "hud/satellite/skeeto_instrument_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"

namespace instrument {
struct Plate { const char* material; int textureHeight, usedHeight; };
inline constexpr Plate Speed{"skeeto/instruments/speed", 128, 82};
inline constexpr Plate Timer{"skeeto/instruments/round_timer", 128, 123};
inline constexpr Plate Clock{"skeeto/instruments/world_clock", 256, 182};

inline bool DrawPlate(Plate plate, bool* abs, int* ox, int* oy, int anchor,
    int sw, int sh, Size size, int* x, int* y) {
    if (size.w > sw || size.h > sh) return false;
    const int id = SurfHudMat(plate.material);
    int w = 0, h = 0;
    if (!SurfHudMatSize(id, &w, &h) || w != 512 || h != plate.textureHeight) return false;
    HudFinalizePos(abs, ox, oy, anchor, sw, sh, size.w, size.h, x, y);
    SurfColor(255, 255, 255, 255);
    return SurfDrawTexturedUv(*x, *y, *x + size.w, *y + size.h,
        id, 0.f, 0.f, 1.f, float(plate.usedHeight) / plate.textureHeight);
}

inline void DrawCenter(int x, int y, Size size, Area a, unsigned long font,
    int w, int h, COLORREF color, const wchar_t* text) {
    SurfTextAt(font, CenterX(x, size, a, w), CenterY(y, size, a, h), color, text);
}
}
