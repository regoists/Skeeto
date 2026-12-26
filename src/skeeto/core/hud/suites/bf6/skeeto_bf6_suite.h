#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite::bf6_suite {
enum { Objective = kCommonMarkCount, HealthCross };
inline constexpr float selfTop=453.f;
void healthCross(DWORD color);
struct SlotBounds { float left, top, width, height; };
SlotBounds equipmentPanel(int slot, bool occupied);
const SuiteArt& Art();
}
