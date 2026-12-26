#pragma once
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/suites/skeeto_hud_suite_ids.h"

extern int g_worldInteractionStyle;
extern int g_selfInteractionStyle;

namespace interaction_hud {
inline constexpr int kDefaultStyle = 2;
inline constexpr int kPrintStyle = 3;
// 0..3 are the original styles. The remaining IDs follow the append-only suite list.
inline constexpr int kStyleCount = kPrintStyle + int(HudSuite::Count);
constexpr int NormalizeStyle(int style) { return style >= 0 && style < kStyleCount ? style : kDefaultStyle; }
constexpr int NextStyle(int style, int dir = 1) { return (NormalizeStyle(style) + dir + kStyleCount) % kStyleCount; }
constexpr HudSuite StyleSuite(int style) {
    return style > kPrintStyle && style < kStyleCount ? HudSuite(style - kPrintStyle) : HudSuite::Off;
}

inline void DrawPrint(int x, int y, int w, int h, float frac) {
    const int fill = int(frac * w + .5f);
    const int edge = h >= 8 ? 2 : 1;
    SurfColor(16, 15, 12, 108);
    SurfFill(x - edge, y - edge, x + w + edge, y + h + edge);
    SurfColor(255, 239, 208, 62);
    SurfFill(x, y, x + w, y + h);
    if (fill > 0) {
        SurfColor(255, 239, 208, 255);
        SurfFill(x, y, x + fill, y + h);
    }
    SurfColor(16, 15, 12, 148);
    for (int i = 1; i < 8; ++i) {
        const int mark = x + w * i / 8;
        SurfFill(mark, y + (i % 2 ? h * 2 / 3 : 0), mark + 1, y + h);
    }
    if (fill > 0) {
        SurfColor(255, 80, 57, 255);
        SurfFill(x + fill - edge, y - edge, x + fill + edge, y + h + edge);
    }
}

struct Plate {
    const char* material;
    int baseRows;
    int left, right, top, bottom; // Fill slot in hundredths of the visible base.
};
inline constexpr Plate kPlates[] = {
    {"skeeto/interaction/style_1", 131, 15, 91, 34, 69},
    {"skeeto/interaction/style_2", 178, 11, 88, 66, 88},
};
struct Skin {
    const Plate* plate = nullptr;
    int id = -1;
    explicit operator bool() const { return plate != nullptr; }
};

inline Skin Resolve(int style) {
    if (style < 1 || style > int(_countof(kPlates))) return {};
    const auto& plate = kPlates[style - 1];
    const int id = SurfHudMat(plate.material);
    int w = 0, h = 0;
    if (!SurfHudMatSize(id, &w, &h) || w != 1024 || h != 256) return {};
    return {&plate, id};
}

inline int Height(Skin skin, int width) {
    return (width * skin.plate->baseRows + 512) / 1024;
}

// One atlas: the trimmed base at the top and a full-width fill in rows 224–247.
inline bool Draw(Skin skin, int x, int y, int w, int h, float frac) {
    const auto& p = *skin.plate;
    SurfColor(255, 255, 255, 255);
    if (!SurfDrawTexturedUv(x, y, x + w, y + h, skin.id,
        0.f, 0.f, 1.f, p.baseRows / 256.f)) return false;
    const int left = w * p.left / 100;
    const int track = w * p.right / 100 - left;
    const int filled = static_cast<int>(track * frac + 0.5f);
    if (filled > 0)
        SurfDrawTexturedUv(x + left, y + h * p.top / 100, x + left + filled,
            y + h * p.bottom / 100, skin.id, 0.f, 224.f / 256, frac, 248.f / 256);
    return true;
}
}
