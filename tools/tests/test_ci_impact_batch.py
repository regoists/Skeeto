"""Exercise the production remote impact batch without loading Source."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import block, compile_run, locate


BOUNDARIES = r"""
#include <Windows.h>
#include <atomic>
#include <optional>
#include <cassert>
#include <cstring>

static CRITICAL_SECTION g_fxHpCs;
static std::atomic_bool g_run{true}, g_hitDetectArmed{true};
static std::atomic<unsigned> g_feedbackQueueEpoch{0};
static DWORD fakeNow=100;
static constexpr DWORD kCiTraceMinIntervalMs=40, kHeadImpactMatchMs=80;
#define GetTickCount() fakeNow
static bool host=false, enabled=true, wantHit=true, wantDamage=false, wantCf=false;
static bool ListenIsHost(){return host;}
static bool SkeetoFeaturesOn(){return enabled;}
static bool CfXhairWanted(){return wantCf;}
static bool HitModeCiAllowed(){return wantHit;}
static bool DamageKillHudNeedsCommonImpact(){return wantDamage;}
"""

TRACE = r"""
enum class CiTraceOutcome { Miss, Matched, Feedback };
static int traces=0, hits=0, matchAt=0, lastPoint=0, cfHits=0;
static void CfXhairNoteHit(){if(wantCf)++cfHits;}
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

    host=false; wantCf=true; wantHit=false; matchAt=3; fakeNow+=40;
    Add(2,fakeNow); Add(3,fakeNow);
    RunDeferredCiTrace();
    assert(hits==2 && cfHits==1); // Does not play legacy feedback when only CF is on.

    // Identical impact events from the same tick should not cost a second trace.
    fakeNow+=40;
    const int before=traces;
    matchAt=3;
    Add(2,fakeNow); Add(2,fakeNow); Add(2,fakeNow); Add(3,fakeNow);
    assert(g_ciImpactCount==2);
    RunDeferredCiTrace();
    assert(traces==before+2 && lastPoint==3 && cfHits==2);

    DeleteCriticalSection(&g_fxHpCs);
}
"""


CF_BOUNDARIES = r"""
#include "test_support/hud_visibility.h"
static bool g_optClientInfectedHp=false, g_optClientDmgNum=false;
static bool g_haveImpactPos=false, g_optHitHead=false;
static std::atomic<DWORD> g_lastLocalGunImpactAt{0};
static DWORD g_headTraceImpactAt=0;
static float g_lastImpactPos[3]{};
static int g_localUserId=7, eventUserId=7, g_headTraceEntity=0;
static bool CheckpointObserveWitch(int){assert(false);return false;}
static int g_offCheckpointDamageToWitch=-1, g_commonHitLogLeft=0;
static constexpr int g_offTeam=1, g_offZombieClass=2;
static int cfHits=0, oldFeedback=0;
static bool NeedGunHitAttribution(){return wantCf || wantHit;}
static void RefreshLocalUserId(){}
static int EvInt(void*,const char*){return eventUserId;}
static float EvFloat(void* e,const char* k){return static_cast<float*>(e)[*k-'x'];}
struct TraceResultPod {void* ent; int hitgroup;};
static int TraceLocalBulletImpact(const float* p,TraceResultPod& t,bool sameBatch){
    static int targets[]{0,76,6,7,8};
    if(!sameBatch)g_lastCiTraceAt=fakeNow;
    const int i=int(p[0]); t={&targets[i],2}; return targets[i];
}
static const char* EntNetClassName(int i){return i==76?"Infected":"TerrorPlayer";}
static bool IsCommonInfectedClass(const char* n){return !strcmp(n,"Infected");}
static bool IsWitchClass(const char*){return false;}
static bool EntRead(void* e,int offset,int* out){
    const int ent=*static_cast<int*>(e);
    *out=offset==g_offTeam ? (ent==6 || ent==8 ? 3 : 2) : (ent==6 ? 4 : 0);
    return true;
}
enum class ListenDamageSource {Common, Special, Witch, Tank};
static bool ListenDamageSourceAvailable(ListenDamageSource){return false;}
static void DamageKillHudOnSpecialHeadImpact(int){}
static void DamageKillHudOnCommonImpact(int,const float*,bool){}
static void Log(const char*,...){}
static void CfXhairNoteHit(){if(wantCf)++cfHits;}
static void QueueHitFeedback(bool,const float*){++oldFeedback;}
"""

CF_CASES = r"""
int main(){
    InitializeCriticalSection(&g_fxHpCs);
    wantHit=false; wantCf=true;
    float impact[3]={1,1,1};
    HitFeedbackOnBulletImpact(impact); assert(g_pendingCiImpactScan);
    RunDeferredCiTrace(); assert(cfHits==1 && oldFeedback==0);
    for(int target=2;target<=4;++target){
        fakeNow+=40; impact[0]=float(target);
        HitFeedbackOnBulletImpact(impact); RunDeferredCiTrace();
    }
    assert(cfHits==2 && oldFeedback==0); // CI and SI, neither survivor nor non-infected entity.
    fakeNow+=40; eventUserId=8;
    HitFeedbackOnBulletImpact(impact); assert(!g_pendingCiImpactScan);
    eventUserId=7; wantCf=false; wantHit=true; impact[0]=1.f;
    HitFeedbackOnBulletImpact(impact); RunDeferredCiTrace();
    assert(cfHits==2 && oldFeedback==1);
    fakeNow=0xfffffff0u; g_hitSuppressionStartedAt=fakeNow;
    HitFeedbackOnBulletImpact(impact); assert(!g_pendingCiImpactScan);
    fakeNow+=400; HitFeedbackOnBulletImpact(impact);
    RunDeferredCiTrace(); assert(oldFeedback==2);
    DeleteCriticalSection(&g_fxHpCs);
}
"""


if __name__ == "__main__":
    source = locate("skeeto_hit_feedback.cpp").read_text(encoding="utf-8-sig")
    state = source[source.index("static std::optional<DWORD> g_pendingCommonHitAt;"):
                   source.index("static float g_pendingCiFeedbackPoint")]
    helpers = "\n".join(block(source, rx) for rx in (
        r"^static void ClearCiImpactsLocked\(",
        r"^static void HitFeedbackClearDeferredCiImpacts\(",
        r"^static void QueueCiImpactLocked\(",
    ))
    pump = block(source, r"^static void RunDeferredCiTrace\(")
    with tempfile.TemporaryDirectory(prefix="skeeto-ci-impact-batch-") as temp:
        compile_run(BOUNDARIES + state + helpers + TRACE + pump + CASES, Path(temp))
    with tempfile.TemporaryDirectory(prefix="skeeto-ci-impact-feedback-") as temp:
        trace = "enum class CiTraceOutcome { Miss, Matched, Feedback };\n" + block(
            source, r"^static CiTraceOutcome TryCiHitTrace\(")
        impact = block(source, r"^void HitFeedbackOnBulletImpact\(")
        compile_run(BOUNDARIES + state + helpers + CF_BOUNDARIES + trace + pump + impact + CF_CASES, Path(temp))
    print("PASS CI sampling and standalone CF hit attribution for common and special infected")
