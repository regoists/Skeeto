#pragma once

namespace signal_art {
constexpr int Width = 1024, Height = 512;
struct Region { int x, y, w, h; };
constexpr Region Digit(int i) { return {4 + 80 * i, 4, 72, 96}; }
constexpr Region Slash{806,4,42,96}, Colon{858,4,34,96}, Dash{904,4,58,96};
constexpr Region Pulse{4,112,148,96}, Clock{160,112,96,96}, Cross{264,112,96,96};
constexpr Region Skull{368,112,104,96}, Tank{480,112,124,96}, Witch{612,112,96,96};
constexpr Region Diamond{720,112,96,96}, Chevron{824,112,96,96}, Pill{928,112,88,96};
constexpr Region Tile{4,220,156,96}, Rim{168,220,156,96}, Badge{332,220,124,96};
constexpr Region Bar{468,220,544,26}, Stripes{468,254,544,26}, Rail{468,288,544,26};
constexpr Region Shade{4,328,560,180}, Dots{574,328,216,180}, Glow{800,328,220,180};

// One reusable, engine-owned procedural texture. Re-upload on UI reload.
int Acquire();
}
