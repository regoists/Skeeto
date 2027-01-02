"""Exercise the production checkpoint sampler, Paint boundaries and round clock."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import block, compile_run, locate, required_match


PRELUDE = r"""
#include <atomic>
#include <cassert>
#include <cstring>
#include <initializer_list>

using DWORD = unsigned long;
static DWORD tick = 0;
static unsigned clockReads = 0;
static DWORD GetTickCount() { ++clockReads; return tick; }

constexpr int kCkptZkN = 9;
static int current[kCkptZkN]{};
enum HudSuitePart { HudPartKills };
static bool suiteKills=false;
bool HudSuitePartEnabled(HudSuitePart) { return suiteKills; }
#include "settings/skeeto_elim_hud_settings.h"
static ElimHudSettings testElim{true};
const ElimHudSettings& g_elimHud = testElim;
static bool readOK=true, ready=true, active=true, inGame=true;
static std::atomic_bool g_run{true};
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{1}, {-1}, {2}, {-1}};
const PaintLocalPawn& g_paintPawn = testPawn;
static std::atomic_int g_elimCi{0}, g_elimSi{0}, g_elimWitch{0}, g_elimTank{0};
static void* g_engine=current;
static unsigned reads=0, persistenceCalls=0;

static bool CkptZombieKillsReady() { return ready; }
static bool SkeetoFeaturesOn() { return true; }
static bool FeedbackLocalSurvivorActive() { return active; }
static bool EngInGame() { return inGame; }
static void* EntGet(int index) { return index==1 ? current : nullptr; }
static bool EntReadable(void* ent) { return ent!=nullptr; }
static bool CkptReadZombieKills(void*, int* counts) {
    ++reads;
    if (!readOK) return false;
    std::memcpy(counts, current, sizeof(current));
    return true;
}
static void ElimPersistMarkChanged() { ++persistenceCalls; }
"""

CASES = r"""
static void testRoundClock() {
    RoundTimerOnEnd();
    assert(RoundElapsedMs() == 0 && clockReads == 0);
    for (DWORD start : {0ul, 100ul, 0xfffffff0ul}) {
        tick = start;
        RoundTimerOnStart();
        assert(RoundElapsedMs() == 0);
        tick += 16;
        assert(RoundElapsedMs() == 16);
        tick += 2000;
        assert(RoundElapsedMs() == 2016);
        RoundTimerOnEnd();
        const auto frozenReads = clockReads;
        tick += 5000;
        RoundTimerOnEnd();
        assert(RoundElapsedMs() == 2016 && clockReads == frozenReads);
    }
    RoundTimerOnStart();
    tick += 300;
    RoundTimerOnStart();
    assert(RoundElapsedMs() == 0);
}

int main() {
    testRoundClock();
    current[0]=4;
    ElimCkptPaintPump();
    assert(g_elimCi==0 && persistenceCalls==0 && reads==1);
    current[0]=6; current[1]=4; current[6]=2; current[7]=3; current[8]=1;
    ElimCkptPaintPump();
    assert(g_elimCi==2 && g_elimSi==9 && g_elimWitch==3 && g_elimTank==1);
    assert(persistenceCalls==1);
    ElimCkptPaintPump();
    assert(persistenceCalls==1);

    // No Paint pump during pause; delayed samples still use the same baseline.
    current[0]=8;
    ElimCkptPaintPump();
    assert(g_elimCi==4 && persistenceCalls==2);
    readOK=false; current[0]=9;
    ElimCkptPaintPump();
    assert(g_elimCi==4 && persistenceCalls==2);
    readOK=true;
    ElimCkptPaintPump();
    assert(g_elimCi==5 && persistenceCalls==3);

    // A lower baseline on chapter reset resyncs without counting old kills.
    current[0]=1;
    ElimCkptPaintPump();
    assert(g_elimCi==5 && persistenceCalls==3);
    ++current[0];
    ElimCkptPaintPump();
    assert(g_elimCi==6 && persistenceCalls==4);

    // A later counter regressing must not credit an earlier positive delta.
    current[0]=3; current[1]=0;
    ElimCkptPaintPump();
    assert(g_elimCi==6 && g_elimSi==9 && persistenceCalls==4);
    ElimCkptPaintPump();
    assert(g_elimCi==6 && g_elimSi==9 && persistenceCalls==4);
    ++current[0]; ++current[1];
    ElimCkptPaintPump();
    assert(g_elimCi==7 && g_elimSi==10 && persistenceCalls==5);

    // Map-boundary reset invalidates the baseline even if the next value rises.
    ElimCkptResetSample(); current[0]=70;
    ElimCkptPaintPump();
    assert(g_elimCi==7 && persistenceCalls==5);
    testElim.enabled=false; current[0]=80;
    const unsigned readsBeforeDisable=reads;
    ElimCkptPaintPump();
    assert(reads==readsBeforeDisable);
    suiteKills=true;
    ElimCkptPaintPump();
    assert(g_elimCi==7 && persistenceCalls==5);
    ++current[0];
    ElimCkptPaintPump();
    assert(g_elimCi==8 && persistenceCalls==6);
    testElim.enabled=true;
    ++current[0];
    ElimCkptPaintPump();
    assert(g_elimCi==9 && persistenceCalls==7);
    // Last kill and go_away_from_keyboard arrive before the same Paint.
    const int before = g_elimSi;
    ++current[1]; active=false; testPawn.team=1;
    ElimCkptPaintPump();
    assert(g_elimSi==before+1);
    ++current[1]; ElimCkptPaintPump();
    active=true; testPawn.team=2; ElimCkptPaintPump();
    assert(g_elimSi==before+1);
    return 0;
}
"""


def main():
    elim = locate("skeeto_elim_hud.cpp").read_text(encoding="utf-8-sig")
    runtime = locate("skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    feedback = locate("skeeto_hit_feedback.cpp").read_text(encoding="utf-8-sig")
    gated = block(runtime, r"^\t\tif \(!g_hudVisibility\.pauseSampling\) \{\s*AttackSampleJockeyHeight\(\);")
    assert gated.count("ElimCkptPaintPump();") == 1
    assert "ElimCkptResetSample();" in block(feedback, r"^void HitFeedbackClearOnMapBoundary\(")
    assert "ElimCkptResetSample" not in block(feedback, r"^static void DiscardFeedbackWork\(")

    definitions = [
        required_match(elim, r"^static DWORD g_roundT0[^\n]+;", label="Round start"),
        required_match(elim, r"^static bool g_roundTiming[^\n]+;", label="Round running"),
        required_match(elim, r"^static DWORD g_roundFrozenMs[^\n]+;", label="Round end"),
        block(elim, r"^void RoundTimerOnStart\("),
        block(elim, r"^void RoundTimerOnEnd\("),
        block(elim, r"^DWORD RoundElapsedMs\("),
        required_match(elim, r"^static int g_elimCkptZk[^\n]+;", label="Elimination baseline"),
        required_match(elim, r"^static bool g_elimCkptHaveSample[^\n]+;", label="Elimination validity"),
        block(elim, r"^void ElimCkptResetSample\("),
        block(elim, r"^void ElimCkptPaintPump\("),
    ]
    with tempfile.TemporaryDirectory(prefix="skeeto-elim-checkpoint-") as temp:
        compile_run("\n".join([PRELUDE, *definitions, CASES]), Path(temp))
    print("Elimination checkpoint, Paint boundary and round clock checks passed")


if __name__ == "__main__":
    main()
