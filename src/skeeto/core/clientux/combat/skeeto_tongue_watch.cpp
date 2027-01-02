#include "clientux/combat/skeeto_tongue_watch.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/engine/skeeto_netvars.h"

namespace tongue_watch {
namespace {
Roster roster{};
unsigned lastScan;
bool scanned;
}

bool Live(void* player) {
    int team, zombie;
    unsigned char life, ghost;
    return EntRead(player, g_offTeam, &team) && team == 3
        && EntRead(player, g_offLifeState, &life) && life == 0
        && EntRead(player, g_offZombieClass, &zombie) && zombie == 1
        && EntRead(player, g_offIsGhost, &ghost) && !ghost;
}

const Roster& Candidates(unsigned now) {
    if (scanned && now - lastScan < 250u) return roster;
    lastScan = now;
    scanned = true;
    ++roster.revision;
    roster.count = 0;
    for (int i = 1; i <= MaxPlayers; ++i) {
        void* player = EntGet(i);
        if (Live(player)) roster.entries[roster.count++] = {i, player};
    }
    return roster;
}

void Reset() {
    scanned = false;
    roster.count = 0;
}

bool Controlled(const void* survivor) {
    unsigned char down;
    if (EntRead(survivor, g_offIsIncapacitated, &down) && down) return true;
    const int attackers[] = {g_offTongueOwner, g_offPounceAttacker, g_offJockeyAttacker,
        g_offCarryAttacker, g_offPummelAttacker};
    for (int offset : attackers) {
        int handle;
        if (EntRead(survivor, offset, &handle) && EntIndexFromHandle(handle) > 0) return true;
    }
    return false;
}
}
