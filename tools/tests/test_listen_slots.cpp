#include "clientux/listen/skeeto_listen_slots_policy.h"
#include <cassert>

int main() {
    using namespace listen_slots;
    // The invalid GameUI warning rejoins the same native cleanup as the live-player branch.
    static_assert(kGameUiWarningSkip[0] == 0xEB);
    static_assert(kGameUiWarningStart + 2 + kGameUiWarningSkip[1] == 0xEBC09);
    assert(PlanCapacity(false, false, 18, false) == 18);
    // The engine allocation is independent of whether the host has reserved human slots.
    assert(PlanCapacity(true, false, 18, false) == 31);
    assert(PlanCapacity(true, true, 18, false) == 18);
    assert(PlanCapacity(true, false, 1, false) == 1);
    assert(PlanCapacity(false, false, 31, true) == 18);
    assert(PlanCapacity(false, false, 31, false) == 31);
    assert(PlanCapacity(true, false, 31, true) == 31);
    assert(PlanCapacity(true, true, 31, true) == 18);
    assert(PlanCapacity(true, false, 24, false) == 24);
    assert(PlanCapacity(true, false, 20, true) == 20);
    assert(DirectSession(0, 0, 0));
    assert(!DirectSession(0, 1, 0));
    assert(!DirectSession(0, 0, 1));
    assert(!DirectSession(4, 0, 0));
    assert(ExpandHumanLimit(true, true, 31));
    assert(!ExpandHumanLimit(true, false, 31));
    assert(!ExpandHumanLimit(true, true, 18));
    assert(!ExpandHumanLimit(false, true, 31));
}
