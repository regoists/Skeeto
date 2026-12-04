#include "clientux/combat/skeeto_damage_events_queue.h"
#include "clientux/combat/skeeto_damage_events_queue_bus_externs.h"
#include "clientux/combat/skeeto_damage_events.h"
#include "clientux/combat/skeeto_hit_feedback_runtime_externs.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "hud/satellite/skeeto_hud.h"
#include "settings/skeeto_chapstats_settings.h"
#include "chapstats/skeeto_chapstats_events.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_memread.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstring>

struct DamageEventRecord { DWORD sampledAt; unsigned epoch; int victimUserId; int attackerEntId; int damage; bool siDeath = false; };
static DamageEventRecord g_damageEvents[kDamageEventQueueMax]{};
int g_damageEventCount = 0;
std::atomic_bool g_damageEventsPending{false};
static bool FeedbackFriendlyDamageEventAllowed(int localEnt,int localTeam,int victimEnt,int victimTeam,int attackerEnt,int damage){
 return localTeam==2&&attackerEnt==localEnt&&skeeto_damage::IsFriendlyFireDamage(victimEnt,victimTeam,attackerEnt,localTeam,damage);
}
static bool DamageEventQueueWanted(){return g_optFf||g_optWorldFriendlyFire||g_optWorldFriendlyFireDmgNum||g_optDamageSourceHud||g_optFriendlyFireHud||g_chapStatsSettings.enabled;}
bool DamageEventQueuePending(){return g_damageEventsPending.load(std::memory_order_acquire);}
void EnqueueDamageEvent(void* ev, bool siDeath){
 if(g_optPauseSampling||(siDeath ? !g_optClientDmgNum : !DamageEventQueueWanted())||!ev)return;DamageEventRecord r{};r.sampledAt=GetTickCount();
 r.victimUserId=EvInt(ev,"userid",0);r.attackerEntId=EvInt(ev,"attackerentid",0);r.damage=EvInt(ev,"dmg_health",0);
 r.siDeath=siDeath;
 if(r.victimUserId<=0||(!siDeath&&(r.attackerEntId<0||r.attackerEntId>=2048||r.damage<=0)))return;
 FxHpCsEnsure();EnterCriticalSection(&g_fxHpCs);
 if(g_damageEventCount<kDamageEventQueueMax){r.epoch=g_feedbackQueueEpoch.load(std::memory_order_relaxed);g_damageEvents[g_damageEventCount++]=r;g_damageEventsPending.store(true,std::memory_order_release);}
 LeaveCriticalSection(&g_fxHpCs);
}


static bool DamageEventReadTeam(int ent, int* team) {
	if (!team || ent <= 0 || ent > 64 || g_offTeam < 0 || g_offTeam > 0x4000) return false;
	void* player = EntGet(ent);
	if (!EntReadable(player)) return false;
	int* field = (int*)((uint8_t*)player + g_offTeam);
	if (!PtrCommitted(field)) return false;
	*team = *field;
	return true;
}

void DrainDamageEventQueue(bool allowChapterSettle) {
	if (!allowChapterSettle && g_engine && SkeetoFeaturesOn()
		&& (!EngInGame() || EngDrawingLoading())) return;
	DamageEventRecord events[kDamageEventQueueMax]{};
	FxHpCsEnsure();
	EnterCriticalSection(&g_fxHpCs);
	int count = g_damageEventCount;
	if (count > kDamageEventQueueMax) count = kDamageEventQueueMax;
	if (count > 0)
		memcpy(events, g_damageEvents, sizeof(DamageEventRecord) * (size_t)count);
	g_damageEventCount = 0;
	g_damageEventsPending.store(false, std::memory_order_release);
	LeaveCriticalSection(&g_fxHpCs);
	if (count <= 0 || !g_engine || !SkeetoFeaturesOn()) return;

	const DWORD now = GetTickCount();
	const int localEnt = EngLocal();
	int localTeam = -1;
	DamageEventReadTeam(localEnt, &localTeam);
	for (int i = 0; i < count; ++i) {
		const DamageEventRecord& event = events[i];
		if (event.epoch != g_feedbackQueueEpoch.load(std::memory_order_relaxed)) continue;
		if ((DWORD)(now - event.sampledAt) > 5000u) continue;
		const int victimEnt = EngPlayerForUserID(event.victimUserId);
		if (victimEnt <= 0 || victimEnt > 64) continue;
		PlayerInfo victimInfo{};
		if (!EngPlayerInfo(victimEnt, &victimInfo) || victimInfo.userid != event.victimUserId) continue;
		int victimTeam = -1;
        if (event.siDeath) {
            if (g_optClientDmgNum) ClientUxDmgConfirmDeath(victimEnt);
            continue;
        }
		DamageEventReadTeam(victimEnt, &victimTeam);

		const int attackerEnt = event.attackerEntId;
		int attackerTeam = -1, attackerUserId = 0;
		PlayerInfo attackerInfo{};
		if (attackerEnt > 0 && attackerEnt <= 64
			&& EngPlayerInfo(attackerEnt, &attackerInfo) && attackerInfo.userid > 0) {
			attackerUserId = attackerInfo.userid;
			DamageEventReadTeam(attackerEnt, &attackerTeam);
		}

		const bool friendlyFire = skeeto_damage::IsFriendlyFireDamage(
			victimEnt, victimTeam, attackerEnt, attackerTeam, event.damage);
		if (friendlyFire && g_chapStatsSettings.enabled) {
			if (attackerUserId > 0) ChapStatsBumpDamage(attackerUserId, event.damage);
			if (victimInfo.userid > 0) ChapStatsBumpTakenDamage(victimInfo.userid, event.damage);
		}
		if (friendlyFire && g_optWorldFriendlyFire && victimEnt == localEnt)
			WorldNoticeSetFriendlyFire(attackerEnt);
		if (friendlyFire && g_optFf && attackerEnt == localEnt
			&& FeedbackLocalSurvivorActive()
			&& FeedbackFriendlyDamageEventAllowed(localEnt, localTeam, victimEnt,
				victimTeam, attackerEnt, event.damage)) {
			float wx = 0.f, wy = 0.f, wz = 0.f;
			void* victim = EntGet(victimEnt);
			if (EntReadable(victim) && g_offOrigin >= 0 && g_offOrigin <= 0x4000
				&& PtrCommitted((uint8_t*)victim + g_offOrigin)) {
				const float* origin = (const float*)((uint8_t*)victim + g_offOrigin);
				if (std::isfinite(origin[0]) && std::isfinite(origin[1]) && std::isfinite(origin[2])) {
					wx = origin[0]; wy = origin[1]; wz = origin[2] + 40.f;
				}
			}
			HitFeedbackFf(event.damage, wx, wy, wz);
			if (g_hitDetectLogLeft > 0) {
				--g_hitDetectLogLeft;
				Log("ff-event attacker=%d victim=%d/%d damage=%d",
					localEnt, event.victimUserId, victimEnt, event.damage);
			}
		}
		if (g_optDamageSourceHud && skeeto_damage::DamageSourceHudAccepts(
			g_damageSourceHudMode, localEnt, localTeam, victimEnt, victimTeam,
			attackerEnt, attackerTeam, event.damage))
			DamageSourceHudOnEvent(attackerEnt, event.damage);
		if (skeeto_damage::IsLocalFriendlyFireDamage(localEnt, victimEnt, victimTeam,
			attackerEnt, attackerTeam, event.damage) && FeedbackLocalSurvivorActive()) {
			if (g_optWorldFriendlyFireDmgNum) ClientUxDmgOnFriendlyFire(victimEnt, event.damage);
			if (g_optFriendlyFireHud) FriendlyFireHudOnEvent(victimEnt, event.damage);
		}
	}
}



