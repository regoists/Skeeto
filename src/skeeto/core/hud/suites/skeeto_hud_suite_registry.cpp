#include "hud/suites/common/skeeto_suite_def.h"

namespace hud_suite {
const Suite* FindSuite(HudSuite id) {
	switch (id) {
#define SKEETO_HUD_SUITE(name, stem) case HudSuite::name: return &stem##_suite::Definition();
#include "hud/suites/skeeto_hud_suite_list.inl"
#undef SKEETO_HUD_SUITE
	default: return nullptr;
	}
}
}
