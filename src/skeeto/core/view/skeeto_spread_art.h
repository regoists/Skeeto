#pragma once
#include <cstdint>

namespace spread_art {
constexpr int Tile = 64, Side = 512;
struct Stamp {
    int tile;
    float dx, dy;
    bool mirror, flip;
    int alpha = 255;
};
struct Layout {
    // Up to three original quartets, two mirrored winglets per arm and the dot.
    Stamp pieces[21];
    int count, half;
};

// Native RGBA tiles at 2x. Positions are in screen pixels relative to the sight.
constexpr bool UsesAccents(int mode) { return mode >= 4; }
bool Bake(unsigned char* rgba, unsigned rgb, int style, bool accents);
// Rotation uses quarter turns. A non-rotating accent plays one normalized
// cycle on a widening edge. Neither changes the sampled radius.
struct Motion {
    int style = 0, mode = 0;
    std::uint32_t last = 0;
    float turn = 0;
    float resting = 0;
    int previousRadius = 0;
    std::uint32_t elapsed = 0;
    float update(int design, int motion, int radius, int height, std::uint32_t now);
};
Layout Arrange(int style, int radius, int height, int scale, bool center, int mode, float phase);
}
