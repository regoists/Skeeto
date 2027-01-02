"""Execute production feedback policy/queues with controlled x86 providers.

This validates attribution and bounded dispatch, not client hitboxes or FPS.
SKEETO_FEEDBACK_SOURCE optionally overrides the hit_feedback source; SI health
and damage-queue production blocks always come from the current core tree.
"""
import _fixture_paths
from pathlib import Path
import os
import re
import tempfile
import unittest
from test_support.harness import CORE, CPP17, ROOT, block, compile_cpp, required_match, run_fixture, write_cpp
from skeeto_core_paths import locate

PRELUDE = r'''
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <atomic>
#include <thread>
#include <optional>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "clientux/combat/skeeto_style.h"
#include "clientux/combat/skeeto_damage_events.h"
#include "clientux/combat/skeeto_damage_events_queue.h"
static bool g_optSiVisual = false, g_optSiSound = false;
'''

PROVIDERS = r'''
#include <cmath>
static DWORD tickNow = 1000;
#define GetTickCount() tickNow
#define SkeetoAnimationMs() tickNow
static bool enabled = true, lmb = false;
#include "test_support/hud_visibility.h"
static short FakeKey(int) { return lmb ? (short)0x8000 : 0; }
#define GetAsyncKeyState FakeKey
static void Log(const char*, ...) {}
static bool SkeetoFeaturesOn() { return enabled; }
static std::atomic<bool> g_ready{true}, g_hitDetectArmed{true};
static std::atomic<bool> g_paintInGame{true}, g_paintLoading{false}, g_paintGameUiVisible{false};
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{1}, {0}, {2}, {0}};
const PaintLocalPawn& g_paintPawn = testPawn;
static std::atomic<DWORD> g_meleeAttackUntil{0}, g_lastLocalGunImpactAt{0};
static bool g_optFf = true, g_optClientInfectedHp = true, g_optClientDmgNum = true;
static bool hitAllowed = true, airWanted = false;
static bool HitModeSiAllowed() { return hitAllowed; }
static bool HitModeCiAllowed() { return hitAllowed; }
static bool NeedHealthProxyWork() { return hitAllowed || airWanted; }
static bool NeedHealthProxyWorkLocal() { return NeedHealthProxyWork(); }
static bool DamageKillHudNeedsSpecialDamage() { return false; }
static bool ListenDamageEventsPending() { return false; }
static void DrainListenDamageEvents() {}
static bool MatchSiHeadImpact(int, DWORD) { return false; }
static bool g_optHitHead = false;
static void AngleVectors(float, float, float* f) { f[0]=1.f; f[1]=f[2]=0.f; }
static bool EntRead(void* ent, int off, void* out) {
    if (!ent || !out || off < 0 || off > 0x4000) return false;
    *(int*)out = *(int*)((unsigned char*)ent + off); return true;
}
static bool ListenIsHost() { return false; }
static unsigned g_listenSourceEpoch = 0, g_listenSources = 0;
static unsigned ListenDamageSourceBit(ListenDamageSource) { return 0; }
static bool AttackAirborneTrackingWanted() { return airWanted; }
static bool g_optSound = true, g_optIcon = true;
static bool g_menuVisible = false, g_menuParked = false;
static DWORD g_paintTid = 0;
static void* g_engine = (void*)1;
static bool EngInGame() { return true; }
static bool EngDrawingLoading() { return false; }
#include "settings/skeeto_chapstats_settings.h"
ChapStatsSettings g_chapStatsSettings{};
static bool g_optWorldFriendlyFire = false, g_optDamageSourceHud = false;
static bool g_optWorldFriendlyFireDmgNum = false, g_optFriendlyFireHud = false;
static bool g_optFriendlyFireReverseCompat = false;
static int g_damageSourceHudMode = 0;
static unsigned ffStatEvents = 0, worldFfEvents = 0, damageSourceEvents = 0;
static unsigned ffTakenStatEvents = 0, friendlyDamageNumberEvents = 0, friendlyFireHudEvents = 0;
static int lastFfStatUid = 0, lastFfStatDamage = 0, lastWorldAttacker = 0;
static int lastFfTakenUid = 0, lastFfTakenDamage = 0, lastFriendlyDamageVictim = 0, lastFriendlyDamageNumber = 0;
static int lastFriendlyHudVictim = 0, lastFriendlyHudDamage = 0;
static int lastDamageSourceAttacker = 0, lastDamageSourceDamage = 0;
static void ChapStatsBumpDamage(int uid, int damage) { ++ffStatEvents; lastFfStatUid=uid; lastFfStatDamage=damage; }
static void ChapStatsBumpTakenDamage(int uid, int damage) { ++ffTakenStatEvents; lastFfTakenUid=uid; lastFfTakenDamage=damage; }
static void WorldNoticeSetFriendlyFire(int attacker) { ++worldFfEvents; lastWorldAttacker=attacker; }
static void ClientUxDmgOnFriendlyFire(int victim, int damage) { ++friendlyDamageNumberEvents; lastFriendlyDamageVictim=victim; lastFriendlyDamageNumber=damage; }
static bool g_friendlyFireHudAll=false;
static int lastHudAttacker=0;
static bool lastHudLocal=false;
static void DamageSourceHudOnEvent(int attacker, int damage) { ++damageSourceEvents; lastDamageSourceAttacker=attacker; lastDamageSourceDamage=damage; }
static void DamageSourceHudClear() {}
static void FriendlyFireHudClear() {}
enum { TW_None, TW_Melee, TW_Saw, TW_Gun };
struct Entity { int health, team; unsigned char incap; float origin[3]; int weapon, flags, zombieClass, ability; bool pounce; };
static Entity pawn{100,2,0,{0,0,0},100}, siPawn{100,3,0,{200,0,0},0}, ffPawn{100,2,0,{200,0,0},0};
static void* slots[65] = {nullptr, &pawn, &siPawn, &ffPawn};
static int g_offHealth = offsetof(Entity,health), g_offTeam = offsetof(Entity,team);
static int g_offOrigin = offsetof(Entity,origin), g_offActiveWeapon = offsetof(Entity,weapon);
static int g_offIsIncapacitated = offsetof(Entity,incap), g_offZombieClass = -1;
static int g_offFlags = offsetof(Entity,flags);
static DWORD g_localAirHitAt[65]{};
static int g_offLifeState=-1;
static bool AttackJockeyHighEnough(int) { return false; }
static bool& hunterLunging = siPawn.pounce;
static int g_offCustomAbility=offsetof(Entity,ability), g_offIsLunging=offsetof(Entity,pounce);
static int g_offIsAttemptingToPounce=offsetof(Entity,pounce);
static const char* weaponClass = "gun";
static unsigned classQueries = 0, siHits = 0, ffHits = 0, bars = 0, damages = 0, airSamples = 0;
void HitFeedbackFf(int,float,float,float) { ++ffHits; }
static unsigned entityQueries = 0;
static void* EntGet(int idx) { ++entityQueries; return idx > 0 && idx < 65 ? slots[idx] : nullptr; }
static bool EntReadable(void* p) { return p != nullptr; }
static bool PtrCommitted(const void* p) { return p != nullptr; }
static int EntIndexFromHandle(int h) { return h & 0xFFF; }
static const char* EntNetClassName(int) { ++classQueries; return weaponClass; }
static int WeaponKindFromClass(const char* s) { return !strcmp(s,"melee") ? TW_Melee : !strcmp(s,"saw") ? TW_Saw : TW_Gun; }
static int EngLocal() { return testPawn.index.load(); }
static unsigned eyeSamples=0, viewSamples=0;
static bool eyeOk=true;
static bool LocalEyePos(float* p) { ++eyeSamples; p[0]=p[1]=p[2]=0; return eyeOk; }
static void EngGetViewAngles(float* p) { ++viewSamples; p[0]=p[1]=p[2]=0; }
struct PlayerInfo { int userid; };
static void FriendlyFireHudOnEvent(const PlayerInfo& attacker,const PlayerInfo& victim,bool own,int damage) {
    ++friendlyFireHudEvents; lastHudAttacker=attacker.userid; lastHudLocal=own;
    lastFriendlyHudVictim=victim.userid; lastFriendlyHudDamage=damage;
}
static int uidOffset=100;
static bool EngPlayerInfo(int idx, PlayerInfo* p) { p->userid=idx+uidOffset; return true; }
static int EngPlayerForUserID(int userid) { return userid > 100 && userid <= 164 ? userid - 100 : 0; }
#include "clientux/combat/skeeto_si_focus.h"
static SiLocalHit s_localHit;
static constexpr int kSiHpLimit = 1000000;
static std::atomic_int g_hpLifeUid[65]{};
static std::atomic_uint g_hpLifeSpawn[65]{};
static std::atomic_bool g_hpLifeDead[65]{};
// The HP-panel provider owns these lives; mirror its boundary reset while the
// queue and attribution implementations below remain production code.
static void SiHealthResetLives() {
    for(int i=1;i<=64;++i) { g_hpLifeUid[i]=0; g_hpLifeSpawn[i]=0; g_hpLifeDead[i]=false; }
    s_localHit={};
}
static int g_offCheckpointDamageToTank = -1;
static void ElimCkptResetSample() {}
static void CheckpointDmgResetMap() {}
static void CheckpointDmgResetSample() {}
static void SiAggroHudClear() {}
static void WitchRageHudClear() {}
static void WitchHpHudClear() {}
static void BossDmgBoardClear() {}
static void IgniteHudClear() {}
static void TeamHudResetRuntimeState() {}
bool HitFeedbackTakeDetectionLog() { return false; }
static int g_feedbackLogLeft = 0;
static void LocalPlayNotifySiHp(void*,int,int,int) { ++bars; }
static void ClientUxDmgOnSi(void*,int,int,int) { if(g_optClientDmgNum) ++damages; }
static int deathCalls, deathSlot;
static void ClientUxDmgConfirmDeath(int slot) { ++deathCalls; deathSlot=slot; }
static DWORD g_meleeKillAt = 0;
static int g_meleeKillUid = 0;
static void RefreshLocalUserId() {}
static void BloodSplatNoteHit() {}
void HitFeedbackBloodSplatReset() {}
static void FeedbackSiHit(float,float,float);
static void FeedbackFf(int,float,float,float) { ++ffHits; }
struct TraceResultPod { void* ent; };
static constexpr unsigned kMaskShot = 0x46004003u;
static void* traceHit = &siPawn;
static unsigned traceCalls = 0;
static bool traceOk = true, boundaryInTrace = false;
static float traceEnd[3]{};
static void* traceSkip = nullptr;

static bool EngTraceLine(const float*,const float* end,unsigned mask,void* skip,TraceResultPod* out) {
    ++traceCalls; traceSkip=skip; memcpy(traceEnd,end,sizeof(traceEnd));
    if(boundaryInTrace) { boundaryInTrace=false; ClearFeedbackQueuesOnMapBoundary(); }
    out->ent=traceHit; return traceOk && mask==kMaskShot;
}
void AttackTrackAirborneHit(void*,int);
struct RecvProxyDataPod { const void* prop; int valueInt, pad0[2], type, element, objectId; };
using Proxy = void(*)(const void*,void*,void*);
static void OrigProxy(const void* p,void*,void* out) { if(out) *(int*)out=((const RecvProxyDataPod*)p)->valueInt; }
static Proxy g_origHealthProxy = OrigProxy;
static int g_healthProxyHooks;
static std::atomic_bool g_mapEnterGameThreadResetPending{false}, g_run{true};
OVERLAY_STATE
static unsigned overlays = 0, sounds = 0, particles = 0;
static bool boundaryInParticle = false, enqueueInParticle = false, reenterInParticle = false;
static bool requestDuringClear = false;
static unsigned clears = 0, unlocks = 0;
static char lastOverlay[160]{};
static void UnlockOverlayCommand() { ++unlocks; }
static void EngClientCmd(const char* cmd) {
    strcpy_s(lastOverlay,cmd);
    if(strcmp(cmd,"r_screenoverlay \"\"")) { ++overlays; return; }
    ++clears;
    if(requestDuringClear) { requestDuringClear=false; HitFeedbackRequestOverlayClear(); }
}

static void EnqueueFxJob(const struct FxJob&);
static void PumpGameThreadFeedback();
static void PlayHitSound(const char*) { ++sounds; }
static void FireParticle(const char*,float,float,float,bool);
static void FireFX(const char*,float,float,float) { ++particles; }
static void ApplyDlcFx(const DlcFx*,bool,float,float,float,DWORD=kOverlayClearMs,bool=false,bool=true);
static void DrainHpDropQueue();
static void DrainDamageEventQueue(bool allowChapterSettle=false);
static void RunDeferredCiTrace() {}
static DlcFx siStyle{}, ciStyle{};
static unsigned ciResolves = 0;
static bool resolvedMelee = false;
static bool SiChannelOn() { return true; }
static bool CiChannelOn() { return true; }
bool DlcResolve(const char* channel,const char*,bool,bool melee,int,int,DlcFx* out) {
    resolvedMelee=melee;
    if(!strcmp(channel,"si")) { ++siHits; *out=siStyle; }
    else { ++ciResolves; *out=ciStyle; }
    return out->used;
}
const char* DlcGetSelected(const char*) { return "fixture"; }
static int g_ciStreak = 0, g_siStreak = 0, g_feedbackStreakWindowSec = 3;
static int g_siMeleeStreak = 0, g_ciMeleeStreak = 0;
static DWORD g_ciStreakLastKillAt = 0, g_siStreakLastKillAt = 0;
static DWORD g_siMeleeLastKillAt = 0, g_ciMeleeLastKillAt = 0;
static bool g_haveImpactPos = false;
static float g_lastImpactPos[3]{};
static int FeedbackStreakMax(const DlcStyle*) { return 10; }
const DlcStyle* DlcFindStyle(const char*) { return nullptr; }
const char* DlcGetSoundSelected(const char*) { return "follow"; }
bool DlcResolveForStyle(const DlcStyle*,const char*,bool,bool,int,int,DlcFx*,bool) { return false; }
struct FeedbackVoiceStreak { char source[48]{}; int count=0; DWORD lastKillAt=0; int meleeCount=0; DWORD meleeLastKillAt=0; };
static FeedbackVoiceStreak g_ciVoiceStreak, g_siVoiceStreak;
static bool CfXhairWanted() { return false; }
static void CfXhairNoteHit() {}
static bool CfFeedbackWanted() { return false; }
static int CfFeedbackSiTarget(int ent) { return ent; }
static void CfFeedbackEnqueue(int,int,int,int,int,int) {}
static const char* eventWeapon = "";
static const char* EvStr(void*,const char*) { return eventWeapon; }
static bool EvBool(void*,const char*) { return false; }
static int jockeyReset, staggerReset, worldReset, silentUser;
static void AttackClearJockeyHeight(int slot) { jockeyReset=slot; }
static void StaggerHudOnPlayerSpawn(int slot) { staggerReset=slot; }
static void WorldNoticeOnPlayerSpawn(int slot) { worldReset=slot; }
static void SilentSiOnPlayerSpawn(int uid) { silentUser=uid; }
struct TestEvent { int userid, attackerentid, dmg_health, entityid; };
static int EvInt(void* ev,const char* key,int def=0) {
    const TestEvent* e=(const TestEvent*)ev;
    if(!e||!key) return def;
    if(!strcmp(key,"userid")) return e->userid;
    if(!strcmp(key,"entityid")) return e->entityid;
    if(!strcmp(key,"attackerentid")) return e->attackerentid;
    if(!strcmp(key,"dmg_health")) return e->dmg_health;
    return def;
}
static float EvFloat(void*,const char*) { return 0; }
'''

QUEUE_CASES = r'''
static FxJob Kill(int priority) {
    FxJob j{}; j.kind=1; j.isKill=true; j.epoch=g_feedbackQueueEpoch.load();
    j.fx.used=true; j.fx.priority=priority;
    sprintf_s(j.fx.overlay,"priority_%d",priority);
    strcpy(j.fx.particle,"particle"); strcpy(j.fx.sound,"sound"); return j;
}
static void FireParticle(const char*,float,float,float,bool) {
    ++particles;
    if(boundaryInParticle) { boundaryInParticle=false; ClearFeedbackQueuesOnMapBoundary(); }
    if(enqueueInParticle) { enqueueInParticle=false; EnqueueFxJob(Kill(99)); }
    if(reenterInParticle) { reenterInParticle=false; PumpGameThreadFeedback(); }
}
static void Drop(int id,int hp) {
    RecvProxyDataPod p{}; p.objectId=id; p.valueInt=hp;
    HookedHealthProxy(&p,slots[id], &((Entity*)slots[id])->health);
}
static bool ExtraCase(int test) {
    bool ok=true;
    // Attribution cases count dedicated SI resolves. Explicitly select those
    // sources instead of depending on an implicit CI-to-SI fallback.
    g_optSiVisual=g_optSiSound=true;
    if(test==4) {
        EnqueueFxJob(Kill(1)); EnqueueFxJob(Kill(9)); EnqueueFxJob(Kill(2)); PumpGameThreadFeedback();
        ok &= Check(overlays==1 && sounds==1 && particles==3 && !strcmp(lastOverlay,"r_screenoverlay priority_9"),"multi-kill selects one media winner and keeps all particles");
    } else if(test==5) {
        FxJob first=Kill(7), last=Kill(7); last.fx.overlayMs=123;
        EnqueueFxJob(first); EnqueueFxJob(last); PumpGameThreadFeedback();
        ok &= Check(overlays==1 && sounds==1 && particles==2 && g_overlayClearAt==tickNow+123,"equal-priority kills select the last job");
    } else if(test==6) {
        FxJob ff=Kill(100); ff.isKill=false; ff.throttle=true;
        EnqueueFxJob(ff); EnqueueFxJob(Kill(1)); PumpGameThreadFeedback();
        ok &= Check(overlays==2 && sounds==2 && particles==2,"heavy FF style must not be treated as a kill");
    } else if(test==7) {
        EnqueueFxJob(Kill(1)); EnqueueFxJob(Kill(2)); boundaryInParticle=true; PumpGameThreadFeedback();
        ok &= Check(particles==1 && overlays==0,"map boundary cancels remaining detached old-map jobs");
    } else if(test==8) {
        EnqueueFxJob(Kill(1)); enqueueInParticle=reenterInParticle=true; PumpGameThreadFeedback();
        ok &= Check(particles==1 && g_fxJobN==1 && !g_inFxPump,"reentrant Paint cannot recycle active buffer; producers retain next batch");
        tickNow+=100; PumpGameThreadFeedback();
        ok &= Check(particles==2 && !strcmp(lastOverlay,"r_screenoverlay priority_99"),"next buffer drains on subsequent Paint");
    } else if(test==9) {
        for(int i=0;i<100;++i) EnqueueFxJob(Kill(i)); PumpGameThreadFeedback();
        ok &= Check(particles==24 && sounds==1 && !g_fxJobsPending,"burst dispatch remains bounded by fixed queue capacity");
    } else if(test==10) {
        g_inFxPump=true; DlcFx fx=Kill(1).fx;
        std::thread producer([&]{ ApplyDlcFx(&fx,false,0,0,0); }); producer.join();
        ok &= Check(particles==0 && g_fxJobN==1,"concurrent event must queue, not invoke Source effects");
        g_inFxPump=false; PumpGameThreadFeedback(); ok &= Check(particles==1,"queued concurrent work runs on Paint");
    } else if(test==11) {
        s_localHit={2,&siPawn,0,800};
        HpAimCache cache{};
        OnSiHealthDecreased(&siPawn,2,100,90,false,cache);
        ok &= Check(bars==1 && s_localHit.at==800,"locked follow-up does not renew attribution");
        tickNow=1201; siPawn.origin[1]=400;
        OnSiHealthDecreased(&siPawn,2,90,80,false,cache);
        ok &= Check(bars==1,"expired lock requires fresh aim confirmation");
    } else if(test==12) {
        g_lastLocalGunImpactAt=1000; testPawn.team=3; Drop(2,90);
        ok &= Check(g_hpDropN==0 && siPawn.health==90,"infected local skips feedback and preserves original recv update");
    } else if(test==13) {
        g_lastLocalGunImpactAt=1000; testPawn.lifeState=1; Drop(2,90);
        testPawn.lifeState=0; testPawn.observerMode=4; siPawn.health=100; Drop(2,90);
        ok &= Check(g_hpDropN==0,"dead and observing local cannot attribute HP drops");
    } else if(test==14) {
        g_lastLocalGunImpactAt=1000; Drop(1,90);
        ok &= Check(g_hpDropN==0 && pawn.health==90,"own health loss is not FF");
    } else if(test==15) {
        g_lastLocalGunImpactAt=1000; Drop(2,90);
        Entity replacement=siPawn; slots[2]=&replacement; DrainHpDropQueue();
        ok &= Check(siHits==0 && bars==0,"different entity in same slot rejects stale HP work");
    } else if(test==16) {
        g_lastLocalGunImpactAt=1000; Drop(2,90); Drop(2,100); DrainHpDropQueue();
        ok &= Check(siHits==0 && bars==0,"health reset at same address invalidates prior-life drop");
    } else if(test==17) {
        g_lastLocalGunImpactAt=1000; Drop(2,90); testPawn.observerMode=4; DrainHpDropQueue();
        ok &= Check(siHits==0 && g_hpDropN==0,"local mode is rechecked after enqueue");
    } else if(test==18) {
        g_lastLocalGunImpactAt=1000; Drop(2,90); g_optClientInfectedHp=g_optClientDmgNum=hitAllowed=false;
        DrainHpDropQueue(); ok &= Check(siHits==0 && bars==0 && damages==0,"closing SI consumers discards already queued SI work");
    } else if(test==19) {
        lmb=true; weaponClass="gun"; Sample(); ok &= Check(g_meleeAttackUntil==0,"gun trigger does not arm melee");
        lmb=false; Sample(); weaponClass="melee"; ++pawn.weapon; Sample();
        lmb=true; Sample(); ok &= Check(g_meleeAttackUntil==1400,"melee edge arms a short window");
        tickNow=1100; Sample(); ok &= Check(g_meleeAttackUntil==1400 && classQueries==2,"holding melee does not renew swing or reclassify stable handle");
    } else if(test==20) {
        lmb=true; weaponClass="saw"; Sample(); tickNow=1500; Sample();
        ok &= Check(g_meleeAttackUntil==1900,"held chainsaw renews its attack window");
        weaponClass="gun"; ++pawn.weapon; Sample(); ok &= Check(g_meleeAttackUntil==0,"switch to gun clears stale melee window");
    } else if(test==21) {
        lmb=true; weaponClass="melee"; g_paintGameUiVisible=true; Sample();
        ok &= Check(g_meleeAttackUntil==0,"menu click cannot arm melee");
        g_meleeAttackUntil=1400; testPawn.observerMode=4; Sample();
        ok &= Check(g_meleeAttackUntil==0,"entering observation clears melee state");
    } else if(test==22) {
        g_ciStreak=g_siStreak=g_ciMeleeStreak=g_siMeleeStreak=3;
        g_siVoiceStreak.count=g_ciVoiceStreak.count=2;
        g_lastLocalGunImpactAt=1000; Drop(2,90); ClearFeedbackQueuesOnMapBoundary();
        ok &= Check(!g_ciStreak && !g_siStreak && !g_ciMeleeStreak && !g_siMeleeStreak
            && !g_ciVoiceStreak.count && !g_siVoiceStreak.count,"map boundary retires both style and voice chains");
        DrainHpDropQueue(); ok &= Check(siHits==0 && !g_hpDropsPending,"map boundary cancels HP work");
        HpDropJob stale{}; stale.epoch=0; EnqueueHpDrop(stale);
        ok &= Check(g_hpDropN==0,"old producer cannot publish after boundary cancellation");
    } else if(test==23) {
        enabled=false; EnqueueFxJob(Kill(1)); PumpGameThreadFeedback();
        ok &= Check(particles==0 && sounds==0 && !g_fxJobsPending,"global disable drains without effects or repeated pending work");
    } else if(test==24) {
        TestEvent e{103,1,10}; EnqueueDamageEvent(&e); g_optFf=false;
        DrainDamageEventQueue();
        ok &= Check(ffHits==0 && !g_damageEventsPending,"closing FF discards queued event work");
    } else if(test==25) {
        airWanted=true; g_offZombieClass=offsetof(Entity,zombieClass); siPawn.zombieClass=3;
        AttackTrackAirborneHit(&siPawn,2);
        ok &= Check(g_localAirHitAt[2]==0,"ordinary Hunter jump is not attack airborne");
        hunterLunging=true; AttackTrackAirborneHit(&siPawn,2);
        ok &= Check(g_localAirHitAt[2]==1000,"Hunter lunge records a recent airborne hit");
        hunterLunging=false;
        ok &= Check(VictimWasAirborne(2,false) && ConsumeAirborneKill(2,false) && !VictimWasAirborne(2,false),
                    "feed reads the snapshot, death consumes it exactly once");
        hunterLunging=true; AttackTrackAirborneHit(&siPawn,2);
        siPawn.flags=1; AttackTrackAirborneHit(&siPawn,2);
        ok &= Check(g_localAirHitAt[2]==0,"grounded target clears airborne state");
        siPawn.flags=0; siPawn.zombieClass=5; hunterLunging=false;
        AttackTrackAirborneHit(&siPawn,2);
        ok &= Check(g_localAirHitAt[2]==0,"Jockey does not use the Hunter hurt snapshot");
    } else if(test==26) {
        hitAllowed=g_optClientInfectedHp=g_optClientDmgNum=g_optFf=false; airWanted=true;
        g_offZombieClass=offsetof(Entity,zombieClass); siPawn.zombieClass=3; hunterLunging=true;
        g_lastLocalGunImpactAt=1000; Drop(2,90); DrainHpDropQueue();
        ok &= Check(g_localAirHitAt[2]==1000 && bars==0 && damages==0 && siHits==0,"world tracking uses attributed HP without enabling feedback or bars");
    } else if(test==27) {
        siStyle.used=true; strcpy(siStyle.soundExtra[0],"si_pool"); siStyle.soundExtraCount=1;
        g_optSiVisual=g_optSiSound=true; g_inFxPump=true; FeedbackSiHit(0,0,0);
        ok &= Check(siHits==1 && ciResolves==0 && sounds==1,"pool-only SI hit plays and does not resolve unused CI fallback");
    } else if(test==28) {
        siStyle.used=ciStyle.used=true; strcpy(ciStyle.sound,"fallback");
        g_optSiVisual=g_optSiSound=true; g_inFxPump=true; FeedbackSiHit(0,0,0);
        ok &= Check(siHits==1 && ciResolves==0 && sounds==0,"silent SI selection remains silent without resolving CI audio");
    } else if(test==29) {
        siStyle.used=ciStyle.used=true; strcpy(siStyle.sound,"si"); strcpy(ciStyle.sound,"ci");
        g_optSiSound=true; g_optSiVisual=false; g_inFxPump=true; FeedbackSiHit(0,0,0);
        ok &= Check(ciResolves==1 && sounds==1,"CI visual selection retains its resolve even with SI audio");
    } else if(test==30) {
        siStyle.used=true; strcpy(siStyle.sound,"si"); strcpy(siStyle.particle,"pt");
        g_optSiVisual=g_optSiSound=true;
        FeedbackSiKill((void*)1); FeedbackSiKill((void*)1); PumpGameThreadFeedback();
        ok &= Check(g_siStreak==2 && ciResolves==0 && sounds==1 && particles==2,"actual kill entry keeps streaks while coalescing media and skipping unused CI resolve");
    } else if(test==31) {
        siStyle.used=true; strcpy(siStyle.sound,"si"); g_optSiVisual=g_optSiSound=true;
        weaponClass="melee"; FeedbackSiKill((void*)1);
        ok &= Check(resolvedMelee,"empty weapon field uses the existing active-melee fallback");
        eventWeapon="grenade_launcher"; FeedbackSiKill((void*)1);
        ok &= Check(!resolvedMelee,"named gun/explosive does not borrow active-melee classification");
        TestEvent peer{42}, other{7};
        AttackOnMeleeKill(&peer);
        tickNow+=249;
        ok &= Check(EventWeaponIsMelee(&peer) && !EventWeaponIsMelee(&other),"recent melee stamp belongs only to that player");
        ++tickNow;
        ok &= Check(!EventWeaponIsMelee(&peer),"expired melee stamp respects named weapons");
        AttackOnMeleeKill(&peer);
        AttackAttributionReset();
        ok &= Check(!EventWeaponIsMelee(&peer),"a new session cannot inherit the previous killer's stamp");
        eventWeapon="katana";
        ok &= Check(EventWeaponIsMelee(&peer),"named melee still works after stamp expiry");
    } else if(test==51) {
        // The second chosen visual event contains only audio, which is stripped
        // because this configuration explicitly takes audio from unavailable CI.
        g_optSiVisual=true; g_optSiSound=false;
        siStyle.used=true; siStyle.priority=10; strcpy(siStyle.overlay,"si_overlay");
        FeedbackSiKill((void*)1);
        siStyle={}; siStyle.used=true; siStyle.priority=30; strcpy(siStyle.sound,"si_audio");
        FeedbackSiKill((void*)1);
        ok &= Check(g_siStreak==2 && g_fxJobN==1,"empty final SI combination must not enqueue a media contender, while both kills advance the streak");
        PumpGameThreadFeedback();
        ok &= Check(overlays==1 && sounds==0 && !strcmp(lastOverlay,"r_screenoverlay si_overlay"),"empty high-priority SI combination cannot suppress the valid same-batch overlay");
    } else if(test==52) {
        g_optSiVisual=true; g_optSiSound=false;
        ciStyle.used=true; ciStyle.priority=9; strcpy(ciStyle.sound,"ci_played");
        siStyle.used=true; siStyle.priority=10; strcpy(siStyle.overlay,"si_overlay");
        FeedbackSiKill((void*)1);
        siStyle={}; siStyle.used=true; siStyle.priority=30;
        strcpy(siStyle.soundExtra[0],"si_unused"); siStyle.soundExtraCount=1;
        FeedbackSiKill((void*)1);
        ok &= Check(g_siStreak==2 && g_fxJobN==2,"both nonempty composed kills remain queued and counted");
        PumpGameThreadFeedback();
        ok &= Check(overlays==1 && sounds==1 && !strcmp(lastOverlay,"r_screenoverlay si_overlay"),"actual low-priority audio cannot borrow discarded visual-event priority to suppress the valid overlay");
    } else if(test==32) {
        g_lastLocalGunImpactAt=1000; testPawn.lifeState=0; testPawn.observerMode=0;
        // Incapacitated still means a living survivor for SI attribution.
        // FF now follows explicit player_hurt_concise events, not HP changes.
        pawn.incap=1; Drop(2,90); DrainHpDropQueue();
        ok &= Check(bars==1,"living incapacitated survivor remains eligible for real pistol hits");
    } else if(test==33) {
        g_lastLocalGunImpactAt=1000; Drop(2,90); tickNow=1501; DrainHpDropQueue();
        ok &= Check(bars==0 && siHits==0,"delayed HP work expires instead of showing stale feedback");
    } else if(test==34) {
        tickNow=0xFFFFFFF0u; g_meleeAttackUntil=0x80u; Drop(2,90);
        ok &= Check(g_hpDropN==1,"melee deadline survives DWORD tick wrap");
        tickNow=0x81u; siPawn.health=100; Drop(2,90);
        ok &= Check(g_hpDropN==1,"wrapped melee window expires normally");
    } else if(test==35) {
        for(int i=0;i<1000;++i) Sample();
        ok &= Check(entityQueries==0 && classQueries==0,"idle attack input does not query entities or weapon classes");
        weaponClass="melee"; lmb=true; Sample(); lmb=false; tickNow=1401; Sample();
        const unsigned before=entityQueries;
        for(int i=0;i<1000;++i) Sample();
        ok &= Check(g_meleeAttackUntil==0 && entityQueries==before,"expired melee window returns to the idle cheap path");
    } else if(test==36) {
        traceHit=&ffPawn; g_lastLocalGunImpactAt=1000; Drop(2,90); DrainHpDropQueue();
        ok &= Check(traceCalls==0 && bars==1 && damages==1,"SI cone accepts aligned damage without tracing");
    } else if(test==37) {
        ffPawn.origin[0]=0; ffPawn.origin[1]=200;
        TestEvent e{103,1,10}; EnqueueDamageEvent(&e); DrainDamageEventQueue();
        ok &= Check(traceCalls==0 && ffHits==1,"direct friendly-damage event does not depend on inferred aim cone");
    } else if(test==38) {
        siPawn.origin[0]=0; siPawn.origin[1]=200;
        g_lastLocalGunImpactAt=1000; Drop(2,90); DrainHpDropQueue();
        ok &= Check(traceCalls==0 && bars==0 && damages==0,"SI outside cone rejects both world consumers");
    } else if(test==39) {
        s_localHit={2,&siPawn,0,1000};
        siPawn.origin[0]=0; siPawn.origin[1]=200;
        g_lastLocalGunImpactAt=1000; Drop(2,90); DrainHpDropQueue();
        ok &= Check(traceCalls==0 && bars==0 && damages==0,"locked SI gun follow-up cannot bypass the aim cone");
    } else if(test==40 || test==41) {
        g_lastLocalGunImpactAt=1000; eyeOk=test==40;
        for(int i=0;i<32;++i) Drop(2,99-i);
        DrainHpDropQueue();
        ok &= Check(traceCalls==0 && eyeSamples==1 && viewSamples==(test==40?1u:0u)
            && bars==(test==40?32u:0u),"a full HP batch shares one view sample, including failure results");
    } else if(test==42) {
        siPawn.origin[0]=4000; ffPawn.origin[0]=4000;
        g_lastLocalGunImpactAt=1000; Drop(2,90); DrainHpDropQueue();
        TestEvent e{103,1,10}; EnqueueDamageEvent(&e); DrainDamageEventQueue();
        ok &= Check(bars==1 && ffHits==1 && traceCalls==0 && eyeSamples==1,"direct FF event is independent of SI aim/range attribution");
    } else if(test==46) {
        g_chapStatsSettings.enabled=g_optWorldFriendlyFire=g_optDamageSourceHud=true;
        TestEvent e{101,3,12}; EnqueueDamageEvent(&e); DrainDamageEventQueue();
        ok &= Check(ffStatEvents==1 && lastFfStatUid==103 && lastFfStatDamage==12
            && worldFfEvents==1 && lastWorldAttacker==3
            && damageSourceEvents==1 && lastDamageSourceAttacker==3 && lastDamageSourceDamage==12,
            "local victim FF event reaches per-attacker stats, world warning, and teammate damage HUD");
    } else if(test==47) {
        g_optDamageSourceHud=true; g_damageSourceHudMode=1;
        TestEvent e{101,0,8}; EnqueueDamageEvent(&e); DrainDamageEventQueue();
        ok &= Check(damageSourceEvents==1 && lastDamageSourceAttacker==0 && lastDamageSourceDamage==8,
            "all-source damage HUD includes world/environment damage");
    } else if(test==48) {
        g_optDamageSourceHud=true; g_damageSourceHudMode=0;
        TestEvent e{101,2,8}; EnqueueDamageEvent(&e); DrainDamageEventQueue();
        ok &= Check(damageSourceEvents==0,"teammate-only damage HUD rejects infected attackers");
    } else if(test==49) {
        g_optDamageSourceHud=true; g_damageSourceHudMode=1;
        TestEvent e{101,2,8}; EnqueueDamageEvent(&e); DrainDamageEventQueue();
        ok &= Check(damageSourceEvents==1 && lastDamageSourceAttacker==2,
            "all-source damage HUD includes infected attackers");
    } else if(test==50) {
        g_chapStatsSettings.enabled=true;g_optWorldFriendlyFireDmgNum=true;g_optFriendlyFireHud=true;
        TestEvent e{103,1,15};EnqueueDamageEvent(&e);DrainDamageEventQueue();
        ok &= Check(ffStatEvents==1 && lastFfStatUid==101 && lastFfStatDamage==15
            && ffTakenStatEvents==1 && lastFfTakenUid==103 && lastFfTakenDamage==15,
            "friendly-fire ledger credits attacker damage and victim received damage by userid");
        ok &= Check(friendlyDamageNumberEvents==1 && lastFriendlyDamageVictim==3
            && lastFriendlyDamageNumber==15 && friendlyFireHudEvents==1
            && lastFriendlyHudVictim==103 && lastFriendlyHudDamage==15 && lastHudLocal,
            "local attacker event reaches both independent teammate damage displays");
    } else if(test==53) {
        g_optFriendlyFireHud=g_optWorldFriendlyFireDmgNum=g_optDamageSourceHud=true;
        siPawn.team=2;
        TestEvent peer{103,2,7};EnqueueDamageEvent(&peer);DrainDamageEventQueue();
        ok &= Check(!friendlyFireHudEvents,"own mode ignores peer damage");
        g_friendlyFireHudAll=true;
        EnqueueDamageEvent(&peer);DrainDamageEventQueue();
        ok &= Check(friendlyFireHudEvents==1 && !lastHudLocal && lastHudAttacker==102
            && lastFriendlyHudVictim==103 && lastFriendlyHudDamage==7 && !friendlyDamageNumberEvents
            && !damageSourceEvents && !ffHits,"team damage only reaches the team panel");
        TestEvent incoming{101,2,5},self{103,3,5};
        EnqueueDamageEvent(&incoming);EnqueueDamageEvent(&self);DrainDamageEventQueue();
        ok &= Check(damageSourceEvents==1 && friendlyFireHudEvents==1,"incoming and self damage excluded");
        TestEvent own{103,1,4};EnqueueDamageEvent(&own);DrainDamageEventQueue();
        ok &= Check(friendlyFireHudEvents==2 && lastHudLocal && friendlyDamageNumberEvents==1,
            "team mode still shows own hits once");
    } else if(test==54) {
        g_optFriendlyFireReverseCompat=g_optFriendlyFireHud=g_optWorldFriendlyFireDmgNum=true;
        g_optDamageSourceHud=true; g_damageSourceHudMode=1; g_optFf=true;
        g_chapStatsSettings.enabled=true; g_friendlyFireHudAll=false;
        TestEvent probe{103,1,1}, reversed{101,1,15};
        EnqueueDamageEvent(&probe);EnqueueDamageEvent(&reversed);DrainDamageEventQueue();
        ok &= Check(friendlyFireHudEvents==1 && lastHudLocal && lastFriendlyHudVictim==103
            && lastFriendlyHudDamage==15 && friendlyDamageNumberEvents==1
            && lastFriendlyDamageVictim==3 && lastFriendlyDamageNumber==15
            && ffHits==1 && ffStatEvents==1 && lastFfStatDamage==15
            && ffTakenStatEvents==1 && lastFfTakenUid==103 && !damageSourceEvents,
            "reverse-FF probe pairs with shooter self-damage");
        friendlyFireHudEvents=friendlyDamageNumberEvents=ffHits=ffStatEvents=ffTakenStatEvents=0;
        TestEvent loneProbe{103,1,1};EnqueueDamageEvent(&loneProbe);DrainDamageEventQueue();
        tickNow+=200;DrainDamageEventQueue();
        ok &= Check(friendlyFireHudEvents==1 && lastFriendlyHudDamage==1
            && friendlyDamageNumberEvents==1 && ffStatEvents==1,
            "unpaired 1 HP probe flushes as ordinary friendly fire");
        friendlyFireHudEvents=damageSourceEvents=0;
        TestEvent loneSelf{101,1,9};EnqueueDamageEvent(&loneSelf);DrainDamageEventQueue();
        ok &= Check(!friendlyFireHudEvents && !damageSourceEvents,
            "unpaired reverse self-damage stays suppressed");
    } else if(test==43) {
        siPawn.origin[0]=100; g_meleeAttackUntil=1400; Drop(2,90); DrainHpDropQueue();
        ok &= Check(traceCalls==0 && bars==1,"melee retains short-range confirmation without any bullet trace");
    } else if(test==44) {
        siPawn.origin[0]=NAN; g_lastLocalGunImpactAt=1000; Drop(2,90); DrainHpDropQueue();
        ok &= Check(traceCalls==0 && bars==0,"non-finite target coordinates cannot trigger world feedback");
    } else if(test==45) {
        siPawn.origin[0]=200; siPawn.origin[1]=80;
        g_lastLocalGunImpactAt=1000; Drop(2,90); DrainHpDropQueue();
        ok &= Check(bars==0 && damages==0 && traceCalls==0,"gun cone retains the original 0.93 cosine threshold");
    } else if(test==55) {
        TestEvent event{102};
        for(int i=0; i<kDamageEventQueueMax; ++i) EnqueueSpecialDeath(event.userid);
        event.userid=103; EnqueueSpecialDeath(event.userid);
        event.userid=0; // The listener's event has already expired by Paint.
        ok &= Check(g_damageEventsPending && g_damageEventCount==64, "death queue cap and pending");
        DrainDamageEventQueue();
        ok &= Check(!g_damageEventsPending && deathCalls==64 && deathSlot==2, "death queue owns only copied data; overflow drops newest");
    } else if(test==56) {
        TestEvent event{102};
        EnqueueSpecialDeath(event.userid); ++g_feedbackQueueEpoch; DrainDamageEventQueue();
        EnqueueSpecialDeath(event.userid); uidOffset=200; DrainDamageEventQueue();
        uidOffset=100; EnqueueSpecialDeath(event.userid); tickNow+=5001; DrainDamageEventQueue();
        EnqueueSpecialDeath(event.userid); g_engine=nullptr; DrainDamageEventQueue();
        ok &= Check(!deathCalls && !g_damageEventsPending, "death confirmation rejects stale epoch, reused slot, timeout and disconnect");
    } else if(test==57) {
        TestEvent event{102};
        testHudVisibility.pauseSampling=true; EnqueueSpecialDeath(event.userid); testHudVisibility.pauseSampling=false;
        g_optClientDmgNum=false; EnqueueSpecialDeath(event.userid);
        ok &= Check(!g_damageEventsPending, "paused and disabled death events are not queued");
        g_optClientDmgNum=true; EnqueueSpecialDeath(event.userid);
        g_optClientDmgNum=false; DrainDamageEventQueue();
        ok &= Check(!deathCalls && !g_damageEventsPending, "disable cancels pending death confirmation");
    } else if(test==58) {
        airWanted=true; g_offZombieClass=offsetof(Entity,zombieClass); siPawn.zombieClass=3;
        siPawn.ability=4; Entity lunge{}; slots[4]=&lunge;
        lunge.pounce=true; AttackTrackAirborneHit(&siPawn,2);
        lunge.pounce=false; tickNow+=250;
        ok &= Check(VictimWasAirborne(2,false) && !VictimWasAirborne(2,false,false), "local HP history must not leak into remote feed");
        ++tickNow;
        ok &= Check(!VictimWasAirborne(2,false), "lunge history expires after 250 ms");
        g_offLifeState=offsetof(Entity,incap); lunge.pounce=true;
        siPawn.flags=1;
        ok &= Check(!VictimWasAirborne(2,false), "live landing cancels a lunge");
        siPawn.incap=1;
        ok &= Check(VictimWasAirborne(2,false), "death can clear flags before CLunge");
        slots[4]=nullptr;
        ok &= Check(!VictimWasAirborne(2,false), "missing ability cannot grant an airborne kill");
        hunterLunging=true;
        ok &= Check(VictimWasAirborne(2,false), "Hunter pounce fallback remains available");
    } else if(test==59) {
        HitFeedbackRequestOverlayClear(); HitFeedbackPumpBoundaryOverlayClear();
        ok &= Check(!unlocks && !clears,"a server-owned overlay remains untouched");

        DlcFx old{};
        auto frames=std::make_shared<DlcOverlaySequence>(2);
        strcpy((*frames)[0].data(),"old_1"); strcpy((*frames)[1].data(),"old_2");
        old.overlaySequence=frames; old.overlayMs=120;
        StartFeedbackOverlay(&old,kOverlayClearMs,tickNow);
        g_paintLoading=true;
        std::thread event([]{ HitFeedbackRequestOverlayClear(); HitFeedbackRequestOverlayClear(); });
        event.join(); HitFeedbackPumpBoundaryOverlayClear();
        g_paintLoading=false; g_mapEnterGameThreadResetPending=true;
        HitFeedbackPumpBoundaryOverlayClear();
        ok &= Check(!clears && unlocks==1 && g_overlayClearAt==tickNow+120 && g_overlayBoundaryClearPending,
                    "loading and map entry defer the clear without releasing the sequence");

        g_mapEnterGameThreadResetPending=false;
        ClearFeedbackQueuesOnMapBoundary(); HitFeedbackPumpBoundaryOverlayClear();
        ok &= Check(clears==1 && !g_overlaySequence && !g_overlayClearAt,"boundary clears the owned sequence once");
        FxJob fresh=Kill(3); fresh.fx.overlayMs=120;
        EnqueueFxJob(fresh); PumpGameThreadFeedback();
        tickNow+=119; HitFeedbackPumpBoundaryOverlayClear(); PumpGameThreadFeedback();
        ok &= Check(clears==1 && overlays==2 && g_overlayClearAt==tickNow+1 && !strcmp(lastOverlay,"r_screenoverlay priority_3"),
                    "new feedback in the same Paint keeps its full duration");
        ++tickNow; PumpGameThreadFeedback();
        ok &= Check(clears==2 && !g_overlayClearAt,"the new overlay expires at 120 ms");

        StartFeedbackOverlay(&old,kOverlayClearMs,tickNow);
        testHudVisibility.pauseSampling=true; HitFeedbackPauseSamplingEdgePump(); PumpGameThreadFeedback();
        testHudVisibility.pauseSampling=false; HitFeedbackPauseSamplingEdgePump();
        ok &= Check(clears==3 && !g_overlaySequence && !g_overlayClearAt,"pause drops the sequence without replay on resume");
        StartFeedbackOverlay(&old,kOverlayClearMs,tickNow);
        requestDuringClear=true; ClearFeedbackQueuesOnMapBoundary(); HitFeedbackPumpBoundaryOverlayClear();
        ok &= Check(clears==4 && g_overlayBoundaryClearPending,"a request published during the clear survives");
        HitFeedbackPumpBoundaryOverlayClear();
        ok &= Check(clears==4 && !g_overlayBoundaryClearPending,"the new request cannot clear an unowned overlay");
    } else if(test==60) {
        g_lastLocalGunImpactAt=tickNow;
        std::thread recv([]{Drop(2,90);});
        TestEvent e{103,1,10};
        EnqueueDamageEvent(&e); EnqueueFxJob(Kill(1));
        recv.join();
        ok &= Check(g_hpDropN==1 && g_hpDropsPending && DamageEventQueuePending() && g_fxJobsPending,
                    "recv, event and FX producers publish independently");
        g_pendingCommonHitAt=tickNow; g_hitSuppressionStartedAt=tickNow;
        testHudVisibility.pauseSampling=true; HitFeedbackPauseSamplingEdgePump();
        ok &= Check(!g_hpDropN && !g_hpDropsPending && !g_damageEventCount && !DamageEventQueuePending()
            && !g_fxJobsPending && !g_pendingCommonHitAt && g_feedbackQueueEpoch==1
            && g_lastLocalGunImpactAt==tickNow && g_hitSuppressionStartedAt==tickNow,
            "pause retires all work while preserving the shot and kill windows");
        testHudVisibility.pauseSampling=false; HitFeedbackPauseSamplingEdgePump();
        ok &= Check(g_feedbackQueueEpoch==2 && !particles && !sounds && !bars,"resume cannot replay work");
        Drop(2,80); EnqueueDamageEvent(&e); EnqueueFxJob(Kill(2));
        ok &= Check(g_hpDropsPending && DamageEventQueuePending() && g_fxJobsPending,"fresh producer generation accepted");
        ClearFeedbackQueuesOnMapBoundary(); PumpGameThreadFeedback();
        ok &= Check(!g_hpDropN && !g_hpDropsPending && !g_damageEventCount && !DamageEventQueuePending() && !g_fxJobsPending
            && !g_lastLocalGunImpactAt && g_feedbackQueueEpoch==3 && !particles && !sounds && !bars && !ffHits,
            "map retirement also clears the shot and cancels all queued work");
    } else if(test==61) {
        for(unsigned i=0;i<kHpDropMax+1;++i) {
            HpDropJob job{}; job.oldHp=int(i); EnqueueHpDrop(job);
        }
        ok &= Check(g_hpDropsPending && g_hpDropN==kHpDropMax && g_hpDrops[kHpDropMax-1].oldHp==kHpDropMax-1,
                    "HP queue overflow discards newest");
        enabled=false; PumpGameThreadFeedback(); PumpGameThreadFeedback();
        ok &= Check(!g_hpDropN && !g_hpDropsPending && !bars && !siHits,"global disable retires HP records and pending bit");
    } else if(test==62) {
        ClearFeedbackQueuesOnMapBoundary();
        // An impact can be published between old-world cleanup and recv re-arm.
        const float point[3]{1,2,3};
        EnterCriticalSection(&g_fxHpCs);
        QueueCiImpactLocked(point,tickNow,true);
        LeaveCriticalSection(&g_fxHpCs);
        g_pendingCommonHitAt=tickNow; g_hitSuppressionStartedAt=tickNow;
        SiHealthResetCombatCache();
        ok &= Check(!g_pendingCiImpactScan && !g_ciImpactCount && !g_pendingCommonHitAt
                    && !g_hitSuppressionStartedAt && !g_hitDetectArmed && g_feedbackQueueEpoch==1,
                    "re-arm drops late common impacts and suppression without retiring the new generation");
        tickNow+=3999; SiHealthHitArmTick(true);
        ok &= Check(!g_hitDetectArmed,"recv stays disarmed for four seconds");
        ++tickNow; SiHealthHitArmTick(true);
        ok &= Check(g_hitDetectArmed,"recv resumes on the first eligible Paint");
    } else if(test==63) {
        ciStyle.used=true; strcpy(ciStyle.overlay,"common_hit");
        for(DWORD start:{0u-45u,0u-16u,0u}) {
            tickNow=start; g_lastHitFeedbackAt.reset();
            const unsigned before=overlays;
            QueueHitFeedback(false,nullptr); PumpGameThreadFeedback();
            tickNow+=44; PumpGameThreadFeedback();
            ok &= Check(overlays==before && g_pendingCommonHitAt==start,"ordinary feedback waits the full 45 ms across rollover");
            ++tickNow; PumpGameThreadFeedback();
            ok &= Check(overlays==before+1 && !g_pendingCommonHitAt && g_lastHitFeedbackAt==tickNow,
                        "first hit plays on time even when its timestamp is zero");
            tickNow+=69; HitFeedbackCi("hit",true,false); PumpGameThreadFeedback();
            ok &= Check(overlays==before+1,"actual playback at zero still throttles the next hit");
            ++tickNow; HitFeedbackCi("hit",true,false); PumpGameThreadFeedback();
            ok &= Check(overlays==before+2,"the next hit is eligible at 70 ms");
        }
    } else if(test==64) {
        for(DWORD start:{0u-400u,0u-16u,0u}) {
            tickNow=start; FeedbackSiKill((void*)1);
            ++tickNow; QueueHitFeedback(false,nullptr);
            ok &= Check(!g_pendingCommonHitAt,"a kill close to rollover still suppresses new hits");
            tickNow+=398; QueueHitFeedback(false,nullptr);
            ok &= Check(!g_pendingCommonHitAt,"the kill window stays active for 399 ms");
            ++tickNow; QueueHitFeedback(false,nullptr);
            ok &= Check(g_pendingCommonHitAt==tickNow,"the hit window reopens at 400 ms");
            HitFeedbackResetCommonHits();
        }
        tickNow=0xfffff000u; FeedbackSiKill((void*)1);
        tickNow=42; QueueHitFeedback(false,nullptr);
        ok &= Check(g_pendingCommonHitAt==tickNow,"a pre-rollover kill cannot suppress later hits indefinitely");
    } else if(test==65 || test==66) {
        g_optClientInfectedHp=test==65;
        g_lastLocalGunImpactAt=tickNow;
        Drop(2,90);
        ok &= Check(g_hpDropN==1 && !g_hpLifeUid[2],"drop is waiting for first Paint identity check");
        Spawn(102);
        DrainHpDropQueue();
        ok &= Check(!bars && !damages && !siHits && !g_hpDropsPending,
                    "same address respawn cancels a drop even with the HP bar off");
        ok &= Check(jockeyReset==2 && staggerReset==2 && worldReset==2 && silentUser==102,
                    "slot consumers and user ID consumers receive the right identity");
        Drop(2,80);
        Spawn(103);
        DrainHpDropQueue();
        ok &= Check(damages==1 && bars==unsigned(g_optClientInfectedHp),
                    "another player spawning does not cancel a current hit");
    } else if(test==67) {
        TestEvent death{102,0,0,2};
        SiHealthOnPlayerDeath(&death);
        ok &= Check(g_hpLifeUid[2]==102 && g_hpLifeDead[2],"death can establish an empty binding");
        SiHealthOnPlayerSpawn(102,0);
        ok &= Check(!g_hpLifeDead[2] && g_hpLifeSpawn[2]==1 && !SiDamageGeneration(2),
                    "disabled or unresolved slot still clears known death without a slot lookup");
        SiHealthOnPlayerDeath(&death);
        Spawn(102);
        ok &= Check(!g_hpLifeDead[2] && g_hpLifeUid[2]==102 && g_hpLifeSpawn[2]==2,
                    "a new life keeps the same confirmed user");
        g_hpLifeUid[2]=200;
        Spawn(102);
        ok &= Check(!g_hpLifeUid[2] && g_hpLifeSpawn[2]==3,
                    "a replacement cannot inherit a departed player binding");
    } else return false;
    return ok;
}
'''

CASES = r'''
static bool Check(bool ok, const char* label) { if (!ok) puts(label); return ok; }
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    HitFeedbackInitQueues();
    const int test = atoi(argv[1]); bool ok = true;
    DlcFx si{}, ci{}, out{}; si.used = ci.used = true;
    strcpy(si.particle, "si_visual"); strcpy(ci.particle, "ci_visual");
    strcpy(si.soundExtra[0], "si_sound"); si.soundExtraCount = 1;
    strcpy(ci.soundExtra[0], "ci_sound"); ci.soundExtraCount = 1;
    if (test == 0) {
        g_optSiVisual = true; g_optSiSound = false;
        AssembleSiFx(&si, true, &ci, true, &out);
        ok &= Check(!strcmp(out.particle, "si_visual"), "SI visual selection is retained");
        ok &= Check(!strcmp(out.soundExtra[0], "ci_sound"), "sound pool must follow sound selection");
    } else if (test == 1) {
        g_optSiVisual = false; g_optSiSound = true;
        AssembleSiFx(&si, true, &ci, true, &out);
        ok &= Check(!strcmp(out.particle, "ci_visual"), "CI visual selection is retained");
        ok &= Check(!strcmp(out.soundExtra[0], "si_sound"), "SI sound pool is independent of visual selection");
    } else if (test == 2) {
        strcpy(ci.sound, "ci_primary"); g_optSiSound = true;
        AssembleSiFx(&si, true, &ci, true, &out);
        ok &= Check(!out.sound[0] && out.soundExtraCount == 1, "selected SI random pool must not acquire CI primary sound");
    } else if (test == 3) {
        g_inFxPump = true; bool otherThreadDirect = true;
        std::thread other([&] { otherThreadDirect = g_inFxPump; }); other.join();
        ok &= Check(!otherThreadDirect && g_inFxPump, "a concurrent producer must not borrow Paint's FX execution permission");
    }
#ifdef TEST_QUEUES
    else return ExtraCase(test) ? 0 : 1;
#else
    else return 2;
#endif
    return ok ? 0 : 1;
}
'''


class FeedbackDispatch(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source_path = Path(os.environ.get('SKEETO_FEEDBACK_SOURCE',
                                         locate('skeeto_hit_feedback.cpp')))
        source = source_path.read_text(encoding='utf-8-sig')
        attribution = locate('skeeto_attack_attribution.cpp').read_text(encoding='utf-8-sig')
        si_health = locate('skeeto_si_health.cpp').read_text(encoding='utf-8-sig')
        damage_queue = locate('skeeto_damage_events_queue.cpp').read_text(encoding='utf-8-sig')
        runtime = locate('skeeto_client_runtime.cpp').read_text(encoding='utf-8-sig')
        startup = block(runtime, r'^static DWORD WINAPI MainThread\(')
        cls.queue_init = startup.index('HitFeedbackInitQueues();')
        cls.queue_users = [startup.index(call) for call in (
            'SkeetoResolveNetvars();', 'g_ready = true;', 'GameEventsEnsureListeners();', 'EnsureClientLevelHooks();')]
        cls.paint = block(runtime, r'^static void __fastcall Hooked_EnginePaint\(')
        extracted = required_match(source, r'^static [^;\n]+\bg_inFxPump\s*=\s*false;', label=source_path) + '\n'
        extracted += block(source, r'^static void AssembleSiFx\(') + '\n'
        extracted += block(attribution, r'^static bool ReadHunterLeap\(') + '\n'
        extracted += block(attribution, r'^void AttackTrackAirborneHit\(') + '\n'
        style = locate('skeeto_style.cpp').read_text(encoding='utf-8-sig')
        extracted += block(style, r'^const char\* DlcPickSound\(') + '\n'
        extracted += source[source.index('CRITICAL_SECTION g_fxHpCs;'):source.index('DWORD g_overlayClearAt = 0;')]
        timing = locate('skeeto_hit_feedback_runtime_externs.h').read_text(encoding='utf-8-sig')
        extracted += source[source.index('std::optional<DWORD> g_lastHitFeedbackAt;'):source.index('void HitFeedbackSetHeadHitEnabled(')]
        extracted += block(timing, r'^__forceinline bool HitFeedbackThrottled\(') + '\n'
        extracted += block(source, r'^static void QueueHitFeedback\(') + '\n'
        extracted += block(source, r'^static void FlushPendingCommonHit\(') + '\n'
        extracted += block(attribution, r'^bool FeedbackLocalSurvivorActive\(\)') + '\n'
        extracted += si_health[si_health.index('struct HpAimCache {'):si_health.index('std::atomic_bool g_hitDetectArmed')]
        extracted += si_health[si_health.index('enum { kHpDropMax'):si_health.index('bool SiHealthHookRecvTable(')]
        extracted += block(si_health, r'^void SiHealthOnPlayerSpawn\(') + '\n'
        extracted += block(si_health, r'^void SiHealthOnPlayerDeath\(') + '\n'
        events = locate('skeeto_game_events.cpp').read_text(encoding='utf-8-sig')
        spawn = block(events, r'else if \(playerSpawn\) \{')
        extracted += 'static void Spawn(int spawnUser) ' + spawn[spawn.index('{'):] + '\n'
        extracted += damage_queue[damage_queue.index('struct DamageEventRecord {'):damage_queue.index('static void PushDamageEvent(')]
        overlay_state = source[source.index('DWORD g_overlayClearAt = 0;'):source.index('std::optional<DWORD> g_lastHitFeedbackAt;')]
        for pattern in [r'^static void HitFeedbackClearOverlay\(\) \{',
                        r'^void HitFeedbackRequestOverlayClear\(',
                        r'^void HitFeedbackPumpBoundaryOverlayClear\(',
                        r'^static bool StartFeedbackOverlay\(',
                        r'^static void PumpFeedbackOverlaySequence\(DWORD now\) \{']:
            extracted += block(source, pattern) + '\n'
        section = source[source.index('enum { kFxJobMax'):source.index('// Game-thread pump: CI TraceRay')]
        section = re.sub(r'^static thread_local bool g_inFxPump = false;\n?', '', section, flags=re.M)
        extracted += section
        extracted += block(source, r'^void HitFeedbackResetStyleStreaks\(\)') + '\n'
        extracted += block(source, r'^void HitFeedbackPaintPump\(\)') + '\n'
        for pattern in [r'^static bool HpAimHitConfirm\(',
                        r'^static void OnSiHealthDecreased\([^;]+?\) \{',
                        r'^void DrainHpDropQueue\(\) \{',
                        r'^struct FeedbackMeleeSample \{']:
            extracted += block(si_health, pattern) + (';\n' if 'struct ' in pattern else '\n')
        extracted += 'static FeedbackMeleeSample g_feedbackMeleeSample;\n'
        extracted += block(si_health, r'^void SiHealthSampleMeleeWindow\(\)') + '\n'
        for pattern in [r'^static void PushDamageEvent\(',
                        r'^bool ListenDamageSourceAvailable\(',
                        r'^void EnqueueDamageEvent\(',
                        r'^void EnqueueSpecialDeath\(',
                        r'^static bool DamageEventReadTeam\(']:
            extracted += block(damage_queue, pattern) + '\n'
        extracted += damage_queue[damage_queue.index('struct ReverseFfProbe {'):
                                  damage_queue.index('// A valid event establishes coverage')]
        extracted += block(damage_queue, r'^void DrainDamageEventQueue\(') + '\n'
        extracted += block(source, r'^static void ApplyDlcFx\([^;]+?\) \{') + '\n'
        for pattern in [r'^static void AttackClearAirborneHits\(', r'^void AttackAttributionReset\(',
                        r'^bool VictimWasAirborne\(int ve, bool jockey,', r'^bool VictimWasAirborne\(int ve, bool jockey\)',
                        r'^bool ConsumeAirborneKill\(', r'^void AttackOnMeleeKill\(', r'^static bool IsMeleeWeaponName\(', r'^bool EventWeaponIsMelee\(']:
            extracted += block(attribution, pattern) + '\n'
        extracted += block(si_health, r'^void SiHealthResetCombatCache\(') + '\n'
        extracted += block(si_health, r'^void SiHealthHitArmTick\(') + '\n'
        for pattern in [r'^static void FeedbackAdvanceStreak\([^;]+?\) \{',
                        r'^static int FeedbackMeleeStreakMax\([^;]+?\) \{',
                        r'^static void FeedbackAdvanceMeleeStreak\([^;]+?\) \{',
                        r'^static bool FeedbackResolveKill\([^;]+?\) \{',
                        r'^static void FeedbackSiKill\([^;]+?\) \{',
                        r'^void HitFeedbackCi\(',
                        r'^void HitFeedbackSiHit\(']:
            extracted += block(source, pattern) + '\n'
        extracted = extracted.replace(
            'DWORD defaultOverlayMs = kOverlayClearMs, bool isKill = false, bool overlayAndSound = true',
            'DWORD defaultOverlayMs, bool isKill, bool overlayAndSound')
        temp = tempfile.TemporaryDirectory(prefix='skeeto-feedback-')
        cls.addClassCleanup(temp.cleanup)
        out = Path(temp.name)
        aliases = ('#define Sample SiHealthSampleMeleeWindow\n'
                   '#define PumpGameThreadFeedback HitFeedbackPaintPump\n'
                   '#define ClearFeedbackQueuesOnMapBoundary HitFeedbackClearOnMapBoundary\n'
                   '#include "clientux/combat/skeeto_hit_feedback.h"\n'
                   'static void FeedbackSiHit(float x,float y,float z){HitFeedbackSiHit(x,y,z,0,-1);}\n')
        providers = PROVIDERS.replace('OVERLAY_STATE', overlay_state)
        cpp = write_cpp(out / 'test.cpp', PRELUDE + aliases + providers + extracted
                        + '#define TEST_QUEUES\nstatic bool Check(bool,const char*);\n'
                        + QUEUE_CASES + CASES)
        cls.exe = out / 'test.exe'
        compile_cpp([cpp], cls.exe, flags=(*CPP17, '/W3'), includes=[CORE])

    def case(self, n):
        result = run_fixture(self.exe, n)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_ci_sound_pool_with_si_visuals(self): self.case(0)
    def test_si_sound_pool_with_ci_visuals(self): self.case(1)
    def test_selected_random_pool_does_not_mix_fallback_primary(self): self.case(2)
    def test_execution_permission_is_thread_local(self): self.case(3)

    def test_dispatch_and_attribution_boundaries(self):
        self.assertLess(self.queue_init, min(self.queue_users), "prewarm before recv, events and full Paint")
        # Retire the old overlay after map reset and before preview or new feedback.
        order = [self.paint.index(call) for call in (
            'PumpGameThreadMapEnterReset();', 'HitFeedbackPumpBoundaryOverlayClear();',
            'FeedbackPickerPreviewPump();', 'HitFeedbackPauseSamplingEdgePump();', 'HitFeedbackPaintPump();')]
        self.assertEqual(order, sorted(order))
        branches = re.findall(r'^    (?:} else )?if\(([^)]*)\)', QUEUE_CASES, re.M)
        ids = sorted(map(int, re.findall(r'\btest\s*==\s*(\d+)', ' '.join(branches))))
        self.assertEqual(ids, list(range(4, 68)), 'attribution fixture coverage changed')
        for n in ids:
            with self.subTest(case=n):
                self.case(n)

    def test_disproven_event_and_boomer_paths_are_removed(self):
        # Listener registration moved out of client-runtime into game-events
        # during the core split. Scan every production TU that can register an
        # event, otherwise a regression added to the real file goes unnoticed.
        sources = {p: p.read_text(encoding='utf-8-sig')
                   for p in (ROOT / 'src/skeeto/core').rglob('*')
                   if p.suffix in ('.cpp', '.h', '.inl')}
        game_events = locate('skeeto_game_events.cpp')
        self.assert_registration_policy(game_events, sources)

    def assert_registration_policy(self, game_events, sources):
        self.assertIn(game_events, sources)
        for path, source in sources.items():
            for event in ['weapon_fire', 'weapon_fire_on_empty']:
                for pattern in [f'AddOne("{event}")', f'GameEventsAddListener("{event}")',
                                f'add(g_events, &g_pod, "{event}"',
                                f'add(g_events, &g_listenDamagePod, "{event}"',
                                f'!strcmp(n, "{event}")']:
                    self.assertNotIn(pattern, source, f'{path}: {pattern}')
            # player_hurt / infected_hurt are legal ONLY as SERVER listen-damage
            # listeners on g_listenDamagePod (local-server authoritative diff).
            # Registering them as client feedback listeners is the regression.
            for event in ['player_hurt', 'infected_hurt']:
                for pattern in [f'AddOne("{event}")', f'GameEventsAddListener("{event}")',
                                f'add(g_events, &g_pod, "{event}"']:
                    self.assertNotIn(pattern, source, f'{path}: {pattern}')
            for name in ['OnHurt(', 'WitchFxOnHurt(', 'StaggerHudOnPlayerHurt(',
                         'TankRockNoticeOnPlayerHurt(', 'ClientUxOnLocalThrowableFire(',
                         'ClientUxOnWeaponFireEmptyMag(', 'g_throwLockPulse', 'SiHpBarLocalImpactNear(',
                         'HpGunHitConfirm(', 'HpGunTraceCache', 'g_localGunImpact',
                         'OnSurvivorHealthDecreased']:
                self.assertNotIn(name, source, f'{path}: {name}')
        ge = sources[game_events]
        self.assertIn('add(g_events, &g_listenDamagePod, "player_hurt", true)', ge)
        self.assertIn('add(g_events, &g_listenDamagePod, "infected_hurt", true)', ge)
        self.assertIn('GameEventsAddListener("player_hurt_concise")', ge)
        attribution = locate('skeeto_attack_attribution.cpp').read_text(encoding='utf-8-sig')
        si_health = locate('skeeto_si_health.cpp').read_text(encoding='utf-8-sig')
        for name in ['HpAimHitConfirm', 'OnSiHealthDecreased', 'DrainHpDropQueue']:
            implementation = block(si_health, r'^(?:static )?(?:void|bool) '+name+r'\([^;]*?\) \{')
            self.assertNotIn('EngTrace', implementation)


if __name__ == '__main__': unittest.main()
