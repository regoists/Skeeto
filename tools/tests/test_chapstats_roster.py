'''Exercise roster refresh and shared TAB checkpoint sampling with synthetic players.'''
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import block
from test_support.harness import compile_run
from skeeto_core_paths import locate


SOURCE = r'''
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "shared/skeeto_runtime.h"
#include "bus/skeeto_feature_gate.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "chapstats/skeeto_chapstats_roster.h"
#include "settings/skeeto_chapstats_settings.h"
#include "platform/skeeto_player_resource.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "settings/skeeto_hud_gate_settings.h"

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
std::atomic_int g_dbgLocalTeam{1}, g_dbgLocalEnt{4};
bool g_optElim = true;
HudSuite g_hudSuite = HudSuite::Off;
HudSuiteOptions g_hudSuiteOptions[int(HudSuite::Count)];
bool HudCustomHidden() { return false; }
DamageKillHudSettings g_damageKillHud{};
bool DamageKillHudWanted() { return g_damageKillHud.enabled; }
static int idleSpecial, idleCommon, idleBoss, extraSpecial;
void ElimCreditIdleKills(int ci,int si,int witch,int tank) {
    idleSpecial+=si;idleCommon+=ci;idleBoss+=witch+tank;
}
void DamageKillHudCreditIdle(int,int si,int) {extraSpecial+=si;}
int g_offTeam = 0;
int g_offSurvivorCharacter = -1;
ChapStatsSettings g_chapStatsSettings{true};

static DWORD TestTick() { return tick; }
bool SkeetoFeaturesOn() { return true; }
bool EngInGame() { return true; }
static bool tabEnabled = true;
bool TabBoardEnabled() { return tabEnabled; }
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
    auto* owner = ChapStatsFindLiveRecord(14);
    assert(owner && owner->survivor && !bot->survivor && !idleBoss);
    assert(bot->st[kCsCi] == 9 && bot->st[kCsTank] == 2);
    assert(owner->st[kCsCi] == 4 && owner->st[kCsTank] == 0);
    assert(optionalReads == 3 && tabSamples == 3);
    assert(ownerCommon == 4 && ownerSpecial == 1);
    assert(proxyUid == 13 && proxyCommon == 9 && proxySpecial == 2);

    ++slots[3].kills[0];
    ++slots[3].kills[1];
    tick += 499;
    ChapStatsCkptPaintPump();
    assert(tabSamples == 3 && ownerCommon == 4);
    ++tick;
    ChapStatsCkptPaintPump();
    assert(tabSamples == 6 && ownerCommon == 4 && ownerSpecial == 1);
    assert(proxyUid == 13 && proxyCommon == 10 && proxySpecial == 3);
    assert(owner->st[kCsCi] == 5);
    assert(idleSpecial==1 && idleCommon==1 && owner->st[kCsSmoker]==2);
    ChapStatsIdleDeath(3,13,"Smoker"); // late event for the replicated kill
    ChapStatsCkptPaintPump();
    assert(idleSpecial==1 && ownerSpecial==1 && proxySpecial==3);
    ChapStatsIdleDeath(3,13,"Hunter"); // counters have not arrived yet
    ChapStatsCkptPaintPump();
    assert(ownerSpecial==1 && proxySpecial==3 && idleSpecial==2 && extraSpecial==2);
    assert(owner->st[kCsHunter]==1 && owner->st[kCsSmoker]==2);
    ++slots[3].kills[3];
    ++slots[4].kills[1];
    ++slots[4].kills[3];
    tick+=500;ChapStatsCkptPaintPump();
    assert(ownerSpecial==3 && proxySpecial==4 && idleSpecial==2);
    ChapStatsRefreshPlayers();
    assert(!bot->survivor && owner->st[kCsHunter]==1);
    bot->st[kCsRescue]=1;
    bot->st[kCsHunter]=5; // unrelated history, already excluded by the live ledger
    ChapStatsFreezeRecords();
    const auto& frozen = ChapStatsFrozenRecords();
    assert(frozen.n==3 && frozen.rec[2].userid==14);
    assert(frozen.rec[2].st[kCsHunter]==1 && frozen.rec[2].st[kCsRescue]==1);
    assert(frozen.rec[0].st[kCsRescue]==0);

    first->st[kCsCi] = 17;
    PutPlayer(1, 11, 2, 201, false, "Replacement");
    slots[2].readable = false;
    ChapStatsRefreshPlayers();
    assert(first->acct == 201 && first->st[kCsCi] == 0 && first->present);
    assert(!second->present && second->acct == 102);

    g_chapStatsSettings.enabled = false;
    const int beforeTab=tabSamples, beforeOptional=optionalReads;
    tick += 500;
    ChapStatsCkptPaintPump();
    assert(tabSamples == beforeTab+2 && optionalReads == beforeOptional);

    const auto sampleOwner = [&](bool confirmed) {
        const int before=unownedBotSamples;
        tick+=500;ChapStatsCkptPaintPump();
        assert(unownedBotSamples==before+(confirmed?0:1));
    };
    slots[4].kills[0] = slots[4].kills[1] = slots[4].kills[3] = 0;
    sampleOwner(true);
    assert(ownerCommon == 0 && ownerSpecial == 0);
    assert(proxyUid == 13 && proxyCommon == 10 && proxySpecial == 4);
    slots[4].kills[0]=4;slots[4].kills[1]=2;slots[4].kills[3]=1;
    sampleOwner(true);
    botOwner=0;sampleOwner(false); // Cleared association, human remains online.
    slots[4].team=2;sampleOwner(false); // Return to play.
    slots[4].team=1;botOwner=14;sampleOwner(true); // Idle again.
    slots[4].team=3;sampleOwner(false); // Ordinary switch with old positive bot field.
    slots[4].team=1;ownerConnected=false;sampleOwner(false); // Stale PlayerInfo after disconnect.
    ownerConnected=true;sampleOwner(true);
    idleResourceAvailable=false;sampleOwner(false);
    idleResourceAvailable=true;sampleOwner(true);
    // A new idle interval starts at the bot's current totals. Without a
    // server-side copy, keep the missing kill on return and count the next one.
    g_chapStatsSettings.enabled=true;
    ++slots[3].kills[2];sampleOwner(true);
    assert(ownerSpecial==3 && proxySpecial==5 && idleSpecial==3 && owner->st[kCsBoomer]==1);
    slots[4].team=2;slots[3].readable=false;
    ChapStatsOnSwap(14,13,true); ChapStatsCkptPaintPump();
    assert(ownerSpecial==3 && !proxyUid && owner->st[kCsBoomer]==1);
    ++slots[4].kills[2];tick+=500;ChapStatsCkptPaintPump();
    assert(ownerSpecial==4 && owner->st[kCsBoomer]==2);
    ChapStatsResetIdleKills();
    ChapStatsCkptPaintPump();
    assert(ownerSpecial==4 && owner->st[kCsBoomer]==1);
    g_chapStatsSettings.enabled=false;
    // A standalone kill HUD must not depend on TAB or the chapter panel.
    tabEnabled=false;slots[4].team=1;slots[3].readable=true;
    ChapStatsOnSwap(14,13,false);ChapStatsCkptPaintPump();
    ++slots[3].kills[5];tick+=500;ChapStatsCkptPaintPump();
    assert(idleSpecial==4);
    ownerConnected=false; ++slots[3].kills[5];tick+=500;ChapStatsCkptPaintPump();
    assert(idleSpecial==4);
    ownerConnected=true;tick+=500;ChapStatsCkptPaintPump();
    ChapStatsIdleDeath(-1,13,"Hunter");
    ChapStatsOnSwap(14,13,true);
    slots[4].team=2;slots[3].readable=false;g_dbgLocalTeam=2;
    ChapStatsCkptPaintPump();
    assert(idleSpecial==5 && extraSpecial==5);
    tick+=500;ChapStatsCkptPaintPump();
    assert(idleSpecial==5);
    // Match TAB when a proxy's counters restart without a new bot userid.
    // No death events are needed for these replicated gains.
    tabEnabled=true;g_chapStatsSettings.enabled=true;
    slots[4].team=1;slots[3].readable=true;g_dbgLocalTeam=1;
    ChapStatsOnSwap(14,13,false);ChapStatsCkptPaintPump();
    slots[3].kills[6]=2;sampleOwner(true);
    assert(owner->st[kCsCharger]==2 && idleSpecial==7);
    slots[3].kills[6]=0;sampleOwner(true);
    slots[3].kills[6]=1;sampleOwner(true);
    assert(owner->st[kCsCharger]==3 && idleSpecial==8);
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
