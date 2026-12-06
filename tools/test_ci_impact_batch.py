"""Exercise the production remote impact batch without loading Source."""
from pathlib import Path
import tempfile

from skeeto_test_harness import block, compile_run, locate


BOUNDARIES = r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstring>

static CRITICAL_SECTION g_fxHpCs;
static void FxHpCsEnsure() {}
static std::atomic_bool g_run{true}, g_hitDetectArmed{true};
static std::atomic<unsigned> g_feedbackQueueEpoch{0};
static DWORD fakeNow=100, g_suppressCommonHitUntil=0;
static constexpr DWORD kCiTraceMinIntervalMs=40, kHeadImpactMatchMs=80;
#define GetTickCount() fakeNow
static bool host=false, enabled=true, wantHit=true, wantDamage=false;
static bool ListenIsHost(){return host;}
static bool SkeetoFeaturesOn(){return enabled;}
static bool HitModeCiAllowed(){return wantHit;}
static bool DissCiWanted(){return false;}
static bool DamageKillHudNeedsCommonImpact(){return wantDamage;}
"""

TRACE = r"""
enum class CiTraceOutcome { Miss, Matched, Feedback };
static int traces=0, hits=0, matchAt=0, lastPoint=0;
static CiTraceOutcome TryCiHitTrace(const CiImpact& item,bool&,bool sameBatch){
    if(!sameBatch)g_lastCiTraceAt=fakeNow;
    ++traces;
    lastPoint=int(item.point[0]);
    return lastPoint==matchAt?CiTraceOutcome::Feedback:CiTraceOutcome::Miss;
}
static void QueueHitFeedback(bool,const float* point){
    ++hits;
    assert(host ? point==nullptr : point && point[0]==matchAt);
}
"""

CASES = r"""
static void Add(float x, DWORD at){
    float point[3]{x,1,1};
    EnterCriticalSection(&g_fxHpCs);
    QueueCiImpactLocked(point,at,!host);
    LeaveCriticalSection(&g_fxHpCs);
}
int main(){
    InitializeCriticalSection(&g_fxHpCs);

    matchAt=3;
    for(int n=1;n<=8;++n)Add(float(n),fakeNow);
    assert(g_ciImpactCount==4);
    RunDeferredCiTrace();
    assert(traces==3 && hits==1 && !g_pendingCiImpactScan); // Miss, miss, hit; no duplicate.

    fakeNow+=15; matchAt=0;
    for(int n=1;n<=8;++n)Add(float(n),fakeNow);
    RunDeferredCiTrace();
    assert(traces==3 && g_pendingCiImpactScan);
    fakeNow+=25;
    RunDeferredCiTrace();
    assert(traces==7 && hits==1 && !g_pendingCiImpactScan); // Hard batch budget.

    Add(1,fakeNow);
    fakeNow+=81;
    RunDeferredCiTrace();
    assert(traces==7 && !g_pendingCiImpactScan); // Old coordinates do not replay.

    Add(1,fakeNow-81); Add(2,fakeNow);
    matchAt=2;
    RunDeferredCiTrace();
    assert(traces==8 && hits==2 && lastPoint==2); // Skip stale, use fresh.

    Add(1,fakeNow);
    HitFeedbackClearDeferredCiImpacts();
    assert(!g_pendingCiImpactScan && !g_ciImpactCount);
    fakeNow+=40;
    Add(2,fakeNow);
    enabled=false;
    RunDeferredCiTrace();
    assert(traces==8 && !g_pendingCiImpactScan);

    enabled=true; host=true; matchAt=2;
    Add(1,fakeNow); Add(2,fakeNow);
    RunDeferredCiTrace();
    assert(traces==9 && hits==2 && lastPoint==1); // Listen host keeps one candidate.

    DeleteCriticalSection(&g_fxHpCs);
}
"""


if __name__ == "__main__":
    source = locate("skeeto_hit_feedback.cpp").read_text(encoding="utf-8-sig")
    state = source[source.index("static std::atomic_bool g_pendingCiImpactScan"):
                   source.index("static float g_pendingCiFeedbackPoint")]
    helpers = "\n".join(block(source, rx) for rx in (
        r"^static void ClearCiImpactsLocked\(",
        r"^void HitFeedbackClearDeferredCiImpacts\(",
        r"^static void QueueCiImpactLocked\(",
    ))
    pump = block(source, r"^static void RunDeferredCiTrace\(")
    with tempfile.TemporaryDirectory(prefix="skeeto-ci-impact-batch-") as temp:
        compile_run(BOUNDARIES + state + helpers + TRACE + pump + CASES, Path(temp))
    print("PASS remote CI sampling: fallback, cap, throttle, expiry, reset, disable and unchanged host limit")
