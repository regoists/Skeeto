#include "clientux/listen/skeeto_listen_slots_policy.h"
#include <cassert>

int main() {
    using namespace listen_slots;
    // The invalid GameUI warning rejoins the same native cleanup as the live-player branch.
    static_assert(kGameUiWarningSkip[0] == 0xEB);
    static_assert(kGameUiWarningStart + 2 + kGameUiWarningSkip[1] == 0xEBC09);
    assert(PlanCapacity(false, false, 18, 0, 31) == 18);
    // The engine allocation is independent of whether the host has reserved human slots.
    assert(PlanCapacity(true, false, 18, 0, 31) == 31);
    assert(PlanCapacity(true, true, 18, 0, 31) == 18);
    assert(PlanCapacity(true, false, 1, 0, 31) == 1);
    assert(PlanCapacity(false, false, 31, 31, 31) == 18);
    assert(PlanCapacity(false, false, 31, 0, 31) == 31);
    assert(PlanCapacity(true, false, 31, 31, 31) == 31);
    assert(PlanCapacity(true, true, 31, 31, 31) == 18);
    assert(PlanCapacity(true, false, 24, 0, 31) == 24);
    assert(PlanCapacity(true, false, 20, 31, 31) == 20);
    assert(DirectSession(0, 0, 0));
    assert(!DirectSession(0, 1, 0));
    assert(!DirectSession(0, 0, 1));
    assert(!DirectSession(4, 0, 0));
    assert(NormalizeExpandedCapacity(30) == 31);
    assert(NormalizeExpandedCapacity(33) == 31);
    assert(PlanCapacity(true, false, 18, 0, 32) == 32);
    assert(PlanCapacity(true, false, 31, 31, 32) == 32);
    assert(PlanCapacity(true, false, 32, 32, 31) == 31);
    assert(PlanCapacity(false, false, 32, 32, 31) == 18);
    assert(PlanCapacity(true, true, 32, 32, 32) == 18);
    assert(PlanCapacity(false, false, 32, 0, 31) == 32);
    assert(PlanCapacity(true, false, 32, 0, 31) == 32);
    assert(ExpandHumanLimit(true, true, 31, 31));
    assert(ExpandHumanLimit(true, true, 32, 32));
    assert(!ExpandHumanLimit(true, true, 32, 31));
    assert(!ExpandHumanLimit(true, false, 32, 32));
    assert(!ExpandHumanLimit(true, true, 18, 0));
    assert(!ExpandHumanLimit(false, true, 31, 31));
}
