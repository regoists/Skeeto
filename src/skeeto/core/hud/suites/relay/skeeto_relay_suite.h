#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite::relay_suite {
enum { Scope = kCommonMarkCount, ECG, Strip, Plug, Grid, Bolt, Target, Panel, End };
const SuiteArt& Art();
}
