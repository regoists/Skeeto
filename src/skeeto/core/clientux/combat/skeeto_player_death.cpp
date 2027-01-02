#include "clientux/combat/skeeto_player_death.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "chapstats/skeeto_chapstats_events.h"
#include "chapstats/skeeto_chapstats_roster.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "clientux/combat/skeeto_damage_events_queue.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "clientux/combat/skeeto_stagger_hud.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_script_extras.h"
#include "clientux/system/skeeto_script_extras_externs.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "hud/world/skeeto_corpse_mark.h"
#include "hud/world/skeeto_rescue_notice.h"
#include "hud/world/skeeto_tank_rock_notice.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "settings/skeeto_chapstats_settings.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "shared/skeeto_runtime.h"
#include "tab/skeeto_tab_board.h"
#include <cstring>

static int g_deathLogLeft = 80;
static int g_skipLogLeft = 40;

// The checkpoint owns local Tank kills. In all-deaths mode the event still
// owns remote credits. Local player_death marks dirty with its SI counters.
static void CreditTankDeath(int uid, bool local, ElimTankSource source) {
	if (g_elimTankMode != 1 && !local) return;
	if (ElimTankEventIsDup(uid, source) || (local && CkptZombieKillsReady())) return;
	g_elimTank.fetch_add(1, std::memory_order_relaxed);
	if (!local || source == ElimTankSource::TankKilled) ElimPersistMarkChanged();
}

// The combat path matches exact server class names. KillFeed also recognizes
// case-insensitive display names, which must not enable SI damage confirmation.
enum class DeathKind { Other, Hunter, Jockey, Charger, Tank, OtherSpecial };

static DeathKind DeathVictim(const char* name) {
	if (!strcmp(name, "Hunter")) return DeathKind::Hunter;
	if (!strcmp(name, "Jockey")) return DeathKind::Jockey;
	if (!strcmp(name, "Charger")) return DeathKind::Charger;
	if (!strcmp(name, "Tank")) return DeathKind::Tank;
	if (!strcmp(name, "Smoker") || !strcmp(name, "Boomer") || !strcmp(name, "Spitter"))
		return DeathKind::OtherSpecial;
	return DeathKind::Other;
}

// Local classification is immutable once the attack history has been consumed.
// No event or entity pointer can escape in the presentation data.
struct LocalDeath {
	DeathKind kind;
	bool melee;
	bool headshot;
	int slot = 0;
	bool airborne = false;
	bool level = false;
	float point[3]{};

	bool CanSkeet() const { return kind == DeathKind::Hunter || kind == DeathKind::Jockey; }
};

static void ShowLocalKillFx(const LocalDeath& death) {
	const char* effect = death.headshot ? "crit_text" : nullptr;
	if (death.level) effect = "level";
	else if (death.airborne) {
		if (death.headshot) effect = "headshot_skeet";
		else effect = death.melee ? "melee_skeet" : "skeet";
	}
	if (effect) FireFX(effect, death.point[0], death.point[1], death.point[2]);
}

static void ReportParry(const char* name, int victimId, const LocalDeath& death) {
	bool air = death.airborne;
	bool level = death.level;
	if (!air && death.CanSkeet() && (g_optParrySkeet || g_optParryMeleeSkeet)) {
		const int slot = death.slot > 0 ? death.slot : EngPlayerForUserID(victimId);
		air = VictimWasAirborne(slot, death.kind == DeathKind::Jockey);
	}
	if (!level && death.kind == DeathKind::Charger && death.melee && g_optParryLevel) {
		const int slot = death.slot > 0 ? death.slot : EngPlayerForUserID(victimId);
		level = AttackChargeWindow(slot);
	}
	ScriptExtrasOnLocalKill(name, death.melee, air, level, death.CanSkeet());
}

static void PresentLocalDeath(void* ev, const char* name, int victimId, const LocalDeath& death) {
	const auto& p = death.point;
	if (DamageKillHudWanted() && death.kind != DeathKind::Other) {
		const int victim = death.slot > 0 ? death.slot : EngPlayerForUserID(victimId);
		const auto tier = death.kind == DeathKind::Tank ? DamageKillTier::Boss : DamageKillTier::Special;
		DamageKillHudOnKill(tier, victim, p, death.headshot);
	}
	if (death.airborne && death.melee && g_optWorldMeleeSkeet) {
		if (WorldNoticeSnapshotInfected(&g_worldMeleeSkeetNotice, death.slot, p[0], p[1], p[2]))
			g_worldMeleeSkeetNotice.world[2] -= 22.f;
	}
	if (death.airborne && !death.melee && g_optWorldSkeet)
		WorldNoticeSnapshotInfected(&g_worldSkeetNotice, death.slot, p[0], p[1], p[2]);
	if (death.level && g_optWorldLevel) {
		if (WorldNoticeSnapshotInfected(&g_worldLevelNotice, death.slot, p[0], p[1], p[2]))
			g_worldLevelNotice.world[2] -= 18.f;
	}

	HitFeedbackOnKill(ev, true);
	if (g_optParry) ReportParry(name, victimId, death);
	if (g_optKillFx) ShowLocalKillFx(death);
}

static void ResolvePlayerDeath(void* ev) {
	RefreshLocalUserId();
	const char* vn = EvStr(ev, "victimname");
	const int atk = EvInt(ev, "attacker");
	const int atkEntId = EvInt(ev, "attackerentid");
	const int local = EngLocal();
	const int atkEnt = atk > 0 ? EngPlayerForUserID(atk) : -1;

	if (g_deathLogLeft > 0) {
		--g_deathLogLeft;
		Log("player_death vn=%s atkUid=%d atkEnt=%d local=%d localUid=%d atkEntId=%d hs=%d wpn=%s",
			vn ? vn : "?", atk, atkEnt, local, g_localUserId, atkEntId,
			EvBool(ev, "headshot") ? 1 : 0,
			EvStr(ev, "weapon"));
	}

	// player_death carries user IDs. Cleanup also covers teammates' kills.
	const bool corpseLocalKill = local > 0 && (atk > 0 ? atkEnt == local : atkEntId == local);
	if (g_optClientNoCorpseSi || g_optClientNoCorpseCi || (corpseLocalKill && DissAnyWanted()))
		ClientUxOnCorpsePlayerDeath(ev, vn, corpseLocalKill);
	if (!vn || !vn[0] || !strcmp(vn, "Infected")) return;
	WorldNoticeOnPinKill(ev);

	const bool localKill = IsLocalAttacker(ev);
	const int victimId = EvInt(ev, "userid");
	if (!localKill && atk != victimId)
		ChapStatsIdleDeath(atkEnt, atk, vn);
	const bool elimWanted = g_optElim || HudSuitePartEnabled(HudPartKills);
	if (elimWanted && !strcmp(vn, "Tank"))
		CreditTankDeath(victimId, localKill, ElimTankSource::PlayerDeath);

	if (!localKill) {
		if (g_skipLogLeft > 0) {
			--g_skipLogLeft;
			Log("skip not-local vn=%s atkUid=%d localUid=%d atkEnt=%d local=%d atkEntId=%d",
				vn, atk, g_localUserId, atkEnt, local, atkEntId);
		}
		return;
	}

	const auto kind = DeathVictim(vn);
	if (kind != DeathKind::Other) EnqueueSpecialDeath(victimId);
	if (elimWanted && !CkptZombieKillsReady())
		g_elimSi.fetch_add(1, std::memory_order_relaxed);
	KillStreakHudOnSpecialDeath(vn);

	LocalDeath death{kind, EventWeaponIsMelee(ev), EvBool(ev, "headshot") || EvInt(ev, "hitgroup", 0) == 1};
	if (elimWanted) {
		if (death.melee) {
			g_elimSiMelee.fetch_add(1, std::memory_order_relaxed);
		} else {
			g_elimHsPool.fetch_add(1, std::memory_order_relaxed);
			if (death.headshot) g_elimHs.fetch_add(1, std::memory_order_relaxed);
		}
	}

	if (death.CanSkeet() && AttackAirborneTrackingWanted()) {
		death.slot = EngPlayerForUserID(victimId);
		death.airborne = ConsumeAirborneKill(death.slot, kind == DeathKind::Jockey);
	} else if (kind == DeathKind::Charger && death.melee && AttackChargerTrackingWanted()) {
		death.slot = EngPlayerForUserID(victimId);
		death.level = AttackChargeWindow(death.slot);
	}
	if (elimWanted) {
		if (death.airborne) {
			auto& count = death.melee ? g_elimMeleeSkeet : g_elimSkeet;
			count.fetch_add(1, std::memory_order_relaxed);
		}
		ElimPersistMarkChanged();
	}
	death.point[0] = EvFloat(ev, "victim_x");
	death.point[1] = EvFloat(ev, "victim_y");
	death.point[2] = EvFloat(ev, "victim_z");
	PresentLocalDeath(ev, vn, victimId, death);
}

void DispatchPlayerDeath(void* ev) {
	// Chapter stats and feed are readers, with different local-hit policies.
	// The local subscriber consumes the airborne stamp once, before TAB.
	if (g_chapStatsSettings.enabled) ChapStatsOnEvent("player_death", ev);
	CorpseMarkNoteDeath();
	WorldNoticeOnTankKilled(ev);
	WorldNoticeOnTankSlayer(ev);
	StaggerHudOnPlayerDeath(ev);
	KillFeedOnPlayerDeath(ev);
	ResolvePlayerDeath(ev);
	TabBoardOnPlayerDeath(ev);
}

void DispatchTankKill(void* ev) {
	const int uid = EvInt(ev, "userid");
	TankRockNoticeClearUser(uid);
	const bool showDamage = DamageKillHudWanted();
	const bool elimWanted = g_optElim || HudSuitePartEnabled(HudPartKills);
	const bool local = (showDamage || elimWanted) && IsLocalAttacker(ev);
	if (showDamage && local) {
		const int victim = EngPlayerForUserID(uid);
		if (victim > 0) DamageKillHudOnKill(DamageKillTier::Boss, victim, nullptr, false);
	}
	BossDmgBoardOnTankKilled(uid);
	if (elimWanted) CreditTankDeath(uid, local, ElimTankSource::TankKilled);
}
