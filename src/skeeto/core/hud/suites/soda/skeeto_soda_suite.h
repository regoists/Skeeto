#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite {
struct Suite;
namespace soda_suite {
enum { Kitten = kCommonMarkCount, Blink, HeartRow, Bubble, Keycap, Burst, Spark, Gum, Ribbon, Lozenge, Panel, End };
const SuiteArt& Art();
const Suite& Definition();
}
}
