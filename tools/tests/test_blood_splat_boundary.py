"""A queued flesh sound must not survive the boundary that drops its hit."""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import locate
from test_support.harness import CPP17, CORE, block, check_fixture, compile_cpp, write_cpp

FIXTURE = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <memory>

static DWORD now = 1000;
static DWORD FakeTick() { return now; }
#define GetTickCount FakeTick

static bool g_optBloodSplat = true, g_optSound = true, g_optFeedbackInterruptSound = false;
static bool features = true, inGame = true, loadingScreen = false;
static int emitted = 0;
static bool SkeetoFeaturesOn() { return features; }
static bool EngInGame() { return inGame; }
static bool EngDrawingLoading() { return loadingScreen; }
enum class SfxEmitBus { InterruptFeedback, ClientUx };
static void EngEmitLocalSfxBus(const char*, float, SfxEmitBus) { ++emitted; }

// Unrelated boundary work.
static void HitFeedbackResetStyleStreaks() {}
struct FxJob { struct { std::shared_ptr<int> overlaySequence; } fx; };
static FxJob g_fxJobs[2][4];
static int g_fxJobN, g_fxWriteBuffer, g_hpDropN, g_damageEventCount;
static std::atomic<bool> g_fxJobsPending, g_hpDropsPending, g_damageEventsPending;
static void HitFeedbackRequestOverlayClear() { assert(false); }
static std::atomic<unsigned> g_feedbackQueueEpoch;
static DWORD g_lastLocalGunImpactAt, g_pendingCommonHitAt, g_overlayClearAt;
static bool g_pendingCommonHit;
static CRITICAL_SECTION g_fxHpCs;
static void FxHpCsEnsure() { static bool ready = false; if (!ready) { InitializeCriticalSection(&g_fxHpCs); ready = true; } }
static void HitFeedbackClearOverlay() {}
static void ClearCiImpactsLocked() {} static void SiHealthResetLives() {} static void ResetHeadHitRuntime() {}
static void CheckpointDmgResetMap() {} static void ElimCkptResetSample() {} static void DamageSourceHudClear() {}
static void FriendlyFireHudClear() {} static void SiAggroHudClear() {} static void WitchRageHudClear() {}
static void WitchHpHudClear() {} static void BossDmgBoardClear() {} static void IgniteHudClear() {}

PRODUCTION

static void Reset() {
    HitFeedbackBloodSplatReset();
    emitted = 0; now = 1000; g_optBloodSplat = g_optSound = features = inGame = true; loadingScreen = false;
}
static void Paint(DWORD at) { now = at; HitFeedbackBloodSplatPaint(); HitFeedbackBloodSplatPaint(); }

int main() {
    // A normal hit: silent before its deadline, one sound at it, none after.
    Reset(); BloodSplatNoteHit();
    const DWORD due = 1000 + 200 + (1000 & 127);
    Paint(due - 1); assert(emitted == 0);
    Paint(due); assert(emitted == 1);
    Paint(due + 5000); assert(emitted == 1);

    // Map entry, leaving the world and disconnect all use the boundary cleanup.
    Reset(); BloodSplatNoteHit();
    HitFeedbackClearOnMapBoundary();
    Paint(11000); assert(emitted == 0);
    // The cooldown is cleared too, so the first hit on the new map is heard once.
    Reset(); BloodSplatNoteHit(); HitFeedbackClearOnMapBoundary();
    now = 1001; BloodSplatNoteHit();
    Paint(5000); assert(emitted == 1);

    // Pause-sampling edge drops queued feedback.
    Reset(); BloodSplatNoteHit(); DiscardFeedbackWork();
    Paint(11000); assert(emitted == 0);

    // Disabling cancels; re-enabling does not revive the old hit.
    Reset(); BloodSplatNoteHit();
    HitFeedbackToggleBloodSplat(); assert(!g_optBloodSplat);
    HitFeedbackToggleBloodSplat(); assert(g_optBloodSplat);
    Paint(11000); assert(emitted == 0);
    now = 12000; BloodSplatNoteHit(); Paint(13000); assert(emitted == 1);

    // Sound policy at delivery time still applies.
    for (bool* gate : {&g_optSound, &features, &inGame}) {
        Reset(); BloodSplatNoteHit(); *gate = false;
        Paint(11000); assert(emitted == 0);
    }
    Reset(); BloodSplatNoteHit(); loadingScreen = true; Paint(11000); assert(emitted == 0);
    puts("blood splat: one sound per valid hit, none across boundaries");
}
'''


def main():
    source = locate("skeeto_hit_feedback.cpp").read_text(encoding="utf-8-sig")
    state = "\n".join(re.findall(r"^static std::atomic<unsigned> g_bloodSplat\w+\{0\};", source, re.M))
    functions = [block(source, rf"^(?:static )?void {name}\([^;\n]*\) \{{") for name in (
        "DropQueuedFxJobsLocked", "HitFeedbackClearOnMapBoundary", "DiscardFeedbackWork",
        "HitFeedbackToggleBloodSplat", "HitFeedbackBloodSplatReset",
        "BloodSplatNoteHit", "HitFeedbackBloodSplatPaint")]
    production = "\n".join(["void HitFeedbackBloodSplatReset();", state, *functions])
    with tempfile.TemporaryDirectory(prefix="skeeto-blood-splat-") as temp:
        folder = Path(temp)
        exe = folder / "splat.exe"
        compile_cpp([write_cpp(folder / "splat.cpp", FIXTURE.replace("PRODUCTION", production))], exe,
                    flags=CPP17, includes=[CORE])
        check_fixture(exe)
    print("PASS blood splat boundary cancellation and emission counts")


if __name__ == "__main__":
    main()
