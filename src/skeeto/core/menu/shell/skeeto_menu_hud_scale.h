#pragma once

#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_bounded_step.h"

inline void MenuBumpHudScale(int& scale, int delta) {
	scale = HudClampScale(ClampAdd(scale, delta, kHudScaleMin, kHudScaleMax));
	SaveSettings();
}
