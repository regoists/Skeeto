#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite::bloom_suite {
enum { Bough = kCommonMarkCount, Blossom, Petal, Cloud, Lantern, Wreath, Spray, Bud, Pip, Moonrise, Silk, Panel, End };
inline constexpr int gaugeOffset=50;
inline constexpr Size gaugeSize{30,96};
const SuiteArt& Art();
}
