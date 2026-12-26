#include "clientux/combat/skeeto_attack_attribution.h"
#include "settings/skeeto_clientux_settings.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "hud/satellite/skeeto_hud.h"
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
	const int k = TeamHudWepKind(EntNetClassName(idx));
	return k == TW_Melee || k == TW_Saw;
}

void AttackClearAirborneHits() {
	memset(g_localAirHitAt, 0, sizeof(g_localAirHitAt));
}

void AttackAttributionReset() {
	g_meleeKillUid = 0;
	g_meleeKillAt = 0;
	g_meleeAttackUntil = 0;
	g_lastLocalGunImpactAt = 0;
	AttackClearAirborneHits();
}

// Called on Paint after HP attribution; only the damaged slot and its ability
// are read. No dependence on the unavailable client hurt events.
void AttackTrackAirborneHit(void* e, int victim) {
	if (!WorldNoticeAirborneTrackingWanted()) return;
	if (victim <= 0 || victim >= 65 || g_offFlags < 0 || g_offFlags > 0x4000) return;
	if (!EntReadable(e)) return;
	int zombieClass = 0;
	if (g_offZombieClass >= 0 && g_offZombieClass <= 0x4000) {
		const int* zc = (const int*)((const uint8_t*)e + g_offZombieClass);
		if (!PtrCommitted(zc) || *zc != 3) return; // Hunter only; Jockey uses the height sample.
		zombieClass = *zc;
	}
	const int* flags = (const int*)((const uint8_t*)e + g_offFlags);
	if (!PtrCommitted(flags)) return;
	const bool attackAirborne = ((*flags & 1) == 0) && WorldNoticeReadAttackLeap(e, zombieClass);
	g_localAirHitAt[victim] = attackAirborne ? GetTickCount() : 0;
}

bool VictimWasAirborne(int ve, bool jockey, bool useLocalHit) {
	if (jockey) return WorldNoticeJockeyHighEnough(ve);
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
		return WorldNoticeReadAttackLeap(victim, 3) || recentAttackAirHit;
	if (g_offFlags < 0 || g_offFlags > 0x4000)
		return recentAttackAirHit;
	const int* flags = (const int*)((const uint8_t*)victim + g_offFlags);
	if (!PtrCommitted(flags)) return recentAttackAirHit;
	// A confirmed live ground contact cancels a preceding sample.  While still
	// airborne, accept the live attack state or the very recent hurt snapshot in
	// case the death transition already cleared that state before player_death.
	if ((*flags & 1) != 0) return false;
	return WorldNoticeReadAttackLeap(victim, 3) || recentAttackAirHit;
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
