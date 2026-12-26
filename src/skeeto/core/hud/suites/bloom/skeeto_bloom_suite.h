#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_art { struct Ink; }
namespace hud_suite::plates { using hud_art::Ink; }
namespace hud_suite::bloom_suite {
void flower(plates::Ink& p,int x,int y,int radius,float turn,bool light);
void leaf(plates::Ink& p,int x,int y,float turn,int size);
enum { Bough = kCommonMarkCount, Blossom, Petal, Cloud, Lantern, Wreath, Spray, Bud, Pip, Moonrise, Silk, Panel, End };
inline constexpr int gaugeOffset=50;
inline constexpr Size gaugeSize{30,96};
const SuiteArt& Art();
}
