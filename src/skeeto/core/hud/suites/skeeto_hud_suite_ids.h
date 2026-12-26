#pragma once

enum class HudSuite {
	Off,
#define SKEETO_HUD_SUITE(id, stem) id,
#include "hud/suites/skeeto_hud_suite_list.inl"
#undef SKEETO_HUD_SUITE
	Count
};
