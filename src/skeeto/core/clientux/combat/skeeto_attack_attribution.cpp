#include "shared/skeeto_weapon_kind.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/helpers/skeeto_engine_trace.h"
#include "bus/skeeto_feature_gate.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "settings/skeeto_clientux_settings.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "chapstats/skeeto_chapstats_events.h"
#include "hud/world/skeeto_world_notice.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_event_player.h"
#include "bus/helpers/skeeto_memread.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_trace_types.h"
#include "clientux/system/skeeto_script_extras_externs.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include <cmath>
#include <cstring>

// Replicated health has no attacker ID. Paint samples the melee window and local
// impact events update the gun timestamp. Recv reads these without engine calls.
std::atomic<DWORD> g_meleeAttackUntil{0};
std::atomic<DWORD> g_lastLocalGunImpactAt{0};
static DWORD g_localAirHitAt[65]{};
static DWORD g_meleeKillAt = 0;
static int g_meleeKillUid = 0;

// Recv only reads the Paint snapshot; no engine calls on the producer path.
bool FeedbackLocalSurvivorActive() {
	return g_paintInGame.load(std::memory_order_relaxed)
		&& !g_paintLoading.load(std::memory_order_relaxed)
		&& g_dbgLocalEnt.load(std::memory_order_relaxed) > 0
		&& g_dbgLifeState.load(std::memory_order_relaxed) == 0
		&& g_dbgLocalTeam.load(std::memory_order_relaxed) == 2
		&& g_dbgObsMode.load(std::memory_order_relaxed) == 0;
}

bool IsLocalAttacker(void* ev) {
	if (!ev) return false;
	if (g_localUserId <= 0)
		RefreshLocalUserId();
	int local = EngLocal();
	int atkUid = EvInt(ev, "attacker");
	int atkEntId = EvInt(ev, "attackerentid");

	if (atkUid > 0 && g_localUserId > 0 && atkUid == g_localUserId)
		return true;
	if (local > 0 && atkUid > 0 && EngPlayerForUserID(atkUid) == local)
		return true;
	if (local > 0 && atkEntId > 0 && atkEntId == local)
		return true;
	return false;
}

bool HitFeedbackBossActiveAttack(DWORD now) {
	if (!g_optBossHitActiveOnly) return true;
	const DWORD impact = g_lastLocalGunImpactAt.load(std::memory_order_relaxed);
	const DWORD melee = g_meleeAttackUntil.load(std::memory_order_relaxed);
	return (impact && now - impact < 180u) || (melee && static_cast<LONG>(melee - now) >= 0);
}

void AttackOnMeleeKill(void* ev) {
	if (!ev) return;
	RefreshLocalUserId();
	const int uid = EvInt(ev, "userid", 0);
	if (uid <= 0) return;
	// Stamp every networked melee_kill (teammate too) for EventWeaponIsMelee.
	g_meleeKillAt = GetTickCount();
	g_meleeKillUid = uid;
}

static bool IsMeleeWeaponName(const char* w) {
	if (!w || !w[0]) return false;
	if (!_stricmp(w, "melee") || !_stricmp(w, "weapon_melee") || !_stricmp(w, "chainsaw")
		|| !_stricmp(w, "weapon_chainsaw"))
		return true;
	if (strstr(w, "melee") || strstr(w, "Melee")) return true;
	static const char* kMelee[] = {
		"katana", "fireaxe", "machete", "crowbar", "cricket_bat", "baseball_bat",
		"electric_guitar", "frying_pan", "golfclub", "pitchfork", "shovel",
		"tonfa", "knife", "riotshield", "guitar", "pan", "bat",
		nullptr
	};
	for (int i = 0; kMelee[i]; ++i) {
		if (!_stricmp(w, kMelee[i]))
			return true;
	}
	return false;
}

// Prefer networked melee_kill stamp; infected_death often lacks a usable weapon string.
bool EventWeaponIsMelee(void* ev) {
	const DWORD nowMk = GetTickCount();
	if (g_meleeKillAt && (nowMk - g_meleeKillAt) < 250u && g_meleeKillUid > 0) {
		int atk = EvInt(ev, "attacker", 0);
		if (atk <= 0) atk = EvInt(ev, "userid", 0);
		if (atk > 0 && atk == g_meleeKillUid)
			return true;
	}
	const char* wpn = EvStr(ev, "weapon");
	// Only an absent weapon field should consult the currently held weapon.
	if (wpn && wpn[0]) return IsMeleeWeaponName(wpn);
	if (g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000)
		return false;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me)) return false;
	int* ph = (int*)((uint8_t*)me + g_offActiveWeapon);
	if (!PtrCommitted(ph)) return false;
	const int idx = EntIndexFromHandle(*ph);
	if (idx <= 0) return false;
	const int k = WeaponKindFromClass(EntNetClassName(idx));
	return k == TW_Melee || k == TW_Saw;
}

static void AttackClearAirborneHits() {
	memset(g_localAirHitAt, 0, sizeof(g_localAirHitAt));
}

void AttackAttributionReset() {
	g_meleeKillUid = 0;
	g_meleeKillAt = 0;
	g_meleeAttackUntil = 0;
	g_lastLocalGunImpactAt = 0;
	AttackClearAirborneHits();
}

static DWORD g_chargerChargeUntil[65]{}; // event-driven Level window; no entity polling

// One fresh, height-qualified Paint sample per slot, keyed to the player userid.
// rideUntil covers the brief window where death clears m_jockeyVictim before the
// kill/feedback consumer reads airborne state.
struct JockeyHeightSample { DWORD at; int uid; float floorZ; DWORD rideUntil; };
static JockeyHeightSample g_jockeyHeightSamples[65]{};
static SRWLOCK g_jockeyHeightLock = SRWLOCK_INIT;
static constexpr DWORD kJockeySampleIntervalMs = 25;
static constexpr DWORD kJockeySampleMaxAgeMs = 60;
static constexpr DWORD kJockeyRideLatchMs = 200;
static constexpr float kJockeyMinHeight = 15.f;

void AttackClearJockeyHeight(int slot) {
	if (slot <= 0 || slot >= 65) return;
	AcquireSRWLockExclusive(&g_jockeyHeightLock);
	g_jockeyHeightSamples[slot] = {};
	ReleaseSRWLockExclusive(&g_jockeyHeightLock);
}

void AttackClearMovement() {
	AcquireSRWLockExclusive(&g_jockeyHeightLock);
	memset(g_jockeyHeightSamples, 0, sizeof(g_jockeyHeightSamples));
	ReleaseSRWLockExclusive(&g_jockeyHeightLock);
	AttackClearAirborneHits();
	memset(g_chargerChargeUntil, 0, sizeof(g_chargerChargeUntil));
}

bool AttackAirborneTrackingWanted() {
	// CS2 kill-feed gold Airshot rows reuse the same verified airborne stamps.
	return g_optWorldMeleeSkeet || g_optWorldSkeet || (g_optElim || HudSuitePartEnabled(HudPartKills)) || g_optKillFx
		|| ChapStatsSpecialTrackWanted()
		|| (g_optKillFeed && g_optKillFeedStyle == 1);
}

bool AttackChargerTrackingWanted() {
	// CS2 kill-feed Charge Break rows reuse the charge-window tracker.
	return g_optWorldLevel || g_optKillFx || ChapStatsSpecialTrackWanted()
		|| (g_optKillFeed && g_optKillFeedStyle == 1);
}

void AttackClearUnusedTrackers() {
	if (!AttackAirborneTrackingWanted())
		AttackClearAirborneHits();
	if (!AttackChargerTrackingWanted())
		memset(g_chargerChargeUntil, 0, sizeof(g_chargerChargeUntil));
}

// Both callers check EntReadable in this callback before reading the Hunter.
static bool ReadHunterLeap(void* ent) {
	// Hunter's actual flight boolean lives on its replicated CLunge ability.
	// Read the damaged/victim ability on attributed HP drops or death, not a scan.
	if (g_offCustomAbility >= 0 && g_offCustomAbility <= 0x4000) {
		const int* handle = (const int*)((const uint8_t*)ent + g_offCustomAbility);
		if (PtrCommitted(handle)) {
			const int abilityIndex = EntIndexFromHandle(*handle);
			void* ability = abilityIndex > 0 ? EntGet(abilityIndex) : nullptr;
			if (EntReadable(ability) && g_offIsLunging >= 0 && g_offIsLunging <= 0x4000) {
				const unsigned char* active =
					(const unsigned char*)((const uint8_t*)ability + g_offIsLunging);
				if (PtrCommitted(active) && *active != 0) return true;
			}
		}
	}
	// Conservative Hunter-only fallback for client builds where CLunge is not
	// exposed.
	if (g_offIsAttemptingToPounce >= 0
		&& g_offIsAttemptingToPounce <= 0x4000) {
		const unsigned char* active =
			(const unsigned char*)((const uint8_t*)ent + g_offIsAttemptingToPounce);
		return PtrCommitted(active) && *active != 0;
	}
	return false;
}

// Riding a survivor keeps the Jockey off world geometry; that must not count as a skeet.
static bool JockeyIsRidingSurvivor(void* jockey) {
	if (!jockey || g_offJockeyVictim < 0 || g_offJockeyVictim > skmem::kEntFieldMaxOff) return false;
	int handle = 0;
	if (!skmem::Copy(&handle, static_cast<const uint8_t*>(jockey) + g_offJockeyVictim, sizeof(handle)))
		return false;
	return EntIndexFromHandle(handle) > 0;
}

static bool JockeyFootprintClearsGround(const float (&feet)[3], void* jockey, float& floorZ) {
	constexpr float depth = 48.f;
	floorZ = feet[2] - depth;
	// Include nearby support at ledges, and solid props/platforms as well as world geometry.
	constexpr float offsets[][2] = {{0, 0}, {10, 0}, {-10, 0}, {0, 10}, {0, -10}};
	constexpr unsigned groundMask = kContentsSolid | kContentsMoveable | kContentsWindow
		| kContentsMonster | 0x10000u; // CONTENTS_PLAYERCLIP
	for (const auto& offset : offsets) {
		const float start[] = {feet[0] + offset[0], feet[1] + offset[1], feet[2] + 2.f};
		const float end[] = {start[0], start[1], feet[2] - depth};
		TraceResultPod trace{};
		if (!EngTraceLine(start, end, groundMask, jockey, &trace)
			|| trace.startsolid || trace.allsolid
			|| !(trace.fraction >= 0.f && trace.fraction <= 1.f))
			return false;
		const float surfaceZ = start[2] - trace.fraction * (depth + 2.f);
		if (surfaceZ > floorZ) floorZ = surfaceZ;
		if (feet[2] - floorZ < kJockeyMinHeight) return false;
	}
	return true;
}

void AttackSampleJockeyHeight() {
	if (!g_paintInGame.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !(AttackAirborneTrackingWanted() || (g_optParry && (g_optParrySkeet || g_optParryMeleeSkeet))))
		return;
	static DWORD lastSample = 0;
	const DWORD now = GetTickCount();
	if (now - lastSample < kJockeySampleIntervalMs) return;
	lastSample = now;
	const auto validOffset = [](int off) { return off >= 0 && off <= skmem::kEntFieldMaxOff; };
	if (!validOffset(g_offTeam) || !validOffset(g_offZombieClass) || !validOffset(g_offLifeState)
		|| !validOffset(g_offFlags) || !validOffset(g_offOrigin))
		return;
	for (int slot = 1; slot < 65; ++slot) {
		void* entity = EntGet(slot);
		const auto* bytes = static_cast<const uint8_t*>(entity);
		int team = 0, zombieClass = 0, flags = 0;
		unsigned char life = 0;
		if (!entity || !skmem::Copy(&team, bytes + g_offTeam, sizeof(team)) || team != 3
			|| !skmem::Copy(&zombieClass, bytes + g_offZombieClass, sizeof(zombieClass)) || zombieClass != 5
			|| EntNetDormant(slot) || !skmem::Copy(&life, bytes + g_offLifeState, sizeof(life)))
			continue;
		// Death may already have arrived in the entity update; keep the last live
		// sample briefly for the corresponding death event, not for a respawn.
		if (life != 0) continue;
		float feet[3]{};
		if (!skmem::Copy(&flags, bytes + g_offFlags, sizeof(flags)) || (flags & 1)
			|| !skmem::Copy(feet, bytes + g_offOrigin, sizeof(feet))
			|| !std::isfinite(feet[0]) || !std::isfinite(feet[1]) || !std::isfinite(feet[2])) {
			AttackClearJockeyHeight(slot);
			continue;
		}
		PlayerInfo player{};
		if (!EngPlayerInfo(slot, &player) || player.userid <= 0) {
			AttackClearJockeyHeight(slot);
			continue;
		}
		// Drop any prior airborne sample while attached; ride kills are not skeets.
		if (JockeyIsRidingSurvivor(entity)) {
			AcquireSRWLockExclusive(&g_jockeyHeightLock);
			g_jockeyHeightSamples[slot] = {0, player.userid, 0.f, now + kJockeyRideLatchMs};
			ReleaseSRWLockExclusive(&g_jockeyHeightLock);
			continue;
		}
		float floorZ = 0.f;
		if (!JockeyFootprintClearsGround(feet, entity, floorZ)) {
			AttackClearJockeyHeight(slot);
			continue;
		}
		AcquireSRWLockExclusive(&g_jockeyHeightLock);
		g_jockeyHeightSamples[slot] = {now, player.userid, floorZ, 0};
		ReleaseSRWLockExclusive(&g_jockeyHeightLock);
	}
}

bool AttackJockeyHighEnough(int slot, int uid) {
	if (slot <= 0 || slot >= 65) return false;
	const DWORD now = GetTickCount();
	AcquireSRWLockShared(&g_jockeyHeightLock);
	const JockeyHeightSample sample = g_jockeyHeightSamples[slot];
	ReleaseSRWLockShared(&g_jockeyHeightLock);
	void* entityPtr = EntGet(slot);
	if (JockeyIsRidingSurvivor(entityPtr)) return false;
	if (sample.uid <= 0) return false;
	if (sample.rideUntil && (LONG)(sample.rideUntil - now) > 0) return false;
	if (!sample.at || now - sample.at > kJockeySampleMaxAgeMs) return false;
	// If the entity is still live and has already landed, do not use a sample
	// from the preceding Paint. Post-death flags are not reliable ground evidence.
	const auto* entity = static_cast<const uint8_t*>(entityPtr);
	unsigned char life = 0;
	int flags = 0;
	if (entity && g_offLifeState >= 0 && g_offLifeState <= skmem::kEntFieldMaxOff
		&& g_offFlags >= 0 && g_offFlags <= skmem::kEntFieldMaxOff
		&& skmem::Copy(&life, entity + g_offLifeState, sizeof(life)) && life == 0
		&& skmem::Copy(&flags, entity + g_offFlags, sizeof(flags)) && (flags & 1))
		return false;
	// A descending Jockey may have crossed the threshold since the last Paint.
	float feet[3]{};
	if (entity && g_offOrigin >= 0 && g_offOrigin <= skmem::kEntFieldMaxOff
		&& skmem::Copy(feet, entity + g_offOrigin, sizeof(feet)) && std::isfinite(feet[2])
		&& feet[2] - sample.floorZ < kJockeyMinHeight)
		return false;
	if (uid <= 0) {
		PlayerInfo player{};
		if (!EngPlayerInfo(slot, &player)) return false;
		uid = player.userid;
	}
	return uid == sample.uid;
}

void AttackOnChargerCharge(void* ev, bool started) {
	if (!SkeetoFeaturesOn() || !ev) return;
	const int charger = EventPlayerSlot(ev, "userid", "attacker");
	if (charger <= 0 || charger >= 65) return;
	const DWORD now = GetTickCount();
	// charge_end can precede player_death in the same attack; retain a tiny grace window.
	g_chargerChargeUntil[charger] = started ? now + 8000u : now + 450u;
}

bool AttackChargeWindow(int ent) {
	return ent > 0 && ent < 65 && g_chargerChargeUntil[ent]
		&& GetTickCount() <= g_chargerChargeUntil[ent];
}

bool AttackWasCharging(int ent) {
	return AttackChargerTrackingWanted() && AttackChargeWindow(ent);
}

// Called on Paint after HP attribution; only the damaged slot and its ability
// are read. No dependence on the unavailable client hurt events.
void AttackTrackAirborneHit(void* e, int victim) {
	if (!AttackAirborneTrackingWanted()) return;
	if (victim <= 0 || victim >= 65 || g_offFlags < 0 || g_offFlags > 0x4000) return;
	if (!EntReadable(e)) return;
	const bool haveClass = g_offZombieClass >= 0 && g_offZombieClass <= 0x4000;
	if (haveClass) {
		const int* zc = (const int*)((const uint8_t*)e + g_offZombieClass);
		if (!PtrCommitted(zc) || *zc != 3) return; // Hunter only; Jockey uses the height sample.
	}
	const int* flags = (const int*)((const uint8_t*)e + g_offFlags);
	if (!PtrCommitted(flags)) return;
	const bool attackAirborne = ((*flags & 1) == 0) && haveClass && ReadHunterLeap(e);
	g_localAirHitAt[victim] = attackAirborne ? GetTickCount() : 0;
}

bool VictimWasAirborne(int ve, bool jockey, bool useLocalHit) {
	if (jockey) return AttackJockeyHighEnough(ve);
	if (ve <= 0 || ve >= 65) return false;
	const DWORD now = GetTickCount();
	const bool recentAttackAirHit = useLocalHit && g_localAirHitAt[ve] != 0
		&& (now - g_localAirHitAt[ve] <= 250u);
	void* victim = EntGet(ve);
	if (!EntReadable(victim) || g_offLifeState < 0 || g_offLifeState > 0x4000)
		return recentAttackAirHit;
	const unsigned char* lifeState = (const unsigned char*)victim + g_offLifeState;
	if (!PtrCommitted(lifeState) || *lifeState != 0)
		// Hunter death can clear live flags before player_death reaches us; prefer
		// its ability state or the preceding qualified hurt snapshot.
		return ReadHunterLeap(victim) || recentAttackAirHit;
	if (g_offFlags < 0 || g_offFlags > 0x4000)
		return recentAttackAirHit;
	const int* flags = (const int*)((const uint8_t*)victim + g_offFlags);
	if (!PtrCommitted(flags)) return recentAttackAirHit;
	// A confirmed live ground contact cancels a preceding sample.  While still
	// airborne, accept the live attack state or the very recent hurt snapshot in
	// case the death transition already cleared that state before player_death.
	if ((*flags & 1) != 0) return false;
	return ReadHunterLeap(victim) || recentAttackAirHit;
}

bool VictimWasAirborne(int ve, bool jockey) {
	return VictimWasAirborne(ve, jockey, true);
}

// Called after kill feed and chapter stats have read the same victim.
bool ConsumeAirborneKill(int ve, bool jockey) {
	const bool result = VictimWasAirborne(ve, jockey);
	if (ve > 0 && ve < 65) g_localAirHitAt[ve] = 0;
	return result;
}
