#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite {
struct Suite;
namespace orbit_suite {
// Suite-private atlas ids, after the shared ones.
enum { OrbitDial = kCommonMarkCount, OrbitCharge, OrbitWing, OrbitScale, OrbitSocket, OrbitLogo, OrbitRail, OrbitFrame, OrbitHeart, OrbitMeter, FeedNode };
const SuiteArt& Art();
const Suite& Definition();
}
}
