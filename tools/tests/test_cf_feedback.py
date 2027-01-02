
"""Exercise the real CF Paint pump and scoreboard with fake engine boundaries."""
import _fixture_paths
from pathlib import Path
import tempfile
from test_support.harness import CORE, CPP17, block, compile_cpp, run_fixture, write_cpp

PRE = r'''
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstring>
#include <cstdio>
#include "clientux/combat/skeeto_cf_feedback.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"
#include "settings/skeeto_cf_feedback_settings.h"
static DWORD fixtureNow=1000, g_overlayClearAt=0;
#define GetTickCount() fixtureNow
#define SkeetoAnimationMs() fixtureNow
static bool g_optIcon=true,g_optSound=true,g_hudPostMissionQuiet=false,
            g_menuVisible=false,g_features=true,haveCheckpoint=false;
#include "test_support/hud_visibility.h"
static int g_offCkptZombieKills=8, zombieKills=23;
static int g_optSfxVol=100,g_menuPage=0;
static constexpr int kMenuPageCfFeedback=160;
static std::atomic_bool g_run{true},g_paintInGame{true},g_paintLoading{false},g_paintGameUiVisible{false};
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{1}, {0}, {2}, {-1}};
const PaintLocalPawn& g_paintPawn = testPawn;
static std::atomic_uint g_feedbackQueueEpoch{1};
static int gameFileChecks=0, playedSounds=0;
static bool SkeetoFeaturesOn(){return g_features;}
static const char* arg="";
static int saves=0;
static DWORD deadline=0;
static int CmdArgC(const int*){return 2;}
static const char* CmdArg(const int*,int){return arg;}
static bool ListenIsHost(){return false;}
static void ConEcho(const char*){}
static void Log(const char*,...){}
static void RequestDeferredSettingsSave(DWORD at){++saves;deadline=at;}
static bool CkptZombieKillsReady(){return haveCheckpoint;}
static void* EntGet(int ent){return ent > 0 ? &zombieKills : nullptr;}
static bool EntRead(void* ent,int off,int* out){
    if(!ent || off!=g_offCkptZombieKills || zombieKills<0)return false;
    *out=zombieKills;return true;
}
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
static void Change(const char* mode) {
    arg=mode; SkCmd_CfFeedback(nullptr);
}
static void ModeTransitions() {
    for (const char* away:{"arena","bio"}) for (bool separate:{false,true}) {
        ++g_feedbackQueueEpoch; CfFeedbackPaint();
        g_cfHud.charge=40; g_cfHud.shown=40; CfFeedbackPaint();
        Change("challenge"); CfFeedbackPaint();
        assert(g_cfBoost==CfBoostState::Armed && g_cfHud.charge==40); // Same mode preserves the round.
        CfFeedbackEnqueue(3,7,400,1,0,3);
        SkCmd_CfBoost(nullptr);
        const int before=saves;
        Change(away);
        if (separate) CfFeedbackPaint();
        Change("challenge");
        assert(saves==before+2 && deadline==fixtureNow+400);
        CfFeedbackPaint();
        assert(CfFeedbackWanted() && !Score(7) && !g_cfHud.boosting && !g_cfHud.charge && !g_cfHud.shown);
        assert(g_cfBoost==CfBoostState::Idle);
        CfFeedbackEnqueue(3,7,500,1,0,3); CfFeedbackPaint();
        assert(Score(7)==500);
        g_cfHud.charge=40; g_cfHud.shown=40; CfFeedbackPaint();
        assert(!g_cfHud.boosting && g_cfBoost==CfBoostState::Armed);
        CfFeedbackRequestBoost(); CfFeedbackPaint();
        assert(g_cfHud.boosting && g_cfBoost==CfBoostState::Idle);
    }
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

    // No hurt events are needed to account for a batch of replicated kills.
    haveCheckpoint=true;
    CfFeedbackPaint(); assert(Score(0)==0);
    zombieKills+=3; CfFeedbackPaint(); assert(Score(0)==300);
    CfFeedbackPaint(); assert(Score(0)==300);
    zombieKills=-1; CfFeedbackPaint(); assert(Score(0)==300); // Temporarily unreadable.
    zombieKills=27; CfFeedbackPaint(); assert(Score(0)==400);
    zombieKills=1; CfFeedbackPaint(); assert(Score(0)==400); // Checkpoint reset.
    ++zombieKills; CfFeedbackPaint(); assert(Score(0)==500);
    testPawn.index=2; zombieKills=90; CfFeedbackPaint(); assert(Score(0)==500);
    // No checkpoint layout: the public local kill event remains a fallback.
    haveCheckpoint=false;
    CfFeedbackEnqueue(2,0,100,0,0,0); CfFeedbackPaint();
    assert(Score(0)==600);

    CfFeedbackEnqueue(1,9,600,1,0,3);
    ++g_feedbackQueueEpoch; CfFeedbackPaint();
    assert(Score(9)==0 && Score(7)==0 && !g_cfHudSawExactHit);
    g_paintLoading=true; CfFeedbackPaint(); assert(!CfFeedbackWanted());
    g_paintLoading=false; g_cfFeedbackMode=2; CfFeedbackPaint();
    g_cfHud.charge=40; g_cfHud.shown=40;
    SkCmd_CfBoost(nullptr); CfFeedbackPaint(); // Cannot queue before Paint arms the action.
    assert(!g_cfHud.boosting && g_cfBoost==CfBoostState::Armed);

    for (int gate=0;gate<4;++gate) {
        CfFeedbackRequestBoost();
        assert(g_cfBoost==CfBoostState::Pending);
        g_menuVisible=gate==0; g_paintGameUiVisible=gate==1;
        testPawn.team=gate==2?3:2; testPawn.lifeState=gate==3;
        CfFeedbackPaint();
        assert(!g_cfHud.boosting && g_cfBoost==CfBoostState::Idle);
        g_menuVisible=false; g_paintGameUiVisible=false; testPawn.team=2; testPawn.lifeState=0;
        CfFeedbackPaint();
        assert(!g_cfHud.boosting && g_cfBoost==CfBoostState::Armed);
    }
    CfFeedbackRequestBoost(); SkCmd_CfBoost(nullptr); CfFeedbackPaint();
    assert(g_cfHud.boosting && g_cfBoost==CfBoostState::Idle);
    const auto start=g_cfHud.boostAt;
    fixtureNow+=100; SkCmd_CfBoost(nullptr); CfFeedbackPaint();
    assert(g_cfHud.boosting && g_cfHud.boostAt==start);
    testHudVisibility.pauseSampling=true; CfFeedbackPaint();
    assert(!CfFeedbackWanted() && !g_cfHud.boosting && g_cfBoost==CfBoostState::Idle);

    testHudVisibility.pauseSampling=false; CfFeedbackPaint();
    for (int gate=0;gate<5;++gate) {
        g_cfHud.charge=40; g_cfHud.shown=40; CfFeedbackPaint();
        SkCmd_CfBoost(nullptr); CfFeedbackEnqueue(3,9,600,1,0,3);
        if (gate==0) ++g_feedbackQueueEpoch;
        if (gate==1) CfFeedbackResetLayout();
        if (gate==2) g_paintInGame=false;
        if (gate==3) g_features=false;
        if (gate==4) g_run=false;
        CfFeedbackPaint();
        assert(!Score(9) && !g_cfHud.boosting && !g_cfHud.charge && g_cfBoost==CfBoostState::Idle);
        g_paintInGame=true; g_features=true; g_run=true;
        CfFeedbackPaint();
        CfFeedbackEnqueue(3,9,500,1,0,3); CfFeedbackPaint();
        assert(Score(9)==500 && !g_cfHud.boosting);
    }
    ModeTransitions();
}
'''

def main():
    runtime = (CORE / "clientux/combat/skeeto_cf_feedback_runtime.cpp").read_text(encoding="utf-8-sig")
    production = runtime[runtime.index("static std::atomic_int g_cfFeedbackDemand"):runtime.index("int CfFeedbackSiTarget(")]
    production += "\n".join(block(runtime, rf"^(?:static int|void) {name}\(") for name in (
        "SkCmd_CfBoost", "CfCommonKillDelta", "CfFeedbackPaint", "CfFeedbackRequestReset",
        "CfFeedbackSetMode", "SkCmd_CfFeedback"))
    assert "CfFeedbackRegisterModeVar" not in runtime and "skeeto_cf_host_hit" not in runtime
    listen = (CORE / "clientux/combat/skeeto_damage_events_queue.cpp").read_text(encoding="utf-8-sig")
    assert "|| CfFeedbackWanted()" in listen and "CfFeedbackEnqueue(3," in listen
    with tempfile.TemporaryDirectory(prefix="skeeto-cf-feedback-") as directory:
        work = Path(directory)
        cpp = write_cpp(work / "fixture.cpp", PRE + production + "\n" + TEST)
        exe = work / "fixture.exe"
        compile_cpp([cpp, CORE / "settings/skeeto_cf_feedback_settings.cpp",
                     CORE / "settings/skeeto_settings_registry.cpp",
                     CORE / "settings/skeeto_settings_fields.cpp"],
                    exe, flags=("/MT", *CPP17, "/W3", "/WX", "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE])
        result = run_fixture(exe, timeout=10)
        if result.returncode:
            print(result.stdout, result.stderr)
            raise SystemExit(1)
    print("PASS: CF Paint off-state, native/fallback scoring, per-target badges, assets, world reset, mode re-entry and boost")

if __name__ == "__main__":
    main()
