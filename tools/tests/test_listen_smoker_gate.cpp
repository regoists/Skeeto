#include "clientux/listen/skeeto_listen_smoker_gate.h"
#include <cassert>

int main() {
    using namespace listen_smoker;
    assert(WantsMap(true, true, false, "coop"));
    assert(WantsMap(true, true, false, "realism"));
    assert(WantsMap(true, true, false, "survival"));
    assert(!WantsMap(false, true, false, "coop"));
    assert(!WantsMap(true, false, false, "coop"));
    assert(!WantsMap(true, true, true, "coop"));
    assert(!WantsMap(true, true, false, "versus"));
    assert(!WantsMap(true, true, false, "scavenge"));
    assert(!WantsMap(true, true, false, "mutation12"));
    assert(!WantsMap(true, true, false, ""));
    assert(kStockEntry == 0x83EC8B55u);
    assert(kBlockedEntry == 0x83C3C033u);
}
