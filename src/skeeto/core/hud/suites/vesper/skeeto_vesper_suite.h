#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite {
struct Suite;
namespace vesper_suite {
enum { Luna = kCommonMarkCount, Feather, Plume, Nova, Niche, Prism, Facet, Diadem, Pennant, Panel, End };
const SuiteArt& Art();
const Suite& Definition();
}
}
