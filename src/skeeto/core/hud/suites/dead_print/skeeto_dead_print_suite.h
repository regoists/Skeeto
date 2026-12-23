#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite {
struct Suite;
namespace dead_print_suite {
// Suite-private atlas ids, after the shared ones.
enum { Moth = kCommonMarkCount, Sun, Rays, Card, CardEdge, CardTilt, CardTiltEdge, CardFan, CardFanEdge };
const SuiteArt& Art();
const Suite& Definition();
}
}
