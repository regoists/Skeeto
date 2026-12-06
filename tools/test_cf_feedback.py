
"""Exercise the real CF Paint pump and scoreboard with fake engine boundaries."""
from pathlib import Path
import tempfile
from skeeto_test_harness import CORE, CPP17, block, compile_cpp, run_fixture, write_cpp

PRE = r'''
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstring>
#include "clientux/combat/skeeto_cf_feedback.h"
static DWORD fixtureNow=1000, g_cfHudDemoUntil=0, g_overlayClearAt=0;
#define GetTickCount() fixtureNow
static bool g_cfDefense=false,g_optIcon=true,g_optSound=true,g_hudPostMissionQuiet=false,
            g_optPauseSampling=false,g_menuVisible=false,g_features=true,exactCommon=false;
static int g_optSfxVol=100,g_menuPage=0,g_cfFeedbackMode=0,g_cfFeedbackScope=0,
           g_cfBioFlightSpeed=100,g_cfChallengeFlightSpeed=100;
static constexpr int kMenuPageCfFeedback=160;
static std::atomic_bool g_run{true},g_paintInGame{true},g_paintLoading{false},g_paintGameUiVisible{false},
    g_cfHudReset{false},g_cfBoostRequest{false},g_cfBoostArmed{false};
static std::atomic_int g_dbgLifeState{0},g_dbgLocalTeam{2},g_cfFeedbackDemand{0},g_cfFeedbackTargetDemand{0},
    g_cfHudDropped{0},g_cfHudHostEvents{0},g_cfHudClientEvents{0},g_cfHudChargeStatus{0};
static std::atomic_uint g_feedbackQueueEpoch{1},g_cfHudGeneration{0};
static unsigned g_cfHudGameEpoch=~0u;
static bool g_cfHudSawExactHit=false;
static skcfhud::State g_cfHud{},g_cfHudDemo{};
static int g_cfHudJobCount=0, gameFileChecks=0, playedSounds=0;
static SRWLOCK g_cfHudLock=SRWLOCK_INIT;
struct CfHudEvent { int kind,target,damage,special,burn,cat; unsigned epoch,generation; };
static CfHudEvent g_cfHudJobs[64]{};
static bool SkeetoFeaturesOn(){return g_features;}
enum class ListenDamageSource{Common};
static bool ListenDamageSourceAvailable(ListenDamageSource){return exactCommon;}
static bool CfLocalSurvivorHealth(int&,int&,int&,bool&){return false;}
static unsigned DlcCatalogGeneration(){return 0;}
static bool DlcGameFileExists(const char*){++gameFileChecks;return false;}
static const char* NormSoundSample(const char* s){return s;}
static bool EngEmitLocalSfx(const char*,float){++playedSounds;return true;}
static bool MenuEnsureSurf(){return false;}
static bool SurfGetScreenSize(int*,int*){return false;}
struct SurfDrawingLease{bool ready=false;};
static void CfHudDraw(skcfhud::State&,DWORD,int,int,bool){}
'''
TEST = r'''
static int Score(int key) {
    for (const auto& bank:g_cfHud.banks) if (bank.key==key) return bank.total;
    return 0;
}
int main() {
    CfFeedbackPaint();
    CfFeedbackEnqueue(1,7,600,1,0,3);
    assert(!CfFeedbackWanted() && !g_cfHudJobCount && !gameFileChecks);

    g_cfFeedbackMode=1; CfFeedbackPaint();
    CfFeedbackEnqueue(3,7,640,1,0,3);
    CfFeedbackEnqueue(3,8,400,1,0,3);
    CfFeedbackPaint();
    assert(Score(7)==640 && Score(8)==400 && g_cfHud.badges[3].showLevel==0 && g_cfHudSawExactHit);

    // Kill and locally drained damage can reach the CF queue in this order.
    CfFeedbackEnqueue(2,7,100,1,0,3);
    CfFeedbackEnqueue(3,7,470,1,0,3);
    CfFeedbackPaint();
    assert(Score(7)==1110 && g_cfHud.badges[3].showLevel==1 && g_cfHud.killUntil>fixtureNow);
    CfFeedbackEnqueue(3,7,100,1,0,3);
    CfFeedbackEnqueue(3,8,100,1,0,3);
    CfFeedbackPaint();
    assert(Score(7)==1110 && Score(8)==500);
    CfFeedbackEnqueue(3,135,150,1,0,3); // Same slot, new life.
    CfFeedbackPaint();
    assert(Score(135)==150);
    fixtureNow+=1500; CfFeedbackPaint();
    assert(gameFileChecks==1 && playedSounds==0); // Missing assets are not played.

    // Public/unsupported host source uses fallback scoring, exact common does not double count.
    exactCommon=true;
    CfFeedbackEnqueue(3,0,80,0,0,0);
    CfFeedbackEnqueue(2,0,100,0,0,0); CfFeedbackPaint();
    assert(Score(0)==80);
    exactCommon=false;
    CfFeedbackEnqueue(2,0,100,0,0,0); CfFeedbackPaint();
    assert(Score(0)==180);

    CfFeedbackEnqueue(1,9,600,1,0,3);
    ++g_feedbackQueueEpoch; CfFeedbackPaint();
    assert(Score(9)==0 && Score(7)==0 && !g_cfHudSawExactHit);
    g_paintLoading=true; CfFeedbackPaint(); assert(!CfFeedbackWanted());
    g_paintLoading=false; g_cfFeedbackMode=2; CfFeedbackPaint();
    g_cfHud.charge=40; g_cfHud.shown=40;
    g_cfBoostRequest=true; g_menuVisible=true; CfFeedbackPaint();
    assert(!g_cfHud.boosting && !g_cfBoostArmed);
    g_menuVisible=false; g_cfBoostRequest=true; CfFeedbackPaint();
    assert(g_cfHud.boosting && !g_cfBoostArmed);
    g_optPauseSampling=true; CfFeedbackPaint();
    assert(!CfFeedbackWanted() && !g_cfHud.boosting && !g_cfBoostArmed);
}
'''

def main():
    runtime = (CORE / "clientux/combat/skeeto_cf_feedback_runtime.cpp").read_text(encoding="utf-8-sig")
    production = "\n".join(block(runtime, rf"^(?:bool|void) {name}\(") for name in (
        "CfFeedbackWanted", "CfFeedbackAccepts", "CfFeedbackEnqueue", "CfFeedbackPaint"))
    assert "CfFeedbackRegisterModeVar" not in runtime and "skeeto_cf_host_hit" not in runtime
    listen = (CORE / "clientux/combat/skeeto_damage_events_queue.cpp").read_text(encoding="utf-8-sig")
    assert "|| CfFeedbackWanted()" in listen and "CfFeedbackEnqueue(3," in listen
    with tempfile.TemporaryDirectory(prefix="skeeto-cf-feedback-") as directory:
        work = Path(directory)
        cpp = write_cpp(work / "fixture.cpp", PRE + production + "\n" + TEST)
        exe = work / "fixture.exe"
        compile_cpp([cpp], exe, flags=("/MT", *CPP17, "/W3", "/WX"), includes=[CORE])
        result = run_fixture(exe, timeout=10)
        if result.returncode:
            print(result.stdout, result.stderr)
            raise SystemExit(1)
    print("PASS: CF Paint off-state, native/fallback scoring, per-target badges, assets, world reset and boost")

if __name__ == "__main__":
    main()
