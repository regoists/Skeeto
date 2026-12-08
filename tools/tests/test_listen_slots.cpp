#include "clientux/listen/skeeto_listen_slots_policy.h"
#include <cassert>

int main() {
    using namespace listen_slots;
    assert(PlanCapacity(false, false, true, 18, false) == 18);
    assert(PlanCapacity(true, false, true, 18, false) == 31);
    assert(PlanCapacity(true, true, true, 18, false) == 18);
    assert(PlanCapacity(true, false, false, 18, false) == 18);
    assert(PlanCapacity(true, false, true, 1, false) == 1);
    assert(PlanCapacity(false, false, true, 31, true) == 18);
    assert(PlanCapacity(false, false, true, 31, false) == 31);
    assert(PlanCapacity(true, false, true, 31, true) == 31);
    assert(PlanCapacity(true, false, false, 31, true) == 18);
    assert(PlanCapacity(true, false, true, 20, true) == 20);
    assert(DirectSession(0, 0, 0));
    assert(!DirectSession(0, 1, 0));
    assert(!DirectSession(0, 0, 1));
    assert(!DirectSession(4, 0, 0));
    assert(ExpandHumanLimit(true, true, 31));
    assert(!ExpandHumanLimit(true, false, 31));
    assert(!ExpandHumanLimit(true, true, 18));
    assert(!ExpandHumanLimit(false, true, 31));
}
