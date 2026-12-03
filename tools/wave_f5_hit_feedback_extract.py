"""Phase F-extra wave 5: extract hit feedback paint/runtime from client_runtime."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
HF = ROOT / "src/skeeto/core/skeeto_hit_feedback.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"

REMOVE_RANGES: list[tuple[int, int]] = [
    (18295, 18315),   # PlayHitSound
    (19812, 19824),   # LocalEyePos
    (19828, 20545),   # gun hit .. PumpGameThreadFeedback
    (21201, 21805),   # FireParticle .. OnKillFeedback
]

HF_PREAMBLE = r'''#include "skeeto_hit_feedback.h"
#include "skeeto_hit_feedback_runtime_externs.h"
#include "skeeto_hit_feedback_externs.h"
#include "skeeto_hit_feedback_settings.h"
#include "skeeto_style.h"
#include "skeeto_host.h"
#include "skeeto_engine_helpers.h"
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
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstring>

// Phase F-extra wave 5: combat hit/kill feedback runtime (ex bus).
std::atomic<unsigned> g_feedbackQueueEpoch{0};
DWORD g_overlayClearAt = 0;
std::atomic_bool g_overlayBoundaryClearPending{false};

'''


def extract(lines: list[str], ranges: list[tuple[int, int]]) -> str:
    out: list[str] = []
    for lo, hi in ranges:
        out.append("".join(lines[lo - 1 : hi]))
    return "".join(out)


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def patch_runtime(text: str) -> str:
    inc = '#include "skeeto_hit_feedback.h"\n'
    if "skeeto_hit_feedback.h" not in text:
        text = text.replace(
            '#include "skeeto_hit_feedback_settings.h"',
            '#include "skeeto_hit_feedback_settings.h"\n'
            '#include "skeeto_hit_feedback_runtime_externs.h"\n'
            + inc,
            1,
        )
    reps = [
        ("PumpGameThreadFeedback();", "HitFeedbackPaintPump();"),
        ("ClearFeedbackQueuesOnMapBoundary();", "HitFeedbackClearOnMapBoundary();"),
        ("PauseSamplingEdgePump();", "HitFeedbackPauseSamplingEdgePump();"),
        ("BloodSplatPaint()", "HitFeedbackBloodSplatPaint()"),
        ("OnBulletImpact(ev);", "HitFeedbackOnBulletImpact(ev);"),
        ("OnKillFeedback(ev, true);", "HitFeedbackOnKill(ev, true);"),
        ("OnKillFeedback(ev, false);", "HitFeedbackOnKill(ev, false);"),
        ("ClearHitOverlay();", "HitFeedbackClearOverlay();"),
        ("CycleFeedbackStreakWindow();", "HitFeedbackCycleStreakWindow();"),
    ]
    for a, b in reps:
        text = text.replace(a, b)
    # Drop stale forward decls / prototypes for moved symbols
    for needle in (
        "static void PumpGameThreadFeedback();\n",
        "static void ClearFeedbackQueuesOnMapBoundary();\n",
        "static void PauseSamplingEdgePump();\n",
        "static void PumpFeedbackOverlaySequence(DWORD now);\n",
        "static void DrainFxQueue();\n",
        "static void RunDeferredCiTrace();\n",
        "static void BloodSplatPaint();\n",
        "static void BloodSplatNoteHit();\n",
        "void PlayHitSound(const char* relativePath);\n",
        "void FireFX(const char* name, float x, float y, float z);\n",
        "static void ClearHitOverlay(); // defined later\n",
        "static void ClearHitOverlay();\n",
        "static void FeedbackAdvanceStreak(const char* channel, int* streak, DWORD* lastKillAt);\n",
        "static void FeedbackCi(const char* kind, bool throttle, bool meleeKill, bool ignoreHitModeGate = false,\n\tfloat wx = 0.f, float wy = 0.f, float wz = 0.f);\n",
        "static void FeedbackSiHit(float wx = 0.f, float wy = 0.f, float wz = 0.f);\n",
        "static void FeedbackFf(int dmg, float wx = 0.f, float wy = 0.f, float wz = 0.f);\n",
        "static void ApplyDlcFx(const DlcFx* fx, bool throttle, float wx, float wy, float wz,\n\tDWORD defaultOverlayMs = kOverlayClearMs, bool isKill = false, bool overlayAndSound = true);\n",
    ):
        text = text.replace(needle, "")
    # Overlay state owned by hit_feedback TU
    text = text.replace("static constexpr DWORD kOverlayClearMs = 240;", "")
    text = text.replace("static constexpr DWORD kOverlayClearMsHit = 110;", "")
    text = text.replace("static constexpr DWORD kOverlayClearMsFx = 260;", "")
    text = text.replace("static DWORD g_overlayClearAt = 0;", "")
    text = text.replace(
        "static std::atomic_bool g_overlayBoundaryClearPending{false};",
        "",
    )
    for sym in (
        "static char g_overlaySequence",
        "static int g_overlaySequenceIndex",
        "static int g_overlaySequenceCount",
        "static DWORD g_overlaySequenceStartAt",
        "static DWORD g_overlaySequenceStepMs",
        "static DWORD g_lastHitFeedbackAt",
        "static int g_ciStreak",
        "static int g_siStreak",
        "static DWORD g_ciStreakLastKillAt",
        "static DWORD g_siStreakLastKillAt",
        "static int g_commonHitLogLeft",
    ):
        # Only strip lines that start with these at file level (naive but matches current layout)
        lines = text.splitlines(keepends=True)
        out = []
        for ln in lines:
            stripped = ln.lstrip()
            if stripped.startswith(sym):
                continue
            out.append(ln)
        text = "".join(out)
    text = text.replace("static std::atomic<unsigned> g_feedbackQueueEpoch{0};", "")
    for decl in (
        "static DWORD g_suppressCommonHitUntil = 0;\n",
        "static bool g_pendingCommonHit = false;\n",
        "static DWORD g_pendingCommonHitAt = 0;\n",
        "static bool g_pendingCiImpactScan = false;\n",
        "static float g_ciTracePos[3]{};\n",
        "static DWORD g_lastCiTraceAt = 0;\n",
        "static constexpr DWORD kCiTraceMinIntervalMs = 40;\n",
        "static float g_lastImpactPos[3]{};\n",
        "static bool g_haveImpactPos = false;\n",
    ):
        text = text.replace(decl, "")
    # Menu streak reset delegates to module
    block = (
        "void HitFeedbackMenuResetStyleStreaks() {\n"
        "\tg_ciStreak = 0;\n"
        "\tg_siStreak = 0;\n"
        "\tg_ciStreakLastKillAt = 0;\n"
        "\tg_siStreakLastKillAt = 0;\n"
        "}\n"
    )
    text = text.replace(block, "void HitFeedbackMenuResetStyleStreaks() { HitFeedbackResetStyleStreaks(); }\n")
    cycle = (
        "static void CycleFeedbackStreakWindow() {\n"
        "\tHitFeedbackClampStreakWindow();\n"
    )
    if cycle in text:
        a = text.index("static void CycleFeedbackStreakWindow()")
        b = text.index("}\n", a)
        # remove through closing brace of CycleFeedbackStreakWindow
        depth = 0
        i = a
        while i < len(text):
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
                if depth == 0:
                    b = i + 2
                    break
            i += 1
        text = text[:a] + text[b:]
    # Expose queue epoch / FX CS for remaining bus producers
    text = text.replace("static void FxHpCsEnsure()", "void FxHpCsEnsure()", 1)
    text = text.replace("static int g_hpDropN = 0;", "int g_hpDropN = 0;")
    text = text.replace("static int g_damageEventCount=0;", "int g_damageEventCount = 0;")
    text = text.replace("static bool HitModeCiAllowed()", "bool HitModeCiAllowed()", 1)
    text = text.replace("static bool HitModeSiAllowed()", "bool HitModeSiAllowed()", 1)
    text = text.replace("static bool FeedbackLocalSurvivorActive()", "bool FeedbackLocalSurvivorActive()", 1)
    return text


def patch_hf_body(body: str) -> str:
    body = body.replace("static void QueueHitFeedback", "static void QueueHitFeedback")
    body = body.replace("static void PumpGameThreadFeedback()", "void HitFeedbackPaintPump()")
    body = body.replace("static void ClearFeedbackQueuesOnMapBoundary()", "void HitFeedbackClearOnMapBoundary()")
    body = body.replace("static void PauseSamplingEdgePump()", "void HitFeedbackPauseSamplingEdgePump()")
    body = body.replace("static void OnBulletImpact(void* ev)", "void HitFeedbackOnBulletImpact(void* ev)")
    body = body.replace(
        "static void OnKillFeedback(void* ev, bool specialInfected)",
        "void HitFeedbackOnKill(void* ev, bool specialInfected)",
    )
    body = body.replace("static void BloodSplatPaint()", "void HitFeedbackBloodSplatPaint()")
    body = body.replace("static void ClearHitOverlay()", "void HitFeedbackClearOverlay()")
    body = body.replace("void PlayHitSound(const char* relativePath)", "void PlayHitSound(const char* relativePath)")
  # streak window cycles
    insert_cycle = r"""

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

"""
    if "HitFeedbackCycleStreakWindow" not in body:
        body += insert_cycle
    # Local state moved from bus
    state = r"""
static constexpr DWORD kOverlayClearMs = 240;
static constexpr DWORD kOverlayClearMsHit = 110;
static constexpr DWORD kOverlayClearMsFx = 260;
static char g_overlaySequence[kDlcMaxOverlaySequence][96]{};
static int g_overlaySequenceCount = 0;
static int g_overlaySequenceIndex = 0;
static DWORD g_overlaySequenceStartAt = 0;
static DWORD g_overlaySequenceStepMs = 0;
static DWORD g_lastHitFeedbackAt = 0;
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

"""
    if "kOverlayClearMsHit" not in body:
        body = state + body
    # g_lastImpactPos still bus-owned for proxy — extern via runtime_externs, not duplicated
    return body


def ensure_vcxproj() -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    line = '    <ClCompile Include="core\\skeeto_hit_feedback.cpp" />'
    if line not in text:
        anchor = '    <ClCompile Include="core\\skeeto_hit_feedback_settings.cpp" />'
        text = text.replace(anchor, anchor + "\n" + line)
        VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def main() -> None:
    lines = RUNTIME.read_text(encoding="utf-8", errors="replace").splitlines(keepends=True)
    body = patch_hf_body(extract(lines, REMOVE_RANGES))
    new_runtime = patch_runtime("".join(remove_ranges(lines, REMOVE_RANGES)))
    HF.write_text(HF_PREAMBLE + body, encoding="utf-8", newline="\n")
    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")
    ensure_vcxproj()
    print("wave_f5_hit_feedback_extract: wrote", HF.relative_to(ROOT))


if __name__ == "__main__":
    main()