#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite::regalia_suite {
enum { Fan = kCommonMarkCount, Keystone, Wing, Socket, Selected, Cartouche, Spark, Jewel, Panel, End };
const SuiteArt& Art();
}
