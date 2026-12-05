"""Execute production chapter control-event dispatch and score-toast updates."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from test_chapstats_pages import ROOT
from skeeto_core_paths import locate

HARNESS = r'''
#include <cstdio>
#include <cstring>
#include "chapstats/skeeto_chapstats_events.h"
#include "chapstats/skeeto_chapstats_events_host.h"
#include "chapstats/skeeto_chapstats_event_state.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "settings/skeeto_chapstats_settings.h"
#include "chapstats/skeeto_chapstats_roster.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "bus/skeeto_host.h"
#include "hud/satellite/skeeto_hud.h"
#include "killfeed/skeeto_killfeed_mod_externs.h"

ChapStatsSettings g_chapStatsSettings{true};
static bool toastWanted = true;
static bool checkpointReady;
static bool checkpointDeath;
static bool frozenFromEvent;
static ChapStatsRec records[33]{};

struct Event { int userid, victim, rescuer; };
int EvInt(void* event, const char* name, int fallback) {
    const auto& e = *static_cast<Event*>(event);
    if (!strcmp(name, "userid")) return e.userid;
    if (!strcmp(name, "victim")) return e.victim;
    if (!strcmp(name, "rescuer")) return e.rescuer;
    return fallback;
}
bool EvBool(void*, const char*, bool fallback) { return fallback; }
const char* EvStr(void*, const char*, const char* fallback) { return fallback; }
ChapStatsRec* ChapStatsRecFor(int uid) { return uid > 0 && uid < 33 ? &records[uid] : nullptr; }
bool ChapStatsScoreHudCaptureWanted(int) { return toastWanted; }
int ChapStatsScoreTotal(const ChapStatsRec& r) { return -100*r.st[kCsPinned] + 50*r.st[kCsRescue]; }
bool ChapStatsUidIsSurvivor(int uid) { return uid > 0 && uid < 33; }
bool CkptZombieKillsReady() { return checkpointReady; }
bool ChapStatsCheckpointHasStat(int stat) { return checkpointReady && checkpointDeath && stat == kCsDeath; }
void ChapStatsFreezeFromEvent() {
    frozenFromEvent = true;
    ChapStatsSnapshotConsumeRequest();
    ChapStatsFreezeRecords();
}
int EngPlayerForUserID(int) { return 0; }
int EngLocal() { return 1; }
bool WorldNoticeWasCharging(int) { return false; }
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
 ChapStatsOnEvent("map_transition",&e);
 CHECK(ChapStatsSnapshotPending()&&!frozenFromEvent);
 ChapStatsOnEvent("round_start",&e);
 CHECK(!ChapStatsSnapshotPending()&&frozenFromEvent);
 CHECK(ChapStatsFrozenRecords().n==1&&ChapStatsLiveRecords().n==0&&ChapStatsScoreToastCount()==0);
 return 0;
}
'''


class ChapterControlEvents(unittest.TestCase):
    def test_carry_pummel_release_and_score_toasts(self):
        core = ROOT / "src/skeeto/core"
        code = HARNESS + FIXTURE
        with tempfile.TemporaryDirectory(prefix='skeeto-control-score-') as directory:
            folder = Path(directory)
            (folder / 'test.cpp').write_text(code, encoding='utf-8')
            vswhere = Path(os.environ['ProgramFiles(x86)']) / 'Microsoft Visual Studio/Installer/vswhere.exe'
            vs = subprocess.check_output([str(vswhere), '-latest', '-products', '*', '-requires',
                'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'], text=True).strip()
            (folder / 'run.bat').write_text(f'@echo off\ncall "{vs}\\VC\\Auxiliary\\Build\\vcvarsall.bat" x86 >nul\n'
                f'cl /nologo /EHsc /std:c++17 /utf-8 /I"{core}" test.cpp '
                f'"{locate("skeeto_chapstats_events.cpp")}" "{locate("skeeto_chapstats_event_state.cpp")}" '
                f'"{locate("skeeto_chapstats_model.cpp")}" /Fe:test.exe\n'
                'if errorlevel 1 exit /b 1\ntest.exe\nexit /b %errorlevel%\n', encoding='utf-8')
            result = subprocess.run(['cmd', '/c', str(folder / 'run.bat')], cwd=folder,
                capture_output=True, text=True, errors='replace')
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()
