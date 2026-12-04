"""Build skeeto_hit_feedback.cpp entirely from HEAD runtime slices."""
from __future__ import annotations

import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HF = ROOT / "src/skeeto/core/skeeto_hit_feedback.cpp"

RANGES = [
    (18295, 18315),
    (19812, 19824),
    (19828, 19851),
    (20285, 20545),
    (21201, 21805),
]

PREAMBLE = '''#include "skeeto_hit_feedback.h"
#include "skeeto_hit_feedback_runtime_externs.h"
#include "skeeto_hit_feedback_externs.h"
#include "skeeto_hit_feedback_settings.h"
#include "skeeto_style.h"
#include "skeeto_host.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_hud.h"
#include "skeeto_recv_proxy.h"
#include "skeeto_client_dmg_num.h"
#include "skeeto_damage_events.h"
#include "skeeto_chapstats_settings.h"
#include "skeeto_chapstats_model.h"
#include "skeeto_clientux_scan.h"
#include "skeeto_no_corpse.h"
#include "skeeto_trace_types.h"
#include "skeeto_runtime.h"
#include "skeeto_memread.h"
#include "skeeto_menu_shell_externs.h"
#include "skeeto_screenfade_externs.h"
#include "skeeto_checkpoint_stats.h"
#include "skeeto_chapstats_events_host.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstring>

// Phase F-extra wave 5: combat hit/kill feedback runtime (ex bus).
std::atomic<unsigned> g_feedbackQueueEpoch{0};
DWORD g_overlayClearAt = 0;
std::atomic_bool g_overlayBoundaryClearPending{false};

static constexpr DWORD kOverlayClearMs = 240;
static constexpr DWORD kOverlayClearMsHit = 110;
static constexpr DWORD kOverlayClearMsFx = 260;
static char g_overlaySequence[kDlcMaxOverlaySequence][96]{};
static int g_overlaySequenceCount = 0;
static int g_overlaySequenceIndex = 0;
static DWORD g_overlaySequenceStartAt = 0;
static DWORD g_overlaySequenceStepMs = 0;
DWORD g_lastHitFeedbackAt = 0;
DWORD g_suppressCommonHitUntil = 0;
bool g_pendingCommonHit = false;
DWORD g_pendingCommonHitAt = 0;
bool g_pendingCiImpactScan = false;
float g_ciTracePos[3]{};
DWORD g_lastCiTraceAt = 0;
static constexpr DWORD kCiTraceMinIntervalMs = 40;
float g_lastImpactPos[3]{};
bool g_haveImpactPos = false;
static int g_ciStreak = 0;
static int g_siStreak = 0;
static DWORD g_ciStreakLastKillAt = 0;
static DWORD g_siStreakLastKillAt = 0;
static int g_commonHitLogLeft = 40;

extern int g_ckptWitchCachedId;
extern int g_ckptTankCachedId;
extern bool g_elimCkptHaveSample;
extern DWORD g_meleeKillAt;
extern int g_meleeKillUid;
extern std::atomic<unsigned> g_bloodSplatDue;
extern std::atomic<unsigned> g_bloodSplatCooldown;
extern bool g_optClientInfectedHp;
extern bool g_optClientDmgNum;

static int EntIndexOf(void* ent);
static bool NeedGunHitAttribution();
static void FeedbackAdvanceStreak(const char* channel, int* streak, DWORD* lastKillAt);
static void FeedbackSiKill(void* ev);

'''


def git_lines() -> list[str]:
    return subprocess.check_output(
        ["git", "show", "HEAD:src/skeeto/core/skeeto_client_runtime.cpp"],
        cwd=ROOT,
        text=True,
        errors="replace",
    ).splitlines(keepends=True)


def patch_body(body: str) -> str:
    reps = {
        "static void PumpGameThreadFeedback()": "void HitFeedbackPaintPump()",
        "static void ClearFeedbackQueuesOnMapBoundary()": "void HitFeedbackClearOnMapBoundary()",
        "static void PauseSamplingEdgePump()": "void HitFeedbackPauseSamplingEdgePump()",
        "static void OnBulletImpact(void* ev)": "void HitFeedbackOnBulletImpact(void* ev)",
        "static void OnKillFeedback(void* ev, bool specialInfected)": "void HitFeedbackOnKill(void* ev, bool specialInfected)",
        "static void BloodSplatPaint()": "void HitFeedbackBloodSplatPaint()",
        "static void ClearHitOverlay()": "void HitFeedbackClearOverlay()",
        "static void FeedbackCi(": "void HitFeedbackCi(",
        "static void FeedbackFf(": "void HitFeedbackFf(",
        "static void FeedbackSiHit(": "void HitFeedbackSiHit(",
    }
    for a, b in reps.items():
        body = body.replace(a, b)
    return body


def tail() -> str:
    return '''

static const int kKillStreakWindows[] = { 3, 5, 8, 10, 20, 30, 60, 0 };
static constexpr int kKillStreakWindowCount = sizeof(kKillStreakWindows) / sizeof(kKillStreakWindows[0]);

void HitFeedbackCycleStreakWindow() {
	HitFeedbackClampStreakWindow();
	for (int i = 0; i < kKillStreakWindowCount; ++i) {
		if (g_feedbackStreakWindowSec != kKillStreakWindows[i]) continue;
		g_feedbackStreakWindowSec = kKillStreakWindows[(i + 1) % kKillStreakWindowCount];
		HitFeedbackResetStyleStreaks();
		return;
	}
}

void HitFeedbackResetStyleStreaks() {
	g_ciStreak = 0;
	g_siStreak = 0;
	g_ciStreakLastKillAt = 0;
	g_siStreakLastKillAt = 0;
}

'''


def main() -> None:
    lines = git_lines()
    body = "".join("".join(lines[a - 1 : b]) for a, b in RANGES)
    HF.write_text(PREAMBLE + patch_body(body) + tail(), encoding="utf-8")
    print("wave_f5_rebuild_hf: wrote", HF.relative_to(ROOT), "lines", HF.read_text(encoding='utf-8').count(chr(10)))


if __name__ == "__main__":
    main()