#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite::rush_suite {
enum { Dial = kCommonMarkCount, Tach, Checkers, Helmet, TrackKey, PitKey, ChevronPair, RaceNo, Panel, End };
const SuiteArt& Art();
}
