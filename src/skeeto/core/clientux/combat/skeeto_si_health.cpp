#include "shared/skeeto_weapon_kind.h"
#include "bus/engine/skeeto_netvars.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "clientux/combat/skeeto_si_health.h"
#include "clientux/combat/skeeto_damage_events_queue.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "clientux/combat/skeeto_hit_feedback_runtime_externs.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "shared/skeeto_recv_proxy.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "hud/shared/skeeto_status_fonts.h"
#include "settings/skeeto_hud_visibility.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/count.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/combat/skeeto_si_focus.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/helpers/skeeto_engine_view.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/skeeto_paint_pawn.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

static RecvVarProxyFn g_origHealthProxy = nullptr;
static int g_healthProxyHooks = 0;
static bool NeedHealthProxyWorkLocal() {
	return HitModeSiAllowed() || AttackAirborneTrackingWanted() || CfFeedbackWanted();
}

static void LocalPlayNotifySiHp(void* ent, int objectId, int newHp, int userid);

struct HpAimCache {
	bool attempted = false;
	bool valid = false;
	float eye[3]{};
	float forward[3]{};
};

static DWORD g_hitDetectEnableAt = 0;
std::atomic_bool g_hitDetectArmed{false};

void SiHealthHitArmTick(bool playable) {
	if (!playable) {
		if (g_hitDetectEnableAt || g_hitDetectArmed.load(std::memory_order_relaxed)) {
			g_hitDetectEnableAt = 0;
			g_hitDetectArmed.store(false, std::memory_order_relaxed);
		}
		return;
	}
	if (!g_hitDetectEnableAt || !SkeetoFeaturesOn()
		|| (LONG)(GetTickCount() - g_hitDetectEnableAt) < 0)
		return;
	g_hitDetectEnableAt = 0;
	g_hitDetectArmed.store(true, std::memory_order_relaxed);
	Log("recv-hit ARMED");
}

void SiHealthProxyResolveBegin() {
	g_healthProxyHooks = 0;
	g_origHealthProxy = nullptr;
}

int SiHealthProxyHookCount() { return g_healthProxyHooks; }

static constexpr int kSiHpLimit = 1000000;
bool g_optClientInfectedHp = false;
bool g_optClientInfectedHpCompact = false;
static int g_hpMax[65]{};
static int g_hpZc[65]{};
static void* g_hpEntity[65]{};
static std::atomic_int g_hpLifeUid[65]{};
static std::atomic_uint g_hpLifeSpawn[65]{};
static std::atomic_bool g_hpLifeDead[65]{};
static unsigned g_hpSeenSpawn[65]{};
static SiHealthBar s_hpBar;
static SiLocalHit s_localHit;

enum { kHpDropMax = 32 };
struct HpDropJob {
	int objectId;
	void* entity;
	int localEnt;
	unsigned epoch;
	unsigned generation;
	unsigned hpSpawn;
	DWORD sampledAt;
	int oldHp;
	int newHp;
	int team;
	uint8_t gun;
};
static HpDropJob g_hpDrops[kHpDropMax];
static int g_hpDropN = 0;
std::atomic_bool g_hpDropsPending{false};

void DiscardHpDropsLocked() {
	g_hpDropN = 0;
	g_hpDropsPending.store(false, std::memory_order_release);
}

// A health increase or a resolved spawn retires earlier hits, including
// drops captured before the first Paint has identified the player.
static std::atomic<unsigned> g_hpEntityGeneration[65]{};
unsigned SiDamageGeneration(int ent) { return g_hpEntityGeneration[ent].load(std::memory_order_relaxed); }
unsigned SiDamageEpoch() { return g_feedbackQueueEpoch.load(std::memory_order_relaxed); }
static void EnqueueHpDrop(const HpDropJob& job) {
	if (g_hudVisibility.pauseSampling) return;
	EnterCriticalSection(&g_fxHpCs);
	if (job.epoch == g_feedbackQueueEpoch.load(std::memory_order_relaxed) && g_hpDropN < kHpDropMax) {
		g_hpDrops[g_hpDropN++] = job;
		g_hpDropsPending.store(true, std::memory_order_release);
	}
	LeaveCriticalSection(&g_fxHpCs);
}

static void HookedHealthProxy(const void* pData, void* pStruct, void* pOut) {
	const unsigned epoch = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
	// Read old HP without VirtualQuery — this runs on every networked HP update.
	int oldHp = 0;
	if (pStruct && g_offHealth >= 0 && g_offHealth <= 0x4000)
		oldHp = *(int*)((uint8_t*)pStruct + g_offHealth);

	if (g_origHealthProxy)
		g_origHealthProxy(pData, pStruct, pOut);
	else if (pOut && pData)
		*(int*)pOut = ((const RecvProxyDataPod*)pData)->valueInt;

	if (!SkeetoFeaturesOn()) return;

	if (!pData || !pStruct) return;
	if (!g_ready.load()) return;
	if (!NeedHealthProxyWorkLocal() && !g_optClientInfectedHp && !(g_optClientDmgNum || DamageKillHudNeedsSpecialDamage())) return;
	const int newHp = ((const RecvProxyDataPod*)pData)->valueInt;
	const int objectId = ((const RecvProxyDataPod*)pData)->objectId;
	if (objectId <= 0 || objectId > 64 || newHp > kSiHpLimit || oldHp > kSiHpLimit) return;
	// Publish even between Paints and without a local shot: zero HP must survive
	// a later corpse HP reset. No engine calls or HUD mutation in recv.
	if (g_optClientInfectedHp && newHp <= 0
		&& g_hpLifeUid[objectId].load(std::memory_order_relaxed) > 0
		&& g_offTeam >= 0 && g_offTeam <= 0x4000
		&& *(int*)((uint8_t*)pStruct + g_offTeam) == 3)
		g_hpLifeDead[objectId].store(true, std::memory_order_release);
	if (newHp < 0) return;
	if (newHp >= oldHp || oldHp <= 0) {
		if (newHp > oldHp)
			g_hpEntityGeneration[objectId].fetch_add(1, std::memory_order_relaxed);
		return;
	}
	if (!FeedbackLocalSurvivorActive()) return;
	if (!g_hitDetectArmed.load() && !g_optClientInfectedHp && !(g_optClientDmgNum || DamageKillHudNeedsSpecialDamage())) return;

	DWORD now = GetTickCount();
	const DWORD gunAt = g_lastLocalGunImpactAt.load(std::memory_order_relaxed);
	const bool recentGun = gunAt && (now - gunAt < 180);
	const DWORD meleeUntil = g_meleeAttackUntil.load(std::memory_order_relaxed);
	const bool recentMelee = meleeUntil && (LONG)(meleeUntil - now) >= 0;
	if (!recentGun && !recentMelee) return;

	const int team = (g_offTeam >= 0 && g_offTeam <= 0x4000)
		? *(int*)((uint8_t*)pStruct + g_offTeam) : -1;

	HpDropJob job{};
	job.objectId = objectId;
	job.entity = pStruct;
	job.localEnt = g_paintPawn.index.load(std::memory_order_relaxed);
	job.epoch = epoch;
	job.generation = g_hpEntityGeneration[objectId].load(std::memory_order_relaxed);
	job.hpSpawn = g_hpLifeSpawn[objectId].load(std::memory_order_acquire);
	job.sampledAt = now;
	job.oldHp = oldHp;
	job.newHp = newHp;
	job.team = team;
	job.gun = recentGun ? 1 : 0;
	if (team == 3 && (HitModeSiAllowed() || g_optClientInfectedHp || (g_optClientDmgNum || DamageKillHudNeedsSpecialDamage()) || AttackAirborneTrackingWanted())) {
		EnqueueHpDrop(job);
	}
}

bool SiHealthHookRecvTable(RecvTable* table, const char* className) {
	uint8_t* prop = FindRecvProp(table, "m_iHealth");
	if (!prop) return false;
	auto* pProxy = (RecvVarProxyFn*)(prop + 0x20);
	if (!IsExec((void*)*pProxy)) return false;
	if (*pProxy == &HookedHealthProxy) return true;
	if (!g_origHealthProxy)
		g_origHealthProxy = *pProxy;
	*pProxy = &HookedHealthProxy;
	++g_healthProxyHooks;
	Log("hooked m_iHealth proxy on %s", className ? className : "?");
	return true;
}
// No Trace: only test the damaged object's direction against the Paint view.
// All HP candidates share one eye/angle sample; gun and melee keep their ranges.
static bool HpAimHitConfirm(void* ent, float maxDist, float minDot, HpAimCache& cache) {
	if (!cache.attempted) {
		cache.attempted = true;
		if (!LocalEyePos(cache.eye)) return false;
		float angles[3]{};
		EngGetViewAngles(angles);
		AngleVectors(angles[0], angles[1], cache.forward);
		cache.valid = true;
	}
	if (!cache.valid) return false;
	const float* o = (const float*)((const uint8_t*)ent + g_offOrigin);
	const float dx = o[0] - cache.eye[0], dy = o[1] - cache.eye[1], dz = o[2] + 40.f - cache.eye[2];
	const float len = sqrtf(dx * dx + dy * dy + dz * dz);
	if (!std::isfinite(len) || len < 1.f || len > maxDist) return false;
	const float dot = (dx * cache.forward[0] + dy * cache.forward[1] + dz * cache.forward[2]) / len;
	return std::isfinite(dot) && dot >= minDot;
}

// SI hit, world HP bar and damage numbers share this attributed HP update.
static void OnSiHealthDecreased(void* ent, int objectId, int oldHp, int newHp, bool gun, HpAimCache& aim) {
	if (objectId <= 0 || objectId > 64) return;
	if (!EntReadable(ent) || g_offOrigin < 0 || g_offOrigin > 0x4000) return;
	if (!PtrCommitted((uint8_t*)ent + g_offOrigin)) return;
	// Gun follow-ups still require the cheap cone; a bar lock is not ownership.
	if (gun && !HpAimHitConfirm(ent, 5000.f, 0.93f, aim)) return;
	const DWORD now = GetTickCount();
	const int dmgAmt = oldHp - newHp;
	auto showBar = [&]() {
		if (!g_optClientInfectedHp) return;
		PlayerInfo pi{};
		const int uid = EngPlayerInfo(objectId, &pi) && pi.userid > 0 ? pi.userid : 0;
		LocalPlayNotifySiHp(ent, objectId, newHp, uid);
	};
	const auto generation = SiDamageGeneration(objectId);
	const auto spawn = g_hpLifeSpawn[objectId].load(std::memory_order_acquire);
	const bool locked = s_localHit.Matches(objectId, ent, generation, spawn, now);
	if (!locked) {
		if (HitFeedbackThrottled(now) && !(g_optClientDmgNum || DamageKillHudNeedsSpecialDamage() || CfFeedbackWanted())) return;
		if (!gun && !HpAimHitConfirm(ent, 110.f, 0.90f, aim)) return;
		if (g_optClientInfectedHp)
			s_localHit = {objectId, ent, generation, now, spawn};
	}
	AttackTrackAirborneHit(ent, objectId);
	showBar(); // Notification alone never renews the lock.
	int zc = 0;
	if (g_offZombieClass >= 0 && g_offZombieClass <= 0x4000) {
		const int* pzc = (const int*)((const uint8_t*)ent + g_offZombieClass);
		if (PtrCommitted(pzc)) zc = *pzc;
	}
	// Tank hit+dmg owned by local m_checkpointDamageToTank when available.
	const bool tankCkpt = (zc == 8 && g_offCheckpointDamageToTank >= 0);
	if (!tankCkpt && !ListenDamageSourceAvailable(zc == 8 ? ListenDamageSource::Tank : ListenDamageSource::Special)) {
		ClientUxDmgOnSi(ent, objectId, dmgAmt, newHp);
		if (HitModeSiAllowed()) {
			const float* o = (const float*)((const uint8_t*)ent + g_offOrigin);
			HitFeedbackSiHit(o[0], o[1], o[2] + 40.f, gun && newHp > 1 ? objectId : 0);
		}
	}
	if (CfFeedbackWanted() && !tankCkpt
		&& !ListenDamageSourceAvailable(zc == 8 ? ListenDamageSource::Tank : ListenDamageSource::Special)
		&& (zc == 8 || (zc >= 1 && zc <= 6)))
		CfFeedbackEnqueue(1, CfFeedbackSiTarget(objectId), 100, 1, 0, zc == 8 ? 1 : zc + 2);
	if (HitFeedbackTakeDetectionLog()) {
		Log("si-hit hp id=%d gun=%d locked=%d tankCkpt=%d", objectId, gun ? 1 : 0, locked ? 1 : 0,
			tankCkpt ? 1 : 0);
	}
}

void DrainHpDropQueue() {
	HpDropJob tmp[kHpDropMax];
	HpAimCache aim{};
	EnterCriticalSection(&g_fxHpCs);
	int n = g_hpDropN;
	if (n > kHpDropMax) n = kHpDropMax;
	if (n > 0)
		memcpy(tmp, g_hpDrops, sizeof(HpDropJob) * (size_t)n);
	DiscardHpDropsLocked();
	LeaveCriticalSection(&g_fxHpCs);
	if (n <= 0) return;
	if (!g_engine || !EngInGame() || !SkeetoFeaturesOn() || !FeedbackLocalSurvivorActive())
		return;
	for (int i = 0; i < n; ++i) {
		const HpDropJob& j = tmp[i];
		if (j.epoch != g_feedbackQueueEpoch.load(std::memory_order_relaxed)) break;
		if ((DWORD)(GetTickCount() - j.sampledAt) > 400u) continue;
		if (j.localEnt != g_paintPawn.index.load(std::memory_order_relaxed)) continue;
		if (j.generation != g_hpEntityGeneration[j.objectId].load(std::memory_order_relaxed)) continue;
		if (j.hpSpawn != g_hpLifeSpawn[j.objectId].load(std::memory_order_acquire)) continue;
		void* e = EntGet(j.objectId);
		// Compare with the recv object captured at enqueue, not a second identical
		// lookup at drain. Pointer equality alone cannot prove a spawn serial.
		if (e != j.entity || !EntReadable(e)) continue;
		if (j.team >= 0 && g_offTeam >= 0 && g_offTeam <= 0x4000) {
			int* pt = (int*)((uint8_t*)e + g_offTeam);
			if (!PtrCommitted(pt) || *pt != j.team) continue;
		}
		if (HitModeSiAllowed() || g_optClientInfectedHp || (g_optClientDmgNum || DamageKillHudNeedsSpecialDamage()) || AttackAirborneTrackingWanted())
			OnSiHealthDecreased(e, j.objectId, j.oldHp, j.newHp, j.gun != 0, aim);
	}
}
struct FeedbackMeleeSample {
	int localEnt = 0;
	int weaponHandle = 0;
	int weaponKind = TW_None;
	bool prevLmb = false;
};
static FeedbackMeleeSample g_feedbackMeleeSample;

// Only an active survivor's melee swing / held chainsaw opens the window.
// Classify on full weapon-handle changes (including serial), never scan slots.
void SiHealthSampleMeleeWindow() {
	// fable5/1.4.6: entity Sample must not run on the Sleep worker.
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;
	const bool needMeleeWindow = NeedHealthProxyWorkLocal() || g_optClientInfectedHp || (g_optClientDmgNum || DamageKillHudNeedsSpecialDamage());
	if (!needMeleeWindow || !SkeetoFeaturesOn() || !FeedbackLocalSurvivorActive()) {
		if (g_feedbackMeleeSample.localEnt || s_localHit.slot || g_meleeAttackUntil.load(std::memory_order_relaxed)) {
			g_meleeAttackUntil = 0;
			s_localHit = {};
			g_feedbackMeleeSample = FeedbackMeleeSample{};
		}
		return;
	}
	const bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	const DWORD meleeUntil = g_meleeAttackUntil.load(std::memory_order_relaxed);
	if (meleeUntil && (LONG)(GetTickCount() - meleeUntil) > 0) g_meleeAttackUntil = 0;
	if (!lmb && !g_meleeAttackUntil.load(std::memory_order_relaxed)) {
		g_feedbackMeleeSample.prevLmb = false;
		return; // Idle input needs no entity or weapon query.
	}
	const int local = g_paintPawn.index.load(std::memory_order_relaxed);
	int handle = 0;
	EntRead(EntGet(local), g_offActiveWeapon, &handle);
	if (local != g_feedbackMeleeSample.localEnt || handle != g_feedbackMeleeSample.weaponHandle) {
		g_meleeAttackUntil = 0;
		g_feedbackMeleeSample.localEnt = local;
		g_feedbackMeleeSample.weaponHandle = handle;
		const int weapon = EntIndexFromHandle(handle);
		g_feedbackMeleeSample.weaponKind = weapon > 0
			? WeaponKindFromClass(EntNetClassName(weapon)) : TW_None;
	}
	const int kind = g_feedbackMeleeSample.weaponKind;
	if (g_paintGameUiVisible.load(std::memory_order_relaxed) || (g_menuVisible && !g_menuParked)) {
		g_meleeAttackUntil = 0;
	} else if (lmb && (kind == TW_Saw || (kind == TW_Melee && !g_feedbackMeleeSample.prevLmb))) {
		g_meleeAttackUntil = GetTickCount() + 400;
	}
	g_feedbackMeleeSample.prevLmb = lmb;
}

void SiHealthResetCombatCache() {
	AttackAttributionReset();
	s_localHit = {};
	g_feedbackMeleeSample = FeedbackMeleeSample{};
	g_hitDetectArmed = false;
	g_hitDetectEnableAt = GetTickCount() + 4000;
	HitFeedbackResetCommonHits();
	Log("recv-hit arm in 4s (hooks=%d orig=%p)", g_healthProxyHooks, (void*)g_origHealthProxy);
}
bool LocalPlayEntIsDead(void* ent) {
	if (!ent) return true;
	if (g_offLifeState >= 0 && g_offLifeState <= 0x4000) {
		// m_lifeState: 0=alive, 1=dying, 2=dead (byte on L4D2)
		if (*(uint8_t*)((uint8_t*)ent + g_offLifeState) != 0) return true;
	}
	if (g_offHealth >= 0 && g_offHealth <= 0x4000) {
		const int hp = *(int*)((uint8_t*)ent + g_offHealth);
		if (hp <= 0) return true;
	}
	return false;
}

static bool LocalPlayHpEntIsDead(void* ent) {
	if (LocalPlayEntIsDead(ent)) return true;
	// Tank's dying animation uses incapacitated HP before final player_death.
	return g_offZombieClass >= 0 && g_offZombieClass <= 0x4000
		&& *(int*)((uint8_t*)ent + g_offZombieClass) == 8
		&& g_offIsIncapacitated >= 0 && g_offIsIncapacitated <= 0x4000
		&& *(uint8_t*)((uint8_t*)ent + g_offIsIncapacitated) != 0;
}

float LocalPlayHeadLift(int zc) {
	switch (zc) {
	case 1: return 68.f;
	case 2: return 58.f;
	case 3: return 44.f;
	case 4: return 54.f;
	case 5: return 34.f;
	case 6: return 70.f;
	case 8: return 82.f;
	default: return 60.f;
	}
}

static void LocalPlayBuildGauge(int nowHp, int maxHp, const wchar_t* name) {
	if (maxHp < 1) maxHp = 1;
	if (nowHp < 0) nowHp = 0;
	s_hpBar.health = nowHp;
	s_hpBar.maximum = maxHp;
	s_hpBar.shownAt = GetTickCount();
	wcsncpy(s_hpBar.name, name ? name : UiText(UiId::Text_b1024cf3, L"特感"), 31);
	s_hpBar.name[31] = 0;
}

static void LocalPlayMarkSiDead(int uid, int ent) {
	if (ent < 1 || ent > 64) return;
	if (uid > 0 && g_hpLifeUid[ent].load(std::memory_order_relaxed) != uid) return;
	g_hpLifeDead[ent].store(true, std::memory_order_release);
	if (ent == s_hpBar.slot) s_hpBar = {};
}

static void LocalPlayNotifySiHp(void* ent, int objectId, int newHp, int userid) {
	if (!g_optClientInfectedHp) return;
	if (!ent || objectId < 1 || objectId > 64) return;
	RetryMissingPlayerNetvars();
	if (newHp < 0) newHp = 0;
	if (newHp > kSiHpLimit || userid <= 0) return;
	const int oldUid = g_hpLifeUid[objectId].load(std::memory_order_relaxed);
	if (oldUid != userid) {
		g_hpLifeDead[objectId].store(false, std::memory_order_relaxed);
		g_hpLifeUid[objectId].store(userid, std::memory_order_release);
	}
	const unsigned spawn = g_hpLifeSpawn[objectId].load(std::memory_order_acquire);
	if (oldUid != userid || g_hpEntity[objectId] != ent || g_hpSeenSpawn[objectId] != spawn) {
		g_hpEntity[objectId] = ent;
		g_hpSeenSpawn[objectId] = spawn;
		g_hpMax[objectId] = 0;
		g_hpZc[objectId] = 0;
		if (s_hpBar.slot == objectId) s_hpBar = {};
	}
	// A corpse health reset is not a new life. Only spawn/user identity clears death.
	if (g_hpLifeDead[objectId].load(std::memory_order_acquire)) return;
	if (newHp <= 0 || LocalPlayHpEntIsDead(ent)) {
		LocalPlayMarkSiDead(userid, objectId);
		return;
	}
	// Several queued drops may be older than this Paint's snapshot. Never let an
	// older, larger sample refill the gauge or falsely latch a living SI as dead.
	if (g_offHealth >= 0 && g_offHealth <= 0x4000) {
		const int currentHp = *(int*)((uint8_t*)ent + g_offHealth);
		if (currentHp > 0 && currentHp <= kSiHpLimit && currentHp < newHp) newHp = currentHp;
	}
	// Apply the refill guard before BuildGauge can overwrite the previous value.
	// A positive increase alone may be a server heal; it is not proof of death.
	if (s_hpBar.slot == objectId && s_hpBar.health > 0 && newHp > s_hpBar.health) {
		s_hpBar = {};
		return;
	}
	const int zc = (g_offZombieClass >= 0) ? *(int*)((uint8_t*)ent + g_offZombieClass) : 0;
	if (g_hpZc[objectId] != zc) {
		g_hpZc[objectId] = zc;
		g_hpMax[objectId] = 0;
	}
	int entMax = (g_offMaxHealth >= 0) ? *(int*)((uint8_t*)ent + g_offMaxHealth) : 0;
	if (entMax < 1 || entMax > kSiHpLimit) entMax = 0;
	if (entMax >= 1)
		g_hpMax[objectId] = entMax;
	else if (newHp > g_hpMax[objectId])
		g_hpMax[objectId] = newHp;
	if (g_hpMax[objectId] < 1)
		g_hpMax[objectId] = newHp > 0 ? newHp : 1;
	if (newHp > g_hpMax[objectId])
		g_hpMax[objectId] = newHp;
	static constexpr UiTextList<9> kZcName = {{
		{UiId::Text_b1024cf3, L"特感"},
		{UiId::Count, L"Smoker"},
		{UiId::Count, L"Boomer"},
		{UiId::Count, L"Hunter"},
		{UiId::Count, L"Spitter"},
		{UiId::Count, L"Jockey"},
		{UiId::Count, L"Charger"},
		{UiId::Count, L"Witch"},
		{UiId::Count, L"Tank"}
	}};
	const wchar_t* name = (zc >= 0 && zc <= 8) ? kZcName[zc] : UiText(UiId::Text_b1024cf3, L"特感");
	s_hpBar.slot = objectId;
	s_hpBar.userId = userid;
	s_hpBar.pawn = ent;
	s_hpBar.spawn = spawn;
	s_hpBar.zombieClass = zc;
	LocalPlayBuildGauge(newHp, g_hpMax[objectId], name);
}

void SiHealthOnPlayerSpawn(int userId, int slot) {
	if (userId <= 0) return;
	if (slot >= 1 && slot <= 64) {
		// Floating numbers and hit attribution also run with the bar off.
		g_hpEntityGeneration[slot].fetch_add(1, std::memory_order_relaxed);
		if (!g_optClientInfectedHp) return;
		// Keep a confirmed binding only for a returning user. Paint will
		// establish any new identity after checking the current pawn.
		if (g_hpLifeUid[slot].load(std::memory_order_relaxed) != userId)
			g_hpLifeUid[slot].store(0, std::memory_order_relaxed);
		g_hpLifeDead[slot].store(false, std::memory_order_relaxed);
		g_hpLifeSpawn[slot].fetch_add(1, std::memory_order_release);
		return;
	}
	// During a global disable or before slot resolution, only an already
	// tracked user can be matched. Do not query the engine from this path.
	if (!g_optClientInfectedHp) return;
	for (int i = 1; i <= 64; ++i) {
		if (g_hpLifeUid[i].load(std::memory_order_relaxed) != userId) continue;
		g_hpLifeDead[i].store(false, std::memory_order_relaxed);
		g_hpLifeSpawn[i].fetch_add(1, std::memory_order_release);
	}
}

void SiHealthOnPlayerDeath(void* ev) {
	if (!g_optClientInfectedHp) return;
	const int uid = EvInt(ev, "userid");
	if (uid <= 0) return;
	const int ent = EvInt(ev, "entityid");
	if (ent >= 1 && ent <= 64) {
		int empty = 0;
		g_hpLifeUid[ent].compare_exchange_strong(empty, uid, std::memory_order_release);
	}
	for (int i = 1; i <= 64; ++i) {
		if (g_hpLifeUid[i].load(std::memory_order_relaxed) == uid)
			g_hpLifeDead[i].store(true, std::memory_order_release);
	}
}

void SiHealthResetLives() {
	memset(g_hpMax, 0, sizeof(g_hpMax));
	memset(g_hpEntity, 0, sizeof(g_hpEntity));
	memset(g_hpSeenSpawn, 0, sizeof(g_hpSeenSpawn));
	for (int i = 1; i <= 64; ++i) {
		g_hpLifeUid[i].store(0, std::memory_order_relaxed);
		g_hpLifeSpawn[i].store(0, std::memory_order_relaxed);
		g_hpLifeDead[i].store(false, std::memory_order_relaxed);
	}
	memset(g_hpZc, 0, sizeof(g_hpZc));
	s_hpBar = {};
	s_localHit = {};
}

void SiHealthToggleInfectedHp() {
	g_optClientInfectedHp = !g_optClientInfectedHp;
	if (!g_optClientInfectedHp) SiHealthResetLives();
}

bool SiHealthBarCovers(int slot) {
	return g_optClientInfectedHp && slot == s_hpBar.slot && s_hpBar.Active(GetTickCount());
}

TankFocus SiHealthTankFocus(int slot, const void* pawn, DWORD now) {
	if (slot != s_hpBar.slot && slot != s_localHit.slot) return TankFocus::None;
	if (g_hpLifeDead[slot].load(std::memory_order_acquire)) return TankFocus::None;
	const unsigned spawn = g_hpLifeSpawn[slot].load(std::memory_order_acquire);
	if (slot == s_hpBar.slot && pawn == s_hpBar.pawn && s_hpBar.zombieClass == 8
		&& s_hpBar.Active(now) && spawn == s_hpBar.spawn
		&& g_hpLifeUid[slot].load(std::memory_order_relaxed) == s_hpBar.userId)
		return TankFocus::HealthBar;
	if (s_localHit.slot == slot && s_localHit.Matches(slot, pawn, SiDamageGeneration(slot), spawn, now))
		return TankFocus::RecentHit;
	return TankFocus::None;
}

void SiHealthInfectedHpPaint() {
	if (!g_optClientInfectedHp) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	HudStatusEnsureFont();
	if (!g_hudFont) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	if (!s_hpBar.slot) return;
	if (!s_hpBar.Active(GetTickCount())) {
		s_hpBar = {};
		return;
	}

	float world[3]{};
	bool have = false;
	if (s_hpBar.slot >= 1 && s_hpBar.slot <= 64 && g_offOrigin >= 0 && g_offOrigin <= 0x4000) {
		void* e = EntGet(s_hpBar.slot);
		if (!EntReadable(e) || e != s_hpBar.pawn
			|| g_hpLifeUid[s_hpBar.slot].load(std::memory_order_relaxed) != s_hpBar.userId
			|| g_hpLifeSpawn[s_hpBar.slot].load(std::memory_order_acquire) != s_hpBar.spawn) {
			s_hpBar = {};
			return;
		}
		if (g_hpLifeDead[s_hpBar.slot].load(std::memory_order_acquire)) {
			s_hpBar = {};
			return;
		}
		PlayerInfo pi{};
		if (!EngPlayerInfo(s_hpBar.slot, &pi) || pi.userid != s_hpBar.userId) {
			s_hpBar = {};
			return;
		}
		if (g_offTeam >= 0 && *(int*)((uint8_t*)e + g_offTeam) != 3) {
			s_hpBar = {};
			return;
		}
		if (LocalPlayHpEntIsDead(e)) {
			LocalPlayMarkSiDead(s_hpBar.userId, s_hpBar.slot);
			return;
		}
		if (g_offHealth >= 0) {
			int hp = *(int*)((uint8_t*)e + g_offHealth);
			if (hp >= 0 && hp <= kSiHpLimit) {
				// Never refill this sample; only explicit death state latches the life.
				if (s_hpBar.health > 0 && hp > s_hpBar.health) {
					s_hpBar = {};
					return;
				}
				s_hpBar.health = hp;
			}
			if (hp <= 0) { LocalPlayMarkSiDead(s_hpBar.userId, s_hpBar.slot); return; }
		}
		float* o = (float*)((uint8_t*)e + g_offOrigin);
		world[0] = o[0]; world[1] = o[1]; world[2] = o[2];
		float lift = LocalPlayHeadLift(s_hpBar.zombieClass);
		if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000) {
			float* vo = (float*)((uint8_t*)e + g_offViewOffset);
			if (vo[2] > 20.f && vo[2] < 120.f)
				lift = vo[2] + 2.f;
		}
		// Tank is much taller than the regular SI view offset suggests. Apply the
		// extra clearance only to this HP bar, without moving stagger/world notices.
		if (s_hpBar.zombieClass == 8) lift += 18.f;
		else if (s_hpBar.zombieClass == 6) lift += 8.f;
		world[2] += lift;
		have = true;
	}
	if (!have) return;

	float sx = 0.f, sy = 0.f;
	WorldHudScale scale;
	if (!WorldHudProject(world, &sx, &sy, sw, sh, scale)) return;

	const int barW = scale.Px(78);
	const int barH = scale.Px(7);
	const int x0 = (int)(sx - barW * 0.5f);
	const int y0 = (int)(sy - scale.Px(14));
	if (x0 < -40 || y0 < -40 || x0 > sw || y0 > sh) return;

	int maxHp = s_hpBar.maximum > 0 ? s_hpBar.maximum : 1;
	int nowHp = s_hpBar.health;
	if (nowHp < 0) nowHp = 0;
	if (nowHp > maxHp) nowHp = maxHp;
	const float t = (float)nowHp / (float)maxHp;
	int fill = (int)(barW * t + 0.5f);
	if (fill < 0) fill = 0;
	if (fill > barW) fill = barW;

	int fr = 70, fg = 210, fb = 90;
	if (t <= 0.25f) { fr = 230; fg = 55; fb = 55; }
	else if (t <= 0.5f) { fr = 240; fg = 190; fb = 50; }

	SurfColor(0, 0, 0, 160);
	SurfFill(x0 - 2, y0 - 2, x0 + barW + 2, y0 + barH + 2);
	SurfColor(35, 35, 35, 220);
	SurfFill(x0, y0, x0 + barW, y0 + barH);
	if (fill > 0) {
		SurfColor(fr, fg, fb, 235);
		SurfFill(x0, y0, x0 + fill, y0 + barH);
	}
	SurfColor(255, 255, 255, 40);
	SurfFill(x0, y0, x0 + barW, y0 + 1);

	if (!g_optClientInfectedHpCompact) {
		wchar_t label[64]{};
		swprintf_s(label, 64, L"%s  %d/%d", s_hpBar.name, nowHp, maxHp);
		int height = g_hudFontTall > 0 ? g_hudFontTall : 12;
		unsigned long font = g_hudFont;
		if (scale.factor != 1.f) {
			int line = 0;
			if (auto scaled = SurfAcquireWorldNamesFont(scale.NamePx(height), &line)) {
				font = scaled;
				height = line;
			}
		}
		const int tw = SurfTextWFont(font, label);
		const int tx = (int)(sx - tw * 0.5f);
		const int ty = y0 - (height + 2);
		SurfTextAt(font, tx, ty, RGB(255, 245, 220), label);
	}
}
