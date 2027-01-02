"""Production regression for Jockey ground clearance, ride exclusion, and death-time reuse."""
import _fixture_paths
from pathlib import Path
import tempfile

from skeeto_core_paths import locate
from test_support.harness import block
from test_support.harness import compile_run


PRELUDE = r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstring>
#include "shared/skeeto_trace_types.h"

struct Pawn { int team=3, zombieClass=5, flags=0, victim=0; unsigned char life=0; float feet[3]={0,0,0}; };
static Pawn pawn;
static int g_offTeam=offsetof(Pawn,team), g_offZombieClass=offsetof(Pawn,zombieClass);
static int g_offFlags=offsetof(Pawn,flags), g_offLifeState=offsetof(Pawn,life), g_offOrigin=offsetof(Pawn,feet);
static int g_offJockeyVictim=offsetof(Pawn,victim);
static bool g_optParry=false, g_optParrySkeet=true, g_optParryMeleeSkeet=false;
static std::atomic_bool g_paintInGame{true};
static bool tracking=true, canTrace=true, embedded=false, dormant=false;
static int calls=0, userid=101;
static float floorZ=0.f, edgeZ=0.f;
static DWORD clockMs=1000;
#define GetTickCount() clockMs
namespace skmem {
constexpr int kEntFieldMaxOff=0x4000;
bool Copy(void* to, const void* from, size_t n){memcpy(to,from,n);return true;}
}
struct PlayerInfo {int userid;};
static bool EngPlayerInfo(int slot, PlayerInfo* p){assert(slot==2); p->userid=userid; return true;}
static void* EntGet(int slot){return slot==2?&pawn:nullptr;}
static bool EntNetDormant(int slot){assert(slot==2);return dormant;}
static int EntIndexFromHandle(int h){return h;}
static bool SkeetoFeaturesOn(){return true;}
static bool AttackAirborneTrackingWanted(){return tracking;}
static DWORD g_localAirHitAt[65]{};
static DWORD g_chargerChargeUntil[65]{};
static bool AttackChargerTrackingWanted(){return tracking;}
static int EngPlayerForUserID(int uid){return uid == userid ? 2 : 0;}
struct Event { int user, attacker; };
static int EvInt(void* ev,const char* key) {
    const auto& e=*static_cast<Event*>(ev);
    return !strcmp(key,"userid") ? e.user : e.attacker;
}
static bool EngTraceLine(const float* a,const float* b,unsigned mask,void* skip,TraceResultPod* out){
    assert(a[0]==b[0] && a[1]==b[1] && a[2]>b[2] && skip==&pawn && (mask & kContentsMoveable));
    ++calls;
    const float z=a[0]>0 ? edgeZ : floorZ;
    out->fraction=z>b[2] && z<=a[2] ? (a[2]-z)/(a[2]-b[2]) : 1.f;
    out->startsolid=embedded;
    return canTrace;
}
"""

CASES = r"""
int main() {
    auto sample=[](float z){ pawn.feet[2]=z; clockMs+=25; AttackSampleJockeyHeight(); };
    sample(3); assert(!AttackJockeyHighEnough(2,userid));
    sample(14); assert(!AttackJockeyHighEnough(2,userid));
    sample(15); assert(AttackJockeyHighEnough(2,userid));
    sample(36); assert(AttackJockeyHighEnough(2,userid));
    assert(!AttackJockeyHighEnough(2,userid+1));
    pawn.feet[2]=14; pawn.life=1; assert(!AttackJockeyHighEnough(2,userid));
    pawn.feet[2]=33; assert(AttackJockeyHighEnough(2,userid));
    clockMs+=61; assert(!AttackJockeyHighEnough(2,userid));
    pawn.life=0; sample(36); pawn.flags=1; assert(!AttackJockeyHighEnough(2,userid));
    pawn.flags=0; edgeZ=22; sample(36); assert(!AttackJockeyHighEnough(2,userid));
    edgeZ=0; embedded=true; sample(36); assert(!AttackJockeyHighEnough(2,userid));
    embedded=false; canTrace=false; sample(36); assert(!AttackJockeyHighEnough(2,userid));
    canTrace=true; sample(99); assert(AttackJockeyHighEnough(2,userid));
    // Ride latch: attached jockeys are airborne but never count as skeets, even after
    // m_jockeyVictim clears on death before the kill consumer reads the sample.
    pawn.victim=3; sample(99); assert(!AttackJockeyHighEnough(2,userid));
    pawn.victim=0; assert(!AttackJockeyHighEnough(2,userid));
    clockMs+=201; assert(!AttackJockeyHighEnough(2,userid));
    sample(99); assert(AttackJockeyHighEnough(2,userid));
    pawn.victim=3; assert(!AttackJockeyHighEnough(2,userid));
    pawn.victim=0;
    AttackClearJockeyHeight(2); assert(!AttackJockeyHighEnough(2,userid));
    pawn.zombieClass=3; calls=0; sample(70); assert(!calls && !AttackJockeyHighEnough(2,userid));
    pawn.zombieClass=5; tracking=false; sample(70); assert(!calls);
    g_optParry=true; sample(70); assert(calls==5 && AttackJockeyHighEnough(2,userid));
    Event event{userid,0};
    AttackOnChargerCharge(&event,true);
    assert(!AttackWasCharging(2) && AttackChargeWindow(2));
    tracking=true;
    clockMs+=8000; assert(AttackWasCharging(2));
    ++clockMs; assert(!AttackWasCharging(2));
    event={0,2}; // Raw slot fallback when a server omits the userid.
    AttackOnChargerCharge(&event,false);
    clockMs+=450; assert(AttackWasCharging(2));
    ++clockMs; assert(!AttackWasCharging(2));
    AttackOnChargerCharge(&event,true); g_localAirHitAt[2]=clockMs;
    AttackClearUnusedTrackers(); assert(AttackChargeWindow(2) && g_localAirHitAt[2]);
    tracking=false;
    AttackClearUnusedTrackers(); assert(!AttackChargeWindow(2) && !g_localAirHitAt[2]);
    tracking=true; sample(70);
    AttackOnChargerCharge(&event,true); g_localAirHitAt[2]=clockMs;
    AttackClearMovement();
    assert(!AttackChargeWindow(2) && !g_localAirHitAt[2] && !AttackJockeyHighEnough(2,userid));
}
"""

if __name__ == "__main__":
    source = locate("skeeto_attack_attribution.cpp").read_text(encoding="utf-8-sig")
    resolver = locate("skeeto_event_player.cpp").read_text(encoding="utf-8-sig")
    state = block(resolver, r"^int EventPlayerSlot\(") + "\n" + source[source.index("struct JockeyHeightSample"):source.index("void AttackClearMovement()")]
    body = "\n".join(block(source, pattern) for pattern in (
        r"^static void AttackClearAirborneHits\(",
        r"^void AttackClearMovement\(",
        r"^void AttackClearUnusedTrackers\(",
        r"^void AttackOnChargerCharge\(",
        r"^bool AttackChargeWindow\(",
        r"^bool AttackWasCharging\(",
        r"^static bool JockeyIsRidingSurvivor\(",
        r"^static bool JockeyFootprintClearsGround\(",
        r"^void AttackSampleJockeyHeight\(",
        r"^bool AttackJockeyHighEnough\(",
    ))
    killfeed = locate("skeeto_killfeed_mod.cpp").read_text(encoding="utf-8-sig")
    gold = block(killfeed, r"^void KillFeedOnGoldEvent\(").split('"jockey_headshot"', 1)[1]
    assert gold.index("AttackJockeyHighEnough(") < gold.index("KillFeedMarkJockeyHead(")
    with tempfile.TemporaryDirectory(prefix="skeeto-jockey-height-") as temp:
        compile_run(PRELUDE + state + body + CASES, Path(temp))
    print("PASS Jockey airshot: 15u threshold, ride exclusion, ledges, landings, failed traces, expiry, charge fallback and boundary reset")
