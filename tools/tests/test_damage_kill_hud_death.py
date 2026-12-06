"""Production regression: 3D kill counts outlive client entities and popup limits."""
import _fixture_paths
from pathlib import Path
import tempfile

from skeeto_core_paths import locate
from test_support.harness import block
from test_support.harness import compile_run


BOUNDARIES = r"""
#include <Windows.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include "clientux/combat/skeeto_damage_kill_hud.h"

DamageKillHudSettings g_damageKillHud{};
static bool g_optPauseSampling=false;
static int local=3;
static DWORD now=1000;
#define GetTickCount() now
static int EngLocal(){return local;}
struct Event { int infected, victim, attacker; bool headshot; };
static int EvInt(void* ev,const char* key,int fallback){
    const auto& x=*static_cast<Event*>(ev);
    if(!strcmp(key,"infected_id"))return x.infected<0?fallback:x.infected;
    if(!strcmp(key,"victim"))return x.victim;
    if(!strcmp(key,"attacker"))return x.attacker;
    return fallback;
}
static bool EvBool(void* ev,const char*){return static_cast<Event*>(ev)->headshot;}
static void* EntGet(int){return nullptr;} // Dead entities can be absent on the client.
static const char* EntNetClassName(int){assert(false);return nullptr;}
static bool IsCommonInfectedClass(const char*){return false;}
static bool IsWitchClass(const char*){return false;}
static int g_offOriginCommon=1,g_offOrigin=2;
static bool EntReadBlock(void*,int,void*,size_t){return false;}
static bool LocalEyePos(float* p){ p[0]=10;p[1]=20;p[2]=30;return true; }
static void EngGetViewAngles(float*){}
static void AngleVectors(float,float,float* f){f[0]=1;}
static int EstimateCommonDamage(bool headshot){return headshot?50:30;}
"""

CASES = r"""
int main(){
    g_damageKillHud.enabled=true;
    g_damageKillHud.counterMode=DamageKillCounterMode::ChapterWipe;
    Event e{0,330,3,true};
    for(int type : {7,8,2,-1}){
        e.infected=type;OnZombieDeathHud(&e);
    }
    e.infected=0;e.attacker=13;OnZombieDeathHud(&e);
    e.attacker=0;OnZombieDeathHud(&e);
    e.attacker=3;e.victim=0;OnZombieDeathHud(&e);
    e.victim=2048;OnZombieDeathHud(&e);
    e.victim=330;
    assert(g_inboxCount==0&&g_sessionKills[0]==0);
    g_damageKillHud.enabled=false;
    OnZombieDeathHud(&e);
    assert(g_inboxCount==0);
    g_damageKillHud.enabled=true;
    OnZombieDeathHud(&e);
    now+=30;
    OnZombieDeathHud(&e); // Server recycles same entity index, both events count.
    assert(g_inboxCount==2&&g_sessionKills[0]==2&&g_inbox[0].headshot);
    for(unsigned i=0;i<g_inboxCount;++i)ApplyKill(g_inbox[i],now);
    assert(g_paint.combo[0].count==2);
    const auto& skull=g_paint.pops[g_paint.count-1];
    assert(skull.kind==PopKind::Combo&&skull.value==2&&skull.point[0]==165.f);

    auto before=g_inboxCount;
    DamageKillHudOnKill(DamageKillTier::Boss,700,nullptr,false);
    DamageKillHudOnKill(DamageKillTier::Boss,700,nullptr,false);
    assert(g_inboxCount==before+2&&g_sessionKills[2]==1); // Tank duplicates remain deduped.

    Kill deaths[kMaxPops];
    g_damageKillHud.counterMode=DamageKillCounterMode::Campaign;
    assert(DrainKills(deaths)==before+2 && g_paint.eventKills[0]==2 && g_paint.eventKills[2]==1);
    DamageKillHudReset();
    for(int i=0;i<40;++i) OnZombieDeathHud(&e); // Includes repeated entity indices.
    now+=351;
    const auto drained=DrainKills(deaths);
    assert(drained==kMaxPops);
    for(unsigned i=0;i<drained;++i) ApplyKill(deaths[i],now);
    assert(g_paint.count==0 && g_paint.eventKills[0]==40 && g_sessionKills[0]==2);
    assert(DrainKills(deaths)==0 && g_paint.eventKills[0]==40); // Snapshot, not an increment.

    DamageKillHudOnKill(DamageKillTier::Boss,700,nullptr,false);
    DamageKillHudOnKill(DamageKillTier::Boss,700,nullptr,false);
    assert(DrainKills(deaths)==2 && g_paint.eventKills[2]==1);
    OnZombieDeathHud(&e);
    DamageKillHudReset();
    OnZombieDeathHud(&e);
    assert(DrainKills(deaths)==1 && g_paint.eventKills[0]==1 && g_paint.eventKills[2]==0);
}
"""

if __name__ == "__main__":
    events = locate("skeeto_game_events.cpp").read_text(encoding="utf-8")
    corpse = locate("skeeto_no_corpse.cpp").read_text(encoding="utf-8")
    hud = locate("skeeto_damage_kill_hud.cpp").read_text(encoding="utf-8")
    dispatch = block(events, r"^void GameEventsHandle\(")
    death_branch = dispatch.split('!strcmp(n, "zombie_death")', 1)[1].split("else if", 1)[0]
    assert death_branch.count("OnZombieDeathHud(ev)") == 1
    assert "DamageKillHudOnKill" not in block(corpse, r"^void ClientUxOnZombieDeath\(")
    state = hud[hud.index("constexpr int kPositionUnits"):hud.index("void SyncPaintGeneration(")]
    implementation = "\n".join(
        block(hud, rx) for rx in (
            r"^bool DamageKillHudWanted\(", r"^bool HasPoint\(", r"^void Push\(",
            r"^void SetRing\(", r"^bool ReadKillPoint\(", r"^void ApplyKill\(",
            r"^void SyncPaintGeneration\(", r"^unsigned DrainKills\(",
            r"^void DamageKillHudReset\(", r"^void DamageKillHudOnKill\(",
        )
    )
    event = block(events, r"^static void OnZombieDeathHud\(")
    with tempfile.TemporaryDirectory(prefix="skeeto-remote-kill-hud-") as temp:
        compile_run("#include <atomic>\n#include <initializer_list>\n" + BOUNDARIES
                    + state + implementation + "\n" + event + "\n" + CASES, Path(temp))
    print("PASS 3D kills: absent entities, index reuse, boss dedup, campaign queue overflow, expiry, and reset")
