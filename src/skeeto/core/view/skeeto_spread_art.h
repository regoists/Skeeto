#pragma once
#include <cstdint>

namespace spread_art {
constexpr int Tile = 64, Side = 512;
struct Stamp {
    int tile;
    float dx, dy;
    bool mirror, flip;
};
struct Layout {
    Stamp pieces[13];
    int count, half;
};

// Native RGBA tiles at 2x. Positions are in screen pixels relative to the sight.
bool Bake(unsigned char* rgba, unsigned rgb, int style);
// One unit of turn is a quarter revolution. Only ornament motion has inertia.
struct Motion {
    int style = 0, mode = 0;
    std::uint32_t last = 0;
    float turn = 0;
    float resting = 0;
    float update(int design, int motion, int radius, int height, std::uint32_t now);
};
Layout Arrange(int style, int radius, int height, int scale, bool center, float turn);
}
