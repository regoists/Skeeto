"""Exercise production death routing through the boundary of the dissolve queue."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import block, compile_run, locate, require_block


PRELUDE = r"""
#include <cassert>
#include <cstdio>
#include <cstring>
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "bus/helpers/skeeto_memread.h"
bool g_optClientCorpseDissolve=true, g_optClientCorpseDissolveCi=true;
bool g_optClientNoCorpseSi=false, g_optClientNoCorpseCi=false;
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
    ResolvePlayerDeath(&player);
    assert(queued==1 && kind==1 && index==18 && uid==119);
    playerId=120; ResolvePlayerDeath(&player); // same slot now belongs to somebody else
    playerId=119; pawn="Charger"; ResolvePlayerDeath(&player);
    pawn="CTerrorPlayer"; player.name="Survivor"; ResolvePlayerDeath(&player);
    player.name="Hunter"; player.attacker=3; ResolvePlayerDeath(&player); // not a user ID
    player.attacker=119;player.attackerentid=3; ResolvePlayerDeath(&player);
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
    ResolvePlayerDeath(&common);
    assert(queued==4 && kind==2 && index==101 && !uid);
    common.x=900; ResolvePlayerDeath(&common);
    common.x=common.y=common.z=0; ResolvePlayerDeath(&common);
    common.x=100;common.y=120;common.z=80;
    common.entityid=102; ResolvePlayerDeath(&common);
    common.entityid=18; ResolvePlayerDeath(&common);
    common.entityid=103; ResolvePlayerDeath(&common);
    common.entityid=101;common.userid=119; ResolvePlayerDeath(&common);
    common.userid=0;common.attacker=119; ResolvePlayerDeath(&common);
    assert(queued==4 && !clears);
    Event witch{"Witch",119,0,102}; WitchDeath(&witch);
    assert(queued==5 && kind==3 && index==102 && !uid);
    witch.entityid=101; WitchDeath(&witch);
    witch.entityid=0; WitchDeath(&witch);
    assert(queued==5 && !clears);
    common.attacker=109;player.attacker=109;witch.entityid=102;
    g_optClientCorpseDissolveCi=false;
    ResolvePlayerDeath(&common);WitchDeath(&witch);
    g_optClientCorpseDissolve=false;g_optClientCorpseDissolveCi=true;
    ResolvePlayerDeath(&player);ClientUxOnZombieDeath(&zombie);
    g_optClientCorpseDissolveCi=false;
    const int reads=classReads;
    ResolvePlayerDeath(&common);ResolvePlayerDeath(&player);WitchDeath(&witch);ClientUxOnZombieDeath(&zombie);
    assert(classReads==reads && queued==5 && !clears);
    g_optClientNoCorpseCi=g_optClientCorpseDissolveCi=true;
    ResolvePlayerDeath(&common);WitchDeath(&witch);
    ClientUxOnZombieDeath(&common);
    assert(clears==3 && pulses==3 && queued==5);
    common.attacker=119; // team kills also clean up
    ResolvePlayerDeath(&common);
    common.x=800; ResolvePlayerDeath(&common); // unrelated entity
    assert(clears==4 && pulses==4 && queued==5);
    g_optClientNoCorpseSi=true;
    player.name="Hunter"; player.attacker=119; pawn="CTerrorPlayer";
    ResolvePlayerDeath(&player);
    zombie.infected_id=3; ClientUxOnZombieDeath(&zombie);
    assert(clears==4 && pulses==6 && queued==5); // no player was hidden
    puts("PASS: local kill attribution, exact CI anchor, Witch identity, SI user/slot checks and off gates");
}
"""


def main():
    events = locate("skeeto_game_events.cpp")
    player = require_block(locate("skeeto_player_death.cpp"), r"^static void ResolvePlayerDeath\(")
    dispatch = require_block(events, r"^void GameEventsHandle\(")
    witch = block(dispatch, r'else if \(!strcmp\(n, "witch_killed"\)\) \{')
    common = locate("skeeto_corpse_common.cpp")
    common_src = common.read_text(encoding="utf-8-sig")
    entity = locate("skeeto_entity.cpp")
    corpse = locate("skeeto_no_corpse.cpp")
    dissolve = locate("skeeto_corpse_dissolve.cpp")
    source = PRELUDE + "\n".join((
        require_block(dissolve, r"^bool DissSiWanted\("),
        require_block(dissolve, r"^bool DissCiWanted\("),
        require_block(dissolve, r"^bool DissAnyWanted\("),
        common_src[common_src.index("static constexpr int kNoCorpsePlayerSlotMax"):common_src.index("bool ClientUxIsPlayerSlot(")],
        require_block(common, r"^bool ClientUxIsPlayerSlot\("),
        require_block(common, r"^bool ClientUxIsPlayerPawnClass\("),
        require_block(entity, r"^bool IsWitchClass\(const char\* name\) \{"),
        require_block(entity, r"^bool IsCommonInfectedClass\(const char\* name\) \{"),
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
