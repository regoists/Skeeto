#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite {
struct Suite;
namespace signal_suite {
// Suite-private atlas ids, after the shared ones.
enum { Plate = kCommonMarkCount, Edge, Secondary, SecondaryEdge, Item, ItemEdge };
const SuiteArt& Art();
const Suite& Definition();
}
}
