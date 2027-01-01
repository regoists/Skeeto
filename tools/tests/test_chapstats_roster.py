'''Exercise roster refresh and shared TAB checkpoint sampling with synthetic players.'''
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import block
from test_support.harness import compile_run
from skeeto_core_paths import locate


SOURCE = r'''
#include "bus/skeeto_host.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "chapstats/skeeto_chapstats_roster.h"
#include "settings/skeeto_chapstats_settings.h"
#include "platform/skeeto_player_resource.h"

#include <cassert>
#include <cstring>
#include <cwchar>

struct Slot {
    int team;
    PlayerInfo info;
    int kills[kCkptZkN];
    bool readable;
};
static Slot slots[5]{};
static int botOwner;
static int unownedBotSamples;
static bool idleResourceAvailable=true,ownerConnected=true;
static int g_tbOffHumanSpecUid=4;
static int optionalReads, tabSamples, ownerCommon, ownerSpecial, proxyUid, proxyCommon, proxySpecial;
static DWORD tick = 1000;

void* g_engine = slots;
void* g_entlist = slots;
std::atomic_bool g_run{true};
int g_offTeam = 0;
int g_offSurvivorCharacter = -1;
ChapStatsSettings g_chapStatsSettings{true};

static DWORD TestTick() { return tick; }
bool SkeetoFeaturesOn() { return true; }
bool EngInGame() { return true; }
bool TabBoardEnabled() { return true; }
bool CkptZombieKillsReady() { return true; }
void* EntGet(int ent) { return ent > 0 && ent < 5 ? &slots[ent] : nullptr; }
bool EntReadable(void* entity) { return entity && static_cast<Slot*>(entity)->readable; }
bool PtrCommitted(const void* p) { return p != nullptr; }
bool EngPlayerInfo(int ent, PlayerInfo* out) {
    auto* slot = static_cast<Slot*>(EntGet(ent));
    if (!slot || !slot->readable) return false;
    *out = slot->info;
    return true;
}
int EngPlayerForUserID(int uid) {
    for (int ent = 1; ent < 5; ++ent)
        if (slots[ent].readable && slots[ent].info.userid == uid) return ent;
    return 0;
}
int HudReadEntityIntOr(void* entity, int offset, int fallback) {
    return offset == g_offTeam ? static_cast<Slot*>(entity)->team : fallback;
}
int TeamHudResolveAvatarProp(void*, int, const PlayerInfo* player) {
    return player->userid == 13 ? 3 : 2;
}
static bool useAlias = true;
bool BotNameCopyForRole(int role, const PlayerInfo& pi, wchar_t* out, int cap) {
    if (!useAlias || !pi.pad1[72] || role != 3) return false;
    wcscpy_s(out, cap, L"Duplicate");
    return true;
}
bool CkptReadZombieKills(void* entity, int* out) {
    if (!EntReadable(entity)) return false;
    memcpy(out, static_cast<Slot*>(entity)->kills, sizeof(slots[0].kills));
    return true;
}
const char* EntNetClassName(int ent) { return ent==3 ? "SurvivorBot" : "CTerrorPlayer"; }
void* TabPrFindResource() { return idleResourceAvailable ? slots : nullptr; }
void* TabPrEntity(bool allowScan) { assert(!allowScan);return idleResourceAvailable ? slots : nullptr; }
bool TabPrRead(void* resource,TabPrField field,int ent,int* out) {
    if (!resource || ent<=0 || ent>=5) return false;
    *out=field==TabPrField::Team ? slots[ent].team : (slots[ent].readable && (ent!=4 || ownerConnected));
    return true;
}
bool EntRead(const void* entity,int offset,int* out) {
    if (entity!=&slots[3] || offset<0) return false;
    *out=botOwner; return true;
}
/* SHARED_IDLE_OWNER */
void TabBoardSampleCheckpointKills(int uid, int common, int special, int bot, int botCi, int botSi) {
    ++tabSamples;
    if (uid==13) ++unownedBotSamples;
    if (uid == botOwner) {
        ownerCommon = common;
        ownerSpecial = special;
        proxyUid = bot;
        proxyCommon = botCi;
        proxySpecial = botSi;
    }
}
void ChapStatsApplyCheckpointFields(ChapStatsRec&, void*) { ++optionalReads; }

#include "chapstats/skeeto_chapstats_model.cpp"
#define GetTickCount TestTick
#include "chapstats/skeeto_chapstats_roster.cpp"
#undef GetTickCount

static void PutPlayer(int slot, int uid, int team, uint32_t account, bool bot, const char* name) {
    auto& player = slots[slot];
    player = {};
    player.team = team;
    player.readable = true;
    player.info.userid = uid;
    strcpy_s(player.info.name, name);
    memcpy(player.info.pad1 + 36, &account, sizeof(account));
    player.info.pad1[72] = bot;
}

int main() {
    PutPlayer(1, 11, 2, 101, false, "Duplicate");
    PutPlayer(2, 12, 2, 102, false, "Duplicate");
    PutPlayer(3, 13, 2, 999, true, "Bot");
    PutPlayer(4, 14, 1, 104, false, "Idle");
    botOwner = 14;
    ChapStatsRefreshPlayers();
    assert(ChapStatsLiveRecords().n == 3);
    auto* first = ChapStatsFindLiveRecord(11);
    auto* second = ChapStatsFindLiveRecord(12);
    auto* bot = ChapStatsFindLiveRecord(13);
    assert(first && second && bot);
    assert(first->acct == 101 && second->acct == 102 && bot->bot && bot->acct == 0 && bot->ch == 3);
    assert(!wcscmp(first->display, L"Duplicate") && !wcscmp(second->display, L"Duplicate (1)"));
    assert(ChapStatsUidIsSurvivor(11) && !ChapStatsUidIsSurvivor(14));
    assert(ChapStatsRecFor(999) == nullptr);

    assert(!wcscmp(bot->display, L"Duplicate (2)"));
    useAlias = false;
    ChapStatsRefreshPlayers();
    assert(!wcscmp(bot->display, L"Bot"));
    slots[3].kills[0] = 9;
    slots[3].kills[8] = 2;
    slots[4].kills[0] = 4;
    slots[4].kills[1] = 1;
    ChapStatsCkptPaintPump();
    assert(bot->st[kCsCi] == 9 && bot->st[kCsTank] == 2);
    assert(optionalReads == 3 && tabSamples == 3);
    assert(ownerCommon == 4 && ownerSpecial == 1);
    assert(proxyUid == 13 && proxyCommon == 9 && proxySpecial == 2);

    slots[4].kills[0] = slots[4].kills[1] = 0;
    tick += 499;
    ChapStatsCkptPaintPump();
    assert(tabSamples == 3 && ownerCommon == 4);
    ++tick;
    ChapStatsCkptPaintPump();
    assert(tabSamples == 6 && ownerCommon == 0 && ownerSpecial == 0);
    assert(proxyUid == 13 && proxyCommon == 9 && proxySpecial == 2);

    first->st[kCsCi] = 17;
    PutPlayer(1, 11, 2, 201, false, "Replacement");
    slots[2].readable = false;
    ChapStatsRefreshPlayers();
    assert(first->acct == 201 && first->st[kCsCi] == 0 && first->present);
    assert(!second->present && second->acct == 102);

    g_chapStatsSettings.enabled = false;
    tick += 500;
    ChapStatsCkptPaintPump();
    assert(tabSamples == 8 && optionalReads == 6);

    const auto sampleOwner = [&](bool confirmed) {
        const int before=unownedBotSamples;
        tick+=500;ChapStatsCkptPaintPump();
        assert(unownedBotSamples==before+(confirmed?0:1));
    };
    sampleOwner(true);
    botOwner=0;sampleOwner(false); // Cleared association, human remains online.
    slots[4].team=2;sampleOwner(false); // Return to play.
    slots[4].team=1;botOwner=14;sampleOwner(true); // Idle again.
    slots[4].team=3;sampleOwner(false); // Ordinary switch with old positive bot field.
    slots[4].team=1;ownerConnected=false;sampleOwner(false); // Stale PlayerInfo after disconnect.
    ownerConnected=true;sampleOwner(true);
    idleResourceAvailable=false;sampleOwner(false);
    idleResourceAvailable=true;sampleOwner(true);
}
'''


if __name__ == "__main__":
    # P3e moved ChapStatsApplyCheckpointFields into roster.cpp. The fixture keeps
    # its counting stub (to assert one optional-field read per live record), so
    # inline the real source minus that one definition to avoid C2084.
    roster = locate("skeeto_chapstats_roster.cpp").read_text(encoding="utf-8-sig")
    real_apply = block(roster, r"^void ChapStatsApplyCheckpointFields\(")
    roster = roster.replace(real_apply, "", 1)
    resource=locate("skeeto_player_resource.cpp").read_text(encoding="utf-8-sig")
    shared_owner=block(resource,r"^int TabPrIdleOwner\(")
    fixture = SOURCE.replace('/* SHARED_IDLE_OWNER */',shared_owner)
    fixture = fixture.replace('#include "chapstats/skeeto_chapstats_roster.cpp"', roster)
    with tempfile.TemporaryDirectory(prefix="skeeto-chapter-roster-") as temp:
        compile_run(fixture, Path(temp))
    print("PASS chapter identity, idle checkpoint credit, sampling interval and TAB-only path")
