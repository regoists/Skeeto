"""Exercise production death routing through the boundary of the dissolve queue."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import block, compile_run, locate, require_block


PRELUDE = r"""
#include <cassert>
#include <cstdio>
#include <cstring>
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "bus/helpers/skeeto_memread.h"
bool g_optClientCorpseDissolve=true, g_optClientCorpseDissolveCi=true;
static bool g_optClientNoCorpseSi=false, g_optClientNoCorpseCi=false;
static int queued, kind, index, uid, clears, classReads;
void DissEnqueue(int k,int id,int user){
    ++queued; kind=k; index=id; uid=user;
}
static void ClientUxTrackCorpse(int i,bool si){assert(!si && (i==101 || i==102)); ++clears;}
static int pulses;
static void ClientUxArmRagdollPulse(){++pulses;}
static void ClientUxArmNoCorpseDestroy(){}
struct Event {
    const char* name;
    int attacker, userid, entityid, attackerentid=0, infected_id=-1;
    float x=100, y=120, z=80;
};
static int EvInt(void* data,const char* key,int fallback=0){
    Event& e=*static_cast<Event*>(data);
    if(!strcmp(key,"attacker"))return e.attacker;
    if(!strcmp(key,"attackerentid"))return e.attackerentid;
    if(!strcmp(key,"userid"))return e.userid;
    if(!strcmp(key,"victim") || !strcmp(key,"entityid") || !strcmp(key,"witchid"))return e.entityid;
    if(!strcmp(key,"infected_id"))return e.infected_id;
    return fallback;
}
static float EvFloat(void* data,const char* key){
    Event& e=*static_cast<Event*>(data);
    return !strcmp(key,"victim_x")?e.x:!strcmp(key,"victim_y")?e.y:e.z;
}
static const char* EvStr(void* data,const char*){return static_cast<Event*>(data)->name;}
static int g_deathLogLeft=0, g_localUserId=109, playerId=119, g_offOriginCommon=0;
static void RefreshLocalUserId(){}
static int EngLocal(){return 3;}
static int EngPlayerForUserID(int id){return id==109?3:id==119?18:-1;}
struct PlayerInfo {int userid;};
static bool EngPlayerInfo(int i,PlayerInfo* p){p->userid=playerId;return i==18;}
static const char* pawn="CTerrorPlayer";
static const char* EntNetClassName(int i){
    ++classReads;
    return i==18?pawn:i==101?"Infected":i==102?"Witch":nullptr;
}
static float origin[3]{100,120,80};
static void* EntGet(int i){return i==101?origin:nullptr;}
#define Log(...) ((void)0)
"""


CASES = r"""
int main(){
    Event player{"Hunter",109,119,0};
    OnDeath(&player);
    assert(queued==1 && kind==1 && index==18 && uid==119);
    playerId=120; OnDeath(&player); // same slot now belongs to somebody else
    playerId=119; pawn="Charger"; OnDeath(&player);
    pawn="CTerrorPlayer"; player.name="Survivor"; OnDeath(&player);
    player.name="Hunter"; player.attacker=3; OnDeath(&player); // not a user ID
    player.attacker=119;player.attackerentid=3; OnDeath(&player);
    assert(queued==1);
    Event zombie{"",3,0,18,0,3};
    ClientUxOnZombieDeath(&zombie);
    assert(queued==2 && kind==1 && index==18 && uid==119);
    zombie.infected_id=7; ClientUxOnZombieDeath(&zombie);
    zombie.infected_id=8; zombie.attacker=109; ClientUxOnZombieDeath(&zombie);
    assert(queued==2);
    pawn="Tank"; zombie.attacker=3; zombie.infected_id=-1;
    ClientUxOnZombieDeath(&zombie);
    assert(queued==3 && index==18 && uid==119);
    Event common{"Infected",109,0,101};
    common.z=116; // Death event reports WorldSpaceCenter, client origin is on the floor.
    OnDeath(&common);
    assert(queued==4 && kind==2 && index==101 && !uid);
    common.x=900; OnDeath(&common);
    common.x=common.y=common.z=0; OnDeath(&common);
    common.x=100;common.y=120;common.z=80;
    common.entityid=102; OnDeath(&common);
    common.entityid=18; OnDeath(&common);
    common.entityid=103; OnDeath(&common);
    common.entityid=101;common.userid=119; OnDeath(&common);
    common.userid=0;common.attacker=119; OnDeath(&common);
    assert(queued==4 && !clears);
    Event witch{"Witch",119,0,102}; WitchDeath(&witch);
    assert(queued==5 && kind==3 && index==102 && !uid);
    witch.entityid=101; WitchDeath(&witch);
    witch.entityid=0; WitchDeath(&witch);
    assert(queued==5 && !clears);
    common.attacker=109;player.attacker=109;witch.entityid=102;
    g_optClientCorpseDissolveCi=false;
    OnDeath(&common);WitchDeath(&witch);
    g_optClientCorpseDissolve=false;g_optClientCorpseDissolveCi=true;
    OnDeath(&player);ClientUxOnZombieDeath(&zombie);
    g_optClientCorpseDissolveCi=false;
    const int reads=classReads;
    OnDeath(&common);OnDeath(&player);WitchDeath(&witch);ClientUxOnZombieDeath(&zombie);
    assert(classReads==reads && queued==5 && !clears);
    g_optClientNoCorpseCi=g_optClientCorpseDissolveCi=true;
    OnDeath(&common);WitchDeath(&witch);
    ClientUxOnZombieDeath(&common);
    assert(clears==3 && pulses==3 && queued==5);
    common.attacker=119; // team kills also clean up
    OnDeath(&common);
    common.x=800; OnDeath(&common); // unrelated entity
    assert(clears==4 && pulses==4 && queued==5);
    g_optClientNoCorpseSi=true;
    player.name="Hunter"; player.attacker=119; pawn="CTerrorPlayer";
    OnDeath(&player);
    zombie.infected_id=3; ClientUxOnZombieDeath(&zombie);
    assert(clears==4 && pulses==6 && queued==5); // no player was hidden
    puts("PASS: local kill attribution, exact CI anchor, Witch identity, SI user/slot checks and off gates");
}
"""


def main():
    events = locate("skeeto_game_events.cpp")
    player = require_block(events, r"^static void OnDeath\(")
    dispatch = require_block(events, r"^void GameEventsHandle\(")
    witch = block(dispatch, r'else if \(!strcmp\(n, "witch_killed"\)\) \{')
    common = locate("skeeto_corpse_common.cpp")
    common_src = common.read_text(encoding="utf-8-sig")
    runtime = locate("skeeto_client_runtime.cpp")
    corpse = locate("skeeto_no_corpse.cpp")
    dissolve = locate("skeeto_corpse_dissolve.cpp")
    source = PRELUDE + "\n".join((
        require_block(dissolve, r"^bool DissSiWanted\("),
        require_block(dissolve, r"^bool DissCiWanted\("),
        require_block(dissolve, r"^bool DissAnyWanted\("),
        common_src[common_src.index("static constexpr int kNoCorpsePlayerSlotMax"):common_src.index("bool ClientUxIsPlayerSlot(")],
        require_block(common, r"^bool ClientUxIsPlayerSlot\("),
        require_block(common, r"^bool ClientUxIsPlayerPawnClass\("),
        require_block(runtime, r"^bool IsWitchClass\(const char\* name\) \{"),
        require_block(runtime, r"^bool IsCommonInfectedClass\(const char\* name\) \{"),
        require_block(corpse, r"^static void ClearInfectedCorpse\("),
        require_block(corpse, r"^static bool CorpseSpecialName\("),
        require_block(corpse, r"^void ClientUxOnCorpsePlayerDeath\("),
        require_block(corpse, r"^void ClientUxOnCorpseWitchKilled\("),
        require_block(corpse, r"^void ClientUxOnZombieDeath\("),
        player[:player.index("WorldNoticeOnPinKill(ev);")] + "}",
        "void WitchDeath(void* ev) {" + witch[witch.index("{")+1:witch.index("ElimUndoCiForWitch(")] + "}",
    )) + CASES
    with TemporaryDirectory(prefix="skeeto-dissolve-events-") as tmp:
        compile_run(source, Path(tmp))


if __name__ == "__main__":
    main()
