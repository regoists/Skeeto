"""Execute production chapter control-event dispatch and score-toast updates."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, run_fixture, require_block
import tempfile
import unittest
from test_support.harness import ROOT
from skeeto_core_paths import locate

HARNESS = r'''
#include <cstdio>
#include <cstring>
#include "chapstats/skeeto_chapstats_events.h"
#include "chapstats/skeeto_chapstats_lifecycle.h"
#include "chapstats/skeeto_chapstats_events_host.h"
#include "chapstats/skeeto_chapstats_event_state.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "settings/skeeto_chapstats_settings.h"
#include "chapstats/skeeto_chapstats_roster.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/helpers/skeeto_player_info.h"
#include "shared/skeeto_runtime.h"
#include "hud/satellite/skeeto_hud.h"
#include "killfeed/skeeto_killfeed_mod_externs.h"

ChapStatsSettings g_chapStatsSettings{true};
static bool toastWanted = true;
static bool checkpointReady;
static bool checkpointDeath;
static bool frozenFromEvent;
static ChapStatsRec records[33]{};

struct Event { int userid, victim, rescuer, attacker; };
int EvInt(void* event, const char* name, int fallback) {
    const auto& e = *static_cast<Event*>(event);
    if (!strcmp(name, "userid")) return e.userid;
    if (!strcmp(name, "victim")) return e.victim;
    if (!strcmp(name, "rescuer")) return e.rescuer;
    if (!strcmp(name, "attacker")) return e.attacker;
    return fallback;
}
bool EvBool(void* event, const char* name, bool fallback) {
    return static_cast<Event*>(event)->attacker && !strcmp(name,"headshot") ? true : fallback;
}
const char* EvStr(void* event, const char* name, const char* fallback) {
    return static_cast<Event*>(event)->attacker && !strcmp(name,"victimname") ? "Hunter" : fallback;
}
ChapStatsRec* ChapStatsRecFor(int uid) {
    if (auto* r = ChapStatsFindLiveRecord(uid)) return r;
    return uid > 0 && uid < 33 ? &records[uid] : nullptr;
}
bool ChapStatsScoreHudCaptureWanted(int) { return toastWanted; }
int ChapStatsScoreTotal(const ChapStatsRec& r) { return -100*r.st[kCsPinned] + 50*r.st[kCsRescue]; }
bool ChapStatsUidIsSurvivor(int uid) { return uid > 0 && uid < 33; }
int TabBoardCreditUid(int uid) { return uid == 13 ? 14 : uid; }
bool CkptZombieKillsReady() { return checkpointReady; }
bool ChapStatsCheckpointHasStat(int stat) { return checkpointReady && checkpointDeath && stat == kCsDeath; }
static int archivedRows, starts;
void MainUiBattleOnStatsPhase(ChapStatsPhase phase) {
    if (phase == ChapStatsPhase::BeforeFreeze && !ChapStatsSnapshotPending() && !frozenFromEvent)
        archivedRows = ChapStatsLiveRecords().n;
}
void ChapStatsFreezeChapter() {
    frozenFromEvent = true;
    ChapStatsFreezeRecords();
}
void MainUiBattleOnChapterStart() {
    if (!ChapStatsLiveRecords().n) ++starts;
}
int EngPlayerForUserID(int) { return 0; }
int EngLocal() { return 1; }
bool AttackWasCharging(int) { return false; }
bool VictimWasAirborne(int, bool) { return false; }
bool EventWeaponIsMelee(void*) { return false; }
void Log(const char*, ...) {}
'''

FIXTURE = r'''
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 Event e{10,1,2};
 // Collision/carry may end with a self-kill or a teammate kill: no pin debit.
 ChapStatsOnEvent("charger_impact",&e);ChapStatsOnEvent("charger_carry_start",&e);
 CHECK(records[1].st[kCsPinned]==0&&ChapStatsScoreToastCount()==0);
 ChapStatsOnEvent("charger_carry_end",&e);
 CHECK(records[1].st[kCsPinned]==0&&ChapStatsScoreToastCount()==0);
 // A real carry -> pummel episode charges only at the pummel event.
 ChapStatsOnEvent("charger_carry_start",&e);ChapStatsOnEvent("charger_pummel_start",&e);
 CHECK(records[1].st[kCsPinned]==1&&ChapStatsScoreToastCount()==1);
 CHECK(ChapStatsScoreToastFromNewest(0).kind==kCsToastPenalty&&ChapStatsScoreToastFromNewest(0).detail==kCsDetailChargerPummel);
 CHECK(ChapStatsScoreToastFromNewest(0).delta==-100);
 ChapStatsOnEvent("charger_pummel_end",&e);
 CHECK(records[1].st[kCsPinned]==1&&records[2].st[kCsRescue]==1);
 // Another real pummel by the same Charger is a new pin, with no time window.
 ChapStatsOnEvent("charger_pummel_start",&e);
 CHECK(records[1].st[kCsPinned]==2&&ChapStatsScoreToastFromNewest(0).delta==-100);
 // A pummel with no observed carry (e.g. stationary grab) still counts.
 e.victim=3;ChapStatsOnEvent("charger_pummel_start",&e);
 CHECK(records[3].st[kCsPinned]==1);
 // No rescuer / self-rescue must not grant teammate support credit.
 e.rescuer=3;ChapStatsOnEvent("charger_pummel_end",&e);
 CHECK(records[3].st[kCsRescue]==0);
 e.rescuer=0;ChapStatsOnEvent("charger_pummel_end",&e);
 CHECK(records[3].st[kCsRescue]==0);
 // Statistics work without score popups, and stay inactive while disabled.
 toastWanted=false;e.victim=4;int before=ChapStatsScoreToastCount();
 ChapStatsOnEvent("charger_pummel_start",&e);
 CHECK(records[4].st[kCsPinned]==1&&ChapStatsScoreToastCount()==before);
 g_chapStatsSettings.enabled=false;ChapStatsOnEvent("charger_pummel_start",&e);
 CHECK(records[4].st[kCsPinned]==1);
 // Keep the existing Smoker criterion and penalty detail.
 g_chapStatsSettings.enabled=true;toastWanted=true;e.victim=5;
 ChapStatsOnEvent("choke_start",&e);
 CHECK(records[5].st[kCsPinned]==1&&ChapStatsScoreToastFromNewest(0).detail==kCsDetailSmoker);
 // Checkpoint ownership and event-thread snapshot dispatch stay in the real module.
 checkpointReady=true;checkpointDeath=true;
 ChapStatsOnEvent("player_death",&e);
 CHECK(records[10].st[kCsDeath]==0);
 checkpointDeath=false;
 ChapStatsOnEvent("player_death",&e);
 CHECK(records[10].st[kCsDeath]==1);
 auto* player=ChapStatsAllocateLiveRecord(10);
 CHECK(player);
 player->survivor=true;
 DispatchChapterStats("map_transition",&e);
 CHECK(ChapStatsSnapshotPending()&&!frozenFromEvent);
 DispatchChapterStats("round_start",&e);
 CHECK(!ChapStatsSnapshotPending()&&frozenFromEvent&&archivedRows==1&&starts==1);
 frozenFromEvent=false;
 DispatchChapterStats("round_start",&e);
 CHECK(!frozenFromEvent&&starts==2);
 CHECK(ChapStatsFrozenRecords().n==1&&ChapStatsLiveRecords().n==0&&ChapStatsScoreToastCount()==0);
 // One Hunter headshot is reported by both player_death and the bot checkpoint.
 auto* owner=ChapStatsAllocateLiveRecord(14);
 auto* bot=ChapStatsAllocateLiveRecord(13);
 CHECK(owner && bot);
 owner->survivor=true;
 bot->bot=true;
 bot->idleOwner=14;
 Event hunter{20,0,0,13};
 toastWanted=false;
 ChapStatsOnEvent("player_death",&hunter);
 bot->st[kCsHs]=1; // replicated checkpoint headshots
 owner->st[kCsHunter]=1; // credited by the idle kill ledger
 ChapStatsFreezeRecords();
 const auto& snapshot=ChapStatsFrozenRecords();
 CHECK(snapshot.n==1 && snapshot.rec[0].userid==14);
 CHECK(snapshot.rec[0].st[kCsHs]==1 && snapshot.rec[0].hsKill[kCsHunter]==1);
 checkpointReady=false;
 ChapStatsOnEvent("player_death",&hunter);
 CHECK(owner->st[kCsHunter]==2 && owner->hsKill[kCsHunter]==1);
 return 0;
}
'''


class ChapterControlEvents(unittest.TestCase):
    def test_carry_pummel_release_and_score_toasts(self):
        core = ROOT / "src/skeeto/core"
        dispatch = require_block(locate("skeeto_game_events.cpp"), r"^static void DispatchChapterStats\(")
        code = HARNESS + dispatch + FIXTURE
        with tempfile.TemporaryDirectory(prefix='skeeto-control-score-') as directory:
            folder = Path(directory)
            cpp = write_cpp(folder / 'test.cpp', code)
            exe = folder / 'test.exe'
            compile_cpp([cpp, locate("skeeto_chapstats_events.cpp"), locate("skeeto_chapstats_event_state.cpp"),
                         locate("skeeto_chapstats_model.cpp")], exe, flags=CPP17, includes=[core])
            result = run_fixture(exe)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()
