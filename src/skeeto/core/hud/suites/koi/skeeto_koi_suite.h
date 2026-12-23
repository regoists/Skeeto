#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite {
struct Suite;
namespace koi_suite {
// Suite-private atlas ids, after the shared ones.
enum { KoiFish = kCommonMarkCount, KoiSurf, KoiKnot, KoiWake, KoiRail, KoiSeal, KoiWash, KoiPetal, KoiMount, KoiSash, KoiStar };
const SuiteArt& Art();
const Suite& Definition();
}
}
