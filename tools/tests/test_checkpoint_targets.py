"""Boss target selection across event delivery, listen hits and Paint boundaries."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import block, compile_run


SOURCE = r'''
#include <Windows.h>
#include "bus/helpers/skeeto_infected_players.h"
#include "test_support/guarded_entity.h"
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstring>
#include <string>
#include "clientux/combat/skeeto_damage_events.h"
#include "clientux/combat/skeeto_damage_events_queue.h"

static DWORD now=1000;
#define GetTickCount() (::now)
struct Pawn { int tankDamage,witchDamage,team,zc,life; float origin[3]; bool witch; };
static Pawn world[2048];
int g_offCheckpointDamageToTank=offsetof(Pawn,tankDamage), g_offCheckpointDamageToWitch=offsetof(Pawn,witchDamage);
int g_offTeam=offsetof(Pawn,team), g_offZombieClass=offsetof(Pawn,zc), g_offLifeState=offsetof(Pawn,life);
int g_offOrigin=offsetof(Pawn,origin), g_offOriginCommon=g_offOrigin, g_offLifeStateCommon=g_offLifeState;
int g_offMaxHealth=-1, g_offIsIncapacitated=-1;
void* g_entlist=world;
static bool g_engine=true, host=true, active=true;
static std::atomic_bool g_run{true};
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{1}, {-1}, {-1}, {-1}};
const PaintLocalPawn& g_paintPawn = testPawn;
static int entityReads, classReads, eyeReads, userLookups, healthReads, hostWitch;
static int boundarySlot;
static void* boundaryEntity;
void* EntGet(int i) {
    ++entityReads;
    assert(i>0 && i<2048);
    return boundarySlot == i ? boundaryEntity : &world[i];
}
bool EntReadable(void* e) { return e!=nullptr; }
void* EntNetworkable(int i) { return &world[i]; }
static int EngPlayerForUserID(int id) { ++userLookups; return id-100; }
const char* EntNetClassName(int id) { ++classReads; return world[id].witch ? "Witch" : "Other"; }
bool IsWitchClass(const char* name) { return !strcmp(name,"Witch"); }
bool IsCommonInfectedClass(const char* name) { return IsWitchClass(name); }
static bool aim;
static bool LocalEyePos(float* out) { ++eyeReads; out[2]=40; return aim; }
static void EngGetViewAngles(float*) { assert(aim); }
static void AngleVectors(float,float,float* out) { out[0]=1; }
static bool FeedbackLocalSurvivorActive() { return active; }
static bool EngInGame() { return true; }
static bool EngDrawingLoading() { return false; }
static bool SkeetoFeaturesOn() { return true; }
static bool ListenIsHost() { return host; }
static bool ListenReadWitchHealth(int id,int* hp,int* max) {
    ++healthReads; hostWitch=id; *hp=200; *max=1000; return true;
}
static bool g_optWitchHpHud=true;
static int WitchHpSumCheckpointDmg() { return 0; }
static int WitchHpMaxHp() { return 1000; }
static void WitchHpApplyPending() {}
#include "clientux/combat/skeeto_si_focus.h"
#include "clientux/combat/skeeto_si_health.h"
static int g_witchId[8];
static SiHealthBar s_hpBar;
static SiLocalHit s_localHit;
static std::atomic_uint g_hpLifeSpawn[65]{}, g_hpEntityGeneration[65]{};
static std::atomic_int g_hpLifeUid[65]{};
static std::atomic_bool g_hpLifeDead[65]{};
bool HitFeedbackTakeDetectionLog() { return false; }
static bool g_haveImpactPos, g_optClientDmgNum, g_optBossHitActiveOnly;
static float g_lastImpactPos[3];
static std::atomic<DWORD> g_lastLocalGunImpactAt;
static bool hit, exact, feedback, damageHud, localKill=true;
static int tankHit, witchHit, cfId, hudId, boardId, witchReads;
static bool HitModeSiAllowed() { return false; }
static bool HitModeCiAllowed() { return hit; }
static bool HitFeedbackBossActiveAttack(DWORD) { return true; }
static bool DamageKillHudNeedsSpecialDamage() { return false; }
static bool CfFeedbackWanted() { return feedback; }
static bool CfXhairWanted() { return false; }
static void CfXhairNoteHit() {}
static int CfFeedbackSiTarget(int id) { return id; }
static int CfFeedbackWitchTarget(int id) { return id; }
static std::string order;
static void CfFeedbackEnqueue(int kind,int id,int,int,int,int) { cfId=id; if(kind==2) order+=" cf"; }
bool ListenDamageSourceAvailable(ListenDamageSource) { return exact; }
static void ClientUxDmgOnSi(void*,int id,int,int=-1,int=-1) { tankHit=id; }
static float hitPos[3];
static void ClientUxDmgOnWitchEnt(int id,const float* pos,int,int=-1) { witchHit=id; memcpy(hitPos,pos,sizeof(hitPos)); }
static void HitFeedbackSiHit(float,float,float,int,int=-1) {}
static void HitFeedbackCi(const char*,bool,bool,bool,float,float,float) {}
static void Log(const char*,...) {}
struct Event { int witch=-1, entity=0, user=0; };
static int EvInt(void* raw,const char* key,int fallback=0) {
    auto& e=*static_cast<Event*>(raw);
    if(!strcmp(key,"userid")) return e.user;
    if(!strcmp(key,"entityid")) return e.entity;
    assert(!strcmp(key,"witchid")); ++witchReads; return e.witch==-1 ? fallback : e.witch;
}
static bool EvBool(void*,const char*) { return false; }
// CHECKPOINT
// HUD
static void checkHost(int expected) {
    const int reads=healthReads; hostWitch=0; WitchHpRefreshEstimate(now);
    assert(hostWitch==expected && healthReads==reads+(expected>0));
}

static bool g_optClientNoCorpseCi, g_optFinaleRescueHud;
static bool DissCiWanted() { return false; }
static bool IsLocalWitchKiller(void*) { return localKill; }
static bool DamageKillHudWanted() { return damageHud; }
static bool TankNoticeTankEnabled() { return false; }
static void TankSpawnNoticeTrigger() {}
static void FinaleRescueHudOnTankSpawn() {}
static void GameEventsLocalPlayOnWitchSpawn(void*) {}
static void WitchRageHudNoteSpawn(int) {}
static void WitchHpHudNoteSpawn(int) {}
static void SiHeadMarkNoteWitch(int) {}
static void WitchStartleOnEvent(void*) {}
static void ClientUxOnCorpseWitchKilled(int) {}
static void ElimUndoCiForWitch(int) { order+=" undo"; }
static void ElimCreditWitch(void*,bool) { order+=" credit"; }
enum class DamageKillTier { Boss };
static void DamageKillHudOnKill(DamageKillTier,int id,void*,bool,bool) { hudId=id; order+=" hud"; }
static void ScriptExtrasOnWitch(bool) {}
static void OnWitchKillFx(void*) {}
static void WorldNoticeOnWitchKilled(void*) {}
static void GameEventsLocalPlayOnWitchKilled(void*) {}
static void WitchHpHudNoteKilled() {}
static void KillFeedOnWitchKilled(void*) { order+=" feed"; }
static int atBoard;
static void BossDmgBoardOnWitchKilled(int id) { boardId=id; order+=" board"; checkHost(atBoard); }
static void dispatch(const char* n, Event event={}) {
    void* ev=&event;
    if(false) {}
    // EVENTS
}

struct PlayerInfo { int userid; };
static bool EngPlayerInfo(int,PlayerInfo*) { return false; }
static bool BossDmgBoardListenWanted() { return false; }
static void BossDmgBoardListenSpawn(bool,int) {}
static void BossDmgBoardListenDamage(bool,int,int,int,int) {}
static void MarkListenDamageSource(ListenDamageSource,unsigned) {}
static bool DamageKillHudOnCommonDamage(int,const float*,int,bool) { return false; }
static void HitFeedbackListenHit(bool,int,const float*) {}
// LISTEN

static bool g_optHitHead;
static int g_commonHitLogLeft, g_headTraceEntity;
static DWORD g_headTraceImpactAt;
static bool DamageKillHudNeedsCommonImpact() { return false; }
static void DamageKillHudOnSpecialHeadImpact(int) {}
static void DamageKillHudOnCommonImpact(int,const float*,bool) {}
struct TraceResultPod { void* ent; int hitgroup; };
struct CiImpact { float point[3]; DWORD at; };
static int TraceLocalBulletImpact(const float*,TraceResultPod&,bool) { return 102; }
// TRACE

#include "test_support/hud_visibility.h"
static DWORD g_overlayClearAt;
static void HitFeedbackRequestOverlayClear() { assert(false); }
static void HitFeedbackResetStyleStreaks() {}
static void DiscardFeedbackWork(bool) {}
static void ElimCkptResetSample() {}
static void DamageSourceHudClear() {}
static void FriendlyFireHudClear() {}
static void SiAggroHudClear() {}
static void WitchRageHudClear() {}
static void WitchHpHudClear() {}
static void BossDmgBoardClear() {}
static void IgniteHudClear() {}
static void TeamHudResetRuntimeState() {}
// BOUNDARIES

static void sample(int tank, int witch) {
    world[1].tankDamage+=tank; world[1].witchDamage+=witch;
    entityReads=classReads=eyeReads=0; tankHit=witchHit=-1;
    CheckpointDamagePaintPump();
}
static void PartialFields() {
    GuardedEntity memory;
    Pawn pawn{};
    pawn.team=3; pawn.zc=8; pawn.tankDamage=12; pawn.witchDamage=14;
    memcpy(memory.data, &pawn, sizeof(pawn));
    boundaryEntity=memory.data;
    memset(world, 0, sizeof(world));
    CheckpointDmgResetMap();
    float position[]={1,2,3};
    boundarySlot=2;
    for (int* field : {&g_offTeam, &g_offZombieClass, &g_offOrigin}) {
        const int saved=*field;
        *field=memory.end-2;
        assert(!CheckpointFindAliveTank(nullptr, position));
        *field=saved;
    }
    assert(CheckpointFindAliveTank(nullptr, nullptr)==2);
    boundarySlot=101;
    world[101].witch=true;
    g_offOriginCommon=memory.end-8;
    assert(!CheckpointWitchReadPos(101, position));
    assert(position[0]==1 && position[1]==2 && position[2]==3);
    g_offOriginCommon=g_offOrigin;
    assert(CheckpointWitchReadPos(101, position));

    boundarySlot=1;
    g_optClientDmgNum=active=true;
    g_offCheckpointDamageToTank=offsetof(Pawn,tankDamage);
    g_offCheckpointDamageToWitch=offsetof(Pawn,witchDamage);
    sample(0,0);
    assert(g_ckptDmgTankLast==12 && g_ckptDmgWitchLast==14);
    pawn.tankDamage=23; pawn.witchDamage=28;
    memcpy(memory.data, &pawn, sizeof(pawn));
    for (int* field : {&g_offCheckpointDamageToTank, &g_offCheckpointDamageToWitch}) {
        const int saved=*field;
        *field=memory.end-1;
        sample(0,0);
        assert(g_ckptDmgTankLast==12 && g_ckptDmgWitchLast==14 && tankHit==-1 && witchHit==-1);
        *field=saved;
    }
    sample(0,0);
    assert(g_ckptDmgTankLast==23 && g_ckptDmgWitchLast==28);
    g_offCheckpointDamageToWitch=-1;
    sample(0,0);
    assert(g_ckptDmgTankLast==23 && g_ckptDmgWitchLast==28);
    CheckpointDmgResetSample();
    sample(0,0);
    assert(g_ckptDmgTankLast==23 && g_ckptDmgWitchLast==-1);
    boundarySlot=0;
    boundaryEntity=nullptr;
}

int main() {
    world[101].witch=world[102].witch=world[103].witch=true;
    for(int i:{2,7}) { world[i].team=3; world[i].zc=8; }
    sample(1,1); assert(!entityReads && !classReads && !eyeReads);
    dispatch("witch_spawn",{0,101}); checkHost(101);
    dispatch("witch_harasser_set",{0,103}); checkHost(101);
    host=false; checkHost(0); host=true;
    dispatch("tank_spawn",{-1,0,107});
    dispatch("tank_spawn"); assert(userLookups==1);
    dispatch("tank_spawn",{-1,0,100}); assert(userLookups==2);
    g_optClientDmgNum=true;
    sample(10,10); assert(entityReads==1 && tankHit==-1 && witchHit==-1);
    sample(10,10); assert(tankHit==7 && witchHit==101 && entityReads==34 && classReads==1 && eyeReads==1);
    s_hpBar.slot=2; s_hpBar.pawn=&world[2]; s_hpBar.zombieClass=8; s_hpBar.shownAt=now;
    s_hpBar.userId=102; g_hpLifeUid[2]=102;
    sample(1,0); assert(tankHit==2 && !eyeReads);
    s_hpBar={}; sample(1,0); assert(tankHit==2);
    dispatch("tank_spawn",{-1,0,107});

    // Two Tanks. Prefer active evidence, then a recent nearby impact.
    world[2].origin[0]=200.f; world[7].origin[0]=700.f;
    g_lastImpactPos[0]=700.f; g_haveImpactPos=true;
    auto target = [](DWORD at,int expected) {
        now=at; g_lastLocalGunImpactAt=at;
        sample(1,0);
        assert(tankHit==expected && entityReads==33 && !eyeReads);
    };
    for (DWORD start : {1000ul,0ul-3500ul,0ul-400ul,0ul-100ul}) {
        s_localHit={2,&world[2],0,start};
        target(start+400,2);
        target(start+401,7);
        s_hpBar.slot=2; s_hpBar.userId=102; s_hpBar.pawn=&world[2];
        s_hpBar.zombieClass=8; s_hpBar.shownAt=start;
        target(start+3500,2);
        target(start+3501,7);
        target(start+15000,7);
        s_hpBar={};
    }
    s_localHit={2,&world[7],0,900}; target(1000,7);
    s_localHit={2,&world[2],1,900}; target(1000,7);
    s_localHit={2,&world[2],0,900};
    g_hpLifeSpawn[2]=1; target(1000,7);
    g_hpLifeSpawn[2]=0;
    g_hpLifeDead[2]=true; target(1000,7);
    g_hpLifeDead[2]=false; s_localHit={};
    world[2].origin[0]=world[7].origin[0]=0.f;
    g_haveImpactPos=false; g_lastImpactPos[0]=0; g_lastLocalGunImpactAt=0;

    bool head=false; hit=true;
    TryCiHitTrace({},head,true); checkHost(101);
    exact=true; TryCiHitTrace({},head,false); checkHost(101);
    sample(1,1); assert(tankHit==-1 && witchHit==-1 && entityReads==1 && !classReads && !eyeReads);
    exact=false; TryCiHitTrace({},head,false); checkHost(102);
    ListenDamageEvent harm{now,1,103,101,40}; harm.infected=true;
    ApplyListenDamage(harm,1,now+251); checkHost(102);
    ApplyListenDamage(harm,1,now); checkHost(103);
    hit=false;
    for(bool pause:{true,false}) { testHudVisibility.pauseSampling=pause; HitFeedbackPauseSamplingEdgePump(); checkHost(103); }
    sample(5,5); assert(tankHit==-1 && witchHit==-1);
    sample(5,5); assert(tankHit==7 && witchHit==103);
    g_optClientDmgNum=false; sample(10,10); assert(!entityReads && !classReads && !eyeReads);
    g_optClientDmgNum=true; sample(1,1); assert(tankHit==-1 && witchHit==-1); checkHost(103);
    active=false; sample(1,1); assert(!entityReads); active=true; sample(1,1); assert(tankHit==-1);
    world[103].life=1; g_witchId[7]=101;
    sample(0,1); assert(witchHit==101 && classReads==2 && eyeReads==1);
    feedback=damageHud=true; atBoard=101; witchReads=0;
    dispatch("witch_killed"); checkHost(0);
    assert(order==" undo cf credit hud feed board" && cfId==101 && hudId==101 && !boardId && witchReads==3);
    dispatch("witch_harasser_set",{102}); atBoard=102;
    dispatch("witch_killed",{0}); assert(!cfId && !hudId && !boardId); checkHost(0);
    dispatch("witch_spawn",{101}); atBoard=101; localKill=false; witchReads=0;
    dispatch("witch_killed",{103}); assert(boardId==103 && witchReads==1); checkHost(0);
    localKill=true; feedback=damageHud=false; dispatch("witch_spawn",{101});
    witchReads=0; dispatch("witch_killed"); assert(witchReads==1); checkHost(0);

    dispatch("witch_spawn",{102}); HitFeedbackClearOnMapBoundary(); checkHost(0);
    sample(10,10); assert(tankHit==-1 && witchHit==-1);
    sample(10,0); assert(tankHit==2);
    for(int& id:g_witchId) id=103;
    sample(0,10); assert(witchHit==-1 && classReads==8 && eyeReads==2);
    // Replace a lower-scoring first candidate with the best position, then use the cache.
    aim=true; g_witchId[0]=g_witchId[7]=101; g_witchId[3]=102;
    world[101].origin[1]=30; world[102].origin[0]=20;
    sample(0,10); assert(witchHit==102 && hitPos[0]==20 && !hitPos[1] && classReads==8 && eyeReads==1);
    world[102].origin[2]=8;
    sample(0,10); assert(witchHit==102 && hitPos[2]==8 && classReads==1 && !eyeReads);
    g_entlist=nullptr; sample(0,10); assert(!witchHit && !classReads && eyeReads==1);
    g_entlist=world; checkHost(102);
    for(int i=2;i<=10;++i) { world[i].team=3; world[i].zc=8; }
    dispatch("tank_spawn",{-1,0,110});
    sample(1,0); assert(tankHit==2 && entityReads==10); // local + 1..9, capped at eight Tanks
    g_offCheckpointDamageToTank=g_offCheckpointDamageToWitch=-1;
    sample(1,1); assert(!entityReads && !classReads && !eyeReads);
    PartialFields();
}
'''


def main():
    def read(name):
        return locate("skeeto_" + name + ".cpp").read_text(encoding="utf-8-sig")

    health, hud, events, queue, fx = map(read, (
        "si_health", "satellite_hud", "game_events", "damage_events_queue", "hit_feedback"))
    checkpoint = read("checkpoint_damage")
    source = SOURCE.replace("// CHECKPOINT", "\n".join((
        block(health, r"^unsigned SiDamageGeneration\("),
        block(health, r"^TankFocus SiHealthTankFocus\("),
        checkpoint[checkpoint.index("static int g_ckptDmgTankLast"):],
    ))).replace("// HUD", "\n".join((
        hud[hud.index("static constexpr int kWitchHpDefaultMax"):hud.index("void WitchHpHudResetPos")],
        block(hud, r"^static void WitchHpCaptureBaseline\("),
        block(hud, r"^static bool WitchHpRefreshEstimate\("),
    ))).replace("// EVENTS", "\n".join(
        block(events, rf'else if \(!strcmp\(n, "{name}"\)\) \{{')
        for name in ("witch_spawn", "witch_harasser_set", "witch_killed", "tank_spawn")
    )).replace("// LISTEN", "\n".join((
        block(queue, "^struct ListenDamageEvent") + ";",
        queue[queue.index("struct ListenTankLife"):queue.index("void DrainListenDamageEvents()")],
    ))).replace("// TRACE", "\n".join((
        block(fx, "^enum class CiTraceOutcome") + ";",
        block(fx, r"^static CiTraceOutcome TryCiHitTrace\("),
    ))).replace("// BOUNDARIES", "\n".join((
        block(fx, r"^static void ClearFeedbackHuds\("),
        block(fx, r"^void HitFeedbackPauseSamplingEdgePump\("),
        block(fx, r"^void HitFeedbackClearOnMapBoundary\("),
    )))
    with TemporaryDirectory(prefix="skeeto-checkpoint-") as tmp:
        compile_run(source, Path(tmp))
    print("PASS checkpoint target events, hit sources, bounded selection, HUD, pause and map lifetimes")


if __name__ == "__main__":
    main()
