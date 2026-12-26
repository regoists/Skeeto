#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite::signal_suite {
// Suite-private atlas ids, after the shared ones.
enum { Plate = kCommonMarkCount, Edge, Secondary, SecondaryEdge, Item, ItemEdge };
const SuiteArt& Art();
}
