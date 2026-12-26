#include "hud/suites/common/skeeto_suite_def.h"
#include "hud/suites/signal/skeeto_signal_suite.h"
#include "hud/suites/dead_print/skeeto_dead_print_suite.h"
#include "hud/suites/orbit/skeeto_orbit_suite.h"
#include "hud/suites/koi/skeeto_koi_suite.h"
#include "hud/suites/vesper/skeeto_vesper_suite.h"
#include "hud/suites/soda/skeeto_soda_suite.h"
#include "hud/suites/relay/skeeto_relay_suite.h"

namespace hud_suite {
const Suite* FindSuite(HudSuite id) {
	switch (id) {
	case HudSuite::Signal: return &signal_suite::Definition();
	case HudSuite::DeadPrint: return &dead_print_suite::Definition();
	case HudSuite::Orbit: return &orbit_suite::Definition();
	case HudSuite::Koi: return &koi_suite::Definition();
	case HudSuite::Vesper: return &vesper_suite::Definition();
	case HudSuite::Soda: return &soda_suite::Definition();
	case HudSuite::Relay: return &relay_suite::Definition();
	default: return nullptr;
	}
}
}
