#include "hud/world/skeeto_rescue_notice.h"
#include "hud/world/skeeto_world_notice.h"
#include "view/skeeto_explosion_flash.h"
#include "view/skeeto_xhair_runtime.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "macro/skeeto_macro.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "clientux/combat/skeeto_tongue_dodge.h"
#include "shared/skeeto_animation_clock.h"
#include "clientux/system/skeeto_game_events.h"
#include "ui_main/skeeto_mainui_battle_capture.h"
#include "clientux/system/skeeto_game_events_bus_externs.h"
#include "clientux/loading/skeeto_fastload_game_pump.h"
#include "clientux/combat/skeeto_damage_events_queue.h"
#include "clientux/system/skeeto_local_play.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "clientux/combat/skeeto_player_death.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"
#include "clientux/combat/skeeto_si_health.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "bus/engine/skeeto_netvars.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_memread.h"
#include "clientux/music/skeeto_last_music.h"
#include "clientux/music/skeeto_safe_music.h"
#include "settings/skeeto_fast_load_settings.h"
#include "settings/skeeto_chapstats_settings.h"
#include "chapstats/skeeto_chapstats_events.h"
#include "chapstats/skeeto_chapstats_roster.h"
#include "chapstats/skeeto_chapstats_lifecycle.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "view/skeeto_tps_aim.h"
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "hud/satellite/skeeto_killstreak_hud_externs.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "tab/skeeto_tab_board.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/skeeto_feature_gate.h"
#include "settings/skeeto_listen_local_settings.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "clientux/system/skeeto_tank_predict_externs.h"
#include "clientux/combat/skeeto_stagger_hud_externs.h"
#include "clientux/system/skeeto_tongue_cut.h"
#include "clientux/system/skeeto_script_extras.h"
#include "hud/world/skeeto_tank_rock_path.h"
#include "hud/world/skeeto_tank_rock_notice.h"
#include "hud/world/skeeto_si_head_mark.h"
#include "clientux/system/skeeto_script_extras_externs.h"
#include "clientux/combat/skeeto_stagger_hud.h"
#include "clientux/system/skeeto_screenfade.h"
#include "clientux/scan/skeeto_acid_outline.h"
#include "ui_esc/skeeto_escui_editor.h"
#include "tab/skeeto_tab_input.h"
#include "tab/skeeto_tab_board_state.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "settings/skeeto_clientux_settings.h"
#include "hud/satellite/skeeto_voice_hud_externs.h"
#include "hud/team/skeeto_mate_alert_externs.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "shared/skeeto_idle_externs.h"
#include "clientux/system/skeeto_idle_flashlight.h"
#include "clientux/system/skeeto_laser_round.h"
#include "hud/satellite/skeeto_notice_hud_externs.h"
#include "hud/satellite/skeeto_adren_shove_hud.h"
#include "hud/satellite/skeeto_haz_hud.h"
#include "hud/world/skeeto_finale_rescue_hud.h"
#include "ui_main/skeeto_mainui_preferences.h"
#include "ui_main/skeeto_mainui_services.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "navigation/skeeto_navigation.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "hud/satellite/skeeto_voice_hud.h"
#include "clientux/system/skeeto_tank_predict.h"
#include "hud/world/skeeto_tank_notice_hud.h"
#include <Windows.h>
#include <atomic>
#include <algorithm>
#include <cstring>

static int g_evtLogLeft = 80;
volatile LONG g_fireCalls = 0;
// A witch kill can first arrive as infected_death. Undo that attacker's CI counters.
static GameEventsCiKillUndo g_ciKillUndo{};
extern int g_witchId[8];
extern float g_witchFxPos[8][3];
extern bool g_witchFxPosValid[8];

static bool IsLocalWitchKiller(void* ev) {
	if (!ev) return false;
	if (g_localUserId <= 0)
		RefreshLocalUserId();
	const int uid = EvInt(ev, "userid");
	if (uid <= 0) return false;
	if (g_localUserId > 0 && uid == g_localUserId) return true;
	const int local = EngLocal();
	return local > 0 && EngPlayerForUserID(uid) == local;
}

static void ElimCreditWitch(void* ev, bool localKill) {
	if (!(g_optElim || HudSuitePartEnabled(HudPartKills)) || !ev || !localKill) return;
	const bool ckptElim = CkptZombieKillsReady();
	if (!ckptElim) {
		g_elimWitch.fetch_add(1, std::memory_order_relaxed);
		g_elimSi.fetch_add(1, std::memory_order_relaxed);
	}
	const bool melee = EventWeaponIsMelee(ev);
	if (melee) {
		g_elimSiMelee.fetch_add(1, std::memory_order_relaxed);
	} else {
		// witch_killed has no headshot; keep non-melee HS-pool denominator only.
		g_elimHsPool.fetch_add(1, std::memory_order_relaxed);
	}
	ElimPersistMarkChanged();
}

static void OnWitchKillFx(void* ev) {
	if ((!g_optKillFx && !g_optWorldMeleeCrown && !g_optWorldCrown) || !IsLocalWitchKiller(ev)) return;

	const bool melee = EventWeaponIsMelee(ev);
	const int witch = EvInt(ev, "witchid");
	float x = 0.f, y = 0.f, z = 0.f;
	bool havePos = false;
	if (witch > 0 && g_offOriginCommon >= 0 && g_offOriginCommon <= 0x4000) {
		void* e = EntGet(witch);
		if (EntReadable(e)) {
			float* o = (float*)((uint8_t*)e + g_offOriginCommon);
			if (PtrCommitted(o) && o[0] == o[0] && o[1] == o[1] && o[2] == o[2]) {
				x = o[0]; y = o[1]; z = o[2] + 40.f;
				havePos = true;
			}
		}
	}
	if (!havePos) {
		for (int i = 0; i < 8; ++i) {
			if (g_witchId[i] == witch && g_witchFxPosValid[i]) {
				x = g_witchFxPos[i][0]; y = g_witchFxPos[i][1]; z = g_witchFxPos[i][2];
				havePos = true;
				break;
			}
		}
	}
	if (!havePos) return;

	const bool perfect = !melee && EvBool(ev, "oneshot");
	WorldNoticeOnCrown(melee, perfect, x, y, z);
	if (g_optKillFx) {
		if (melee)
			FireFX("melee_crown", x, y, z);
		else
			FireFX(perfect ? "perfect_crown" : "crown", x, y, z);
	}
}

static void OnZombieDeathHud(void* ev) {
	if (!DamageKillHudWanted()) return;
	// In the shipped zombie_death event, infected_id is the zombie type
	// (0 = common; Witch/SI/Tank have nonzero types), not an entity index.
	// The server writes edict indices to attacker and victim, even if the
	// victim's client entity has already disappeared or was never in PVS.
	if (EvInt(ev, "infected_id", -1) != 0) return;
	const int victim = EvInt(ev, "victim", 0);
	if (victim <= 0 || victim >= 2048) return;
	const int local = EngLocal();
	if (local > 0 && EvInt(ev, "attacker", 0) == local)
		DamageKillHudOnKill(DamageKillTier::Common, victim, nullptr, EvBool(ev, "headshot"));
}

static void OnInfectedDeath(void* ev) {
	// Witch also arrives as infected_death; CI elim prefers checkpoint ledger when ready.
	g_ciKillUndo = {};
	const bool ckptElim = CkptZombieKillsReady();
	if ((g_optElim || HudSuitePartEnabled(HudPartKills)) && IsLocalAttacker(ev)) {
		g_ciKillUndo.uid = EvInt(ev, "attacker", 0);
		g_ciKillUndo.valid = true;
		if (!ckptElim) {
			g_elimCi.fetch_add(1, std::memory_order_relaxed);
			g_ciKillUndo.elimCi = true;
		}
		const bool melee = EventWeaponIsMelee(ev);
		const bool hs = EvBool(ev, "headshot");
		if (!melee) {
			g_elimHsPool.fetch_add(1, std::memory_order_relaxed);
			g_ciKillUndo.elimHsPool = true;
			if (hs) {
				g_elimHs.fetch_add(1, std::memory_order_relaxed);
				g_ciKillUndo.elimHs = true;
			}
		}
		if (!ckptElim || g_ciKillUndo.elimHsPool || g_ciKillUndo.elimHs)
			ElimPersistMarkChanged();
	}
	HitFeedbackOnKill(ev, false); // common infected — keep fullscreen kill/headshot overlays
}

static void ElimUndoCiForWitch(int uid) {
	if (!g_ciKillUndo.valid) return;
	if (g_ciKillUndo.uid != uid) {
		Log("witch-ci-undo miss uid=%d slot=%d valid=%d", uid, g_ciKillUndo.uid,
			g_ciKillUndo.valid ? 1 : 0);
		g_ciKillUndo = {};
		return;
	}
	if (g_ciKillUndo.elimCi && g_elimCi.load(std::memory_order_relaxed) > 0)
		g_elimCi.fetch_sub(1, std::memory_order_relaxed);
	if (g_ciKillUndo.elimHsPool && g_elimHsPool.load(std::memory_order_relaxed) > 0)
		g_elimHsPool.fetch_sub(1, std::memory_order_relaxed);
	if (g_ciKillUndo.elimHs && g_elimHs.load(std::memory_order_relaxed) > 0)
		g_elimHs.fetch_sub(1, std::memory_order_relaxed);
	if (g_ciKillUndo.tabCi)
		TabBoardUncountCiKill(uid);
	if (g_ciKillUndo.elimCi || g_ciKillUndo.elimHsPool || g_ciKillUndo.elimHs)
		ElimPersistMarkChanged();
	Log("witch-ci-undo uid=%d elim=%d/%d/%d tab=%d", uid,
		g_ciKillUndo.elimCi ? 1 : 0, g_ciKillUndo.elimHsPool ? 1 : 0,
		g_ciKillUndo.elimHs ? 1 : 0, g_ciKillUndo.tabCi ? 1 : 0);
	g_ciKillUndo = {};
}

static void OnTongue(void* ev) {
	TongueCutHudOnPullStopped(ev); // 先判自身开关；不受击杀特效/世界提示开关影响
	const bool wantTongueFx = g_optKillFx || g_optWorldTongueCut;
	const bool wantParry = g_optParry && g_optParryTongue;
	if (!wantTongueFx && !wantParry) return;
	RefreshLocalUserId();
	if (EvInt(ev, "release_type") != 4) return;
	if (EvInt(ev, "userid") != EvInt(ev, "victim")) return;
	int cutUid = EvInt(ev, "userid");
	if (g_localUserId > 0) {
		if (cutUid != g_localUserId) return;
	} else if (EngPlayerForUserID(cutUid) != EngLocal()) {
		return;
	}
	if (wantParry) ScriptExtrasOnTongueCut();
	if (!wantTongueFx) return;
	int se = EngPlayerForUserID(EvInt(ev, "smoker"));
	void* e = (se > 0) ? EntGet(se) : nullptr;
	if (!EntReadable(e) || g_offOrigin < 0 || g_offOrigin > 0x4000) return;
	float* o = (float*)((uint8_t*)e + g_offOrigin);
	if (!PtrCommitted(o)) return;
	WorldNoticeOnTongueCut(se, o);
	if (g_optKillFx)
		FireFX("tongue_cut", o[0], o[1], o[2] + 64.f);
}

// =============================================================================
// HandleEvent — game event callback.
// Record state or push a bounded queue. No Trace, particles, disk, or engine draw.
// =============================================================================
static void MainUiHubServerSpawn(void* ev) {
 EscUiSetServerMax(std::max(0,std::min(64,EvInt(ev,"maxplayers",0))));
 MainUiServerRecord row{};
 if((g_optMainMenuUi||EscUiEnabled()) && SkeetoFeaturesOn()){
 const char* address=EvStr(ev,"address","");const char* name=EvStr(ev,"hostname","");
 if(address&&address[0]){int port=EvInt(ev,"port",27015);if(port<1||port>65535)port=27015;
  if(strchr(address,':'))strncpy_s(row.address,address,_TRUNCATE);else snprintf(row.address,sizeof(row.address),"%s:%d",address,port);
 }
 if(name)strncpy_s(row.name,name,_TRUNCATE);
 }
 if(TryAcquireSRWLockExclusive(&g_mainUiServerLock)){g_mainUiCurrentServer=row;g_mainUiServerGeneration.fetch_add(1,std::memory_order_release);ReleaseSRWLockExclusive(&g_mainUiServerLock);}
}

static void DispatchChapterStats(const char* name, void* event) {
	const bool roundStart = !strcmp(name, "round_start");
	if (g_chapStatsSettings.enabled) {
		// Paint may not have run since map_transition. Settle cached rows
		// before round_start clears them. Never refresh entities here.
		if (roundStart && ChapStatsSnapshotConsumeRequest()) {
			MainUiBattleOnStatsPhase(ChapStatsPhase::BeforeFreeze);
			ChapStatsFreezeChapter();
		}
		ChapStatsOnEvent(name, event);
	}
	if (roundStart || !strcmp(name, "game_newmap"))
		MainUiBattleOnChapterStart();
}

void GameEventsHandle(void* ev) {
	if (!ev || !g_ready.load() || !g_run.load(std::memory_order_relaxed)) return;
	const char* n = EvName(ev);
	const bool playerDeath = n && !strcmp(n, "player_death");
	if (n && !strcmp(n,"break_prop")) ExplosionFlashBreak(EvInt(ev, "entindex"));
	if (n && (!strcmp(n,"round_start") || !strcmp(n,"round_end")
		|| !strcmp(n,"game_newmap") || !strcmp(n,"map_transition") || !strcmp(n,"mission_lost")))
		TpsAimRequestReset(); // No engine access on Event thread.
	else if (n && (!strcmp(n,"player_spawn") || playerDeath || !strcmp(n,"player_team"))) {
		TpsAimOnPlayerLifecycle(EvInt(ev, "userid", 0));
	}
	if (n && !strcmp(n, "player_hurt_concise") && SkeetoFeaturesOn())
		EnqueueDamageEvent(ev); // Event thread: bounded field copy; Paint resolves and dispatches consumers.

	LastMusicOnEvent(n);
	if (n && (!strcmp(n, "round_start") || !strcmp(n, "game_newmap")))
		SafeMusicResetChapter();
	else if (n && !strcmp(n, "map_transition"))
		SafeMusicRequestTransition();
	if (n && !strcmp(n, "game_newmap"))
		g_campaignMapEpoch.fetch_add(1, std::memory_order_relaxed);
	if (n && !strcmp(n, "round_start")) g_campaignRoundReset.store(true, std::memory_order_release);
	if (n && (!strcmp(n, "round_start") || !strcmp(n, "game_newmap") || !strcmp(n, "mission_lost")))
		ChapStatsResetIdleKills();
	if (n && !strcmp(n, "server_spawn")) {
		MainUiHubServerSpawn(ev);
		// Event thread: store only. Paint/LevelInit apply the lock.
		const bool vanilla = EvBool(ev, "vanilla", false);
		g_eclipseVanilla.store(vanilla ? 1 : 0, std::memory_order_relaxed);
		g_policyDirty.store(true, std::memory_order_relaxed);
		Log("server_spawn vanilla=%d (addons %s)", vanilla ? 1 : 0, vanilla ? "off" : "on");
	}
	// Life tracking must still cancel an in-flight dissolve while global Skeeto
	// features are being switched off; this only records the userid/epoch pair.
	if (n && !strcmp(n, "player_spawn"))
		ClientUxDissolveOnPlayerSpawn(ev);
	// Preserve cached HP life boundaries through a global off/on transition too.
	if (n && !strcmp(n, "player_spawn")) SiHealthOnHpLifeEvent(ev, true);
	else if (playerDeath) SiHealthOnHpLifeEvent(ev, false);
	if (!SkeetoFeaturesOn()) return;
	CrashMark(kGameEventsBcEvent);
	if (!n) return;
	if (!strcmp(n, "map_transition")) FastLoadOnMapTransition();
	InterlockedIncrement(&g_fireCalls);
	if (g_evtLogLeft > 0) {
		--g_evtLogLeft;
		Log("evt #%ld '%s'", (long)g_fireCalls, n);
	}
	MainUiBattleOnEventBeforeChapterStats(n);
	if (n && (!strcmp(n, "mission_lost")
		|| !strcmp(n, "map_transition") || !strcmp(n, "round_end")))
		LaserRoundRequestClear();
	if (playerDeath) {
		DispatchPlayerDeath(ev);
		return;
	}
	DispatchChapterStats(n, ev);
	// Pellet bursts use the attribution branch directly after shared bookkeeping.
	if (!strcmp(n, "bullet_impact")) {
		HitFeedbackOnBulletImpact(ev);
		return;
	}
	if (!strcmp(n, "player_say")) {
		GameEventsLocalPlayOnPlayerSay(ev);
	}
	else if (!strcmp(n, "player_spawn")) {
		AttackClearJockeyHeight(EngPlayerForUserID(EvInt(ev, "userid", 0)));
		SilentSiOnPlayerSpawn(ev);
	}
	else if (!strcmp(n, "charger_killed") || !strcmp(n, "hunter_headshot") || !strcmp(n, "jockey_headshot")) {
		KillFeedOnGoldEvent(ev, n);
	}
	else if (!strcmp(n, "infected_death")) {
		OnInfectedDeath(ev);
		if (TabBoardEnabled()) {
			const int atk = EvInt(ev, "attacker", 0);
			if (!CkptZombieKillsReady()) {
				TabBoardCountKill(atk, false);
				if (g_ciKillUndo.valid && g_ciKillUndo.uid == atk)
					g_ciKillUndo.tabCi = true;
			}
		}
	}
	else if (!strcmp(n, "melee_kill")) {
		AttackOnMeleeKill(ev);
	}
	else if (!strcmp(n, "zombie_death")) {
		if (EvInt(ev, "infected_id", -1) == 0) SiPresenceHudOnCommonDeath(EvInt(ev, "victim", 0));
		OnZombieDeathHud(ev);
		ClientUxOnZombieDeath(ev);
	}
	else if (!strcmp(n, "player_shoved")) {
		WorldNoticeOnPinShove(ev);
		StaggerHudOnPlayerShoved(ev);
		ScriptExtrasOnShove(ev);
	}
	else if (!strcmp(n, "tongue_grab")) {
		WorldNoticeOnControlStarted(ev, kWorldPinTongue);
		TongueCutHudOnGrab(ev);
	}
	else if (!strcmp(n, "lunge_pounce"))
		WorldNoticeOnControlStarted(ev, kWorldPinPounce);
	else if (!strcmp(n, "jockey_ride"))
		WorldNoticeOnControlStarted(ev, kWorldPinJockey);
	else if (!strcmp(n, "charger_carry_start")) {
		WorldNoticeOnControlStarted(ev, kWorldPinCharger);
		AttackOnChargerCharge(ev, false);
	}
	else if (!strcmp(n, "charger_pummel_start"))
		WorldNoticeOnControlStarted(ev, kWorldPinCharger);
	else if (!strcmp(n, "tongue_pull_stopped")) {
		WorldNoticeOnPinEnd(ev, "userid");
		OnTongue(ev);
	}
	else if (!strcmp(n, "pounce_stopped"))
		WorldNoticeOnPinEnd(ev, "userid");
	else if (!strcmp(n, "jockey_ride_end"))
		WorldNoticeOnPinEnd(ev, "rescuer");
	else if (!strcmp(n, "charger_pummel_end"))
		WorldNoticeOnPinEnd(ev, "rescuer");
	else if (!strcmp(n, "charger_carry_end"))
		WorldNoticeOnPinEnd(ev, nullptr);
	else if (!strcmp(n, "revive_success")) WorldNoticeOnReviveSuccess(ev);
	else if (!strcmp(n, "defibrillator_used")) WorldNoticeOnDefibSuccess(ev);
	else if (!strcmp(n, "player_now_it")) WorldNoticeOnBile(ev, true);
	else if (!strcmp(n, "player_no_longer_it")) WorldNoticeOnBile(ev, false);
	else if (!strcmp(n, "charger_charge_start")) AttackOnChargerCharge(ev, true);
	else if (!strcmp(n, "charger_charge_end"))
		AttackOnChargerCharge(ev, false);
	else if (!strcmp(n, "witch_spawn")) {
		GameEventsLocalPlayOnWitchSpawn(ev);
		int wid = EvInt(ev, "witchid");
		if (wid <= 0) wid = EvInt(ev, "entityid");
		CheckpointObserveWitch(wid);
		WitchRageHudNoteSpawn(wid); // atomic hint only; returns at once when the HUD is off
		WitchHpHudNoteSpawn(wid);
		SiHeadMarkNoteWitch(wid);
	}
	else if (!strcmp(n, "zombie_ignited")) {
		IgniteHudOnEvent(ev); // bounded ring write; Paint resolves names
	}
	else if (!strcmp(n, "witch_harasser_set")) {
		WitchStartleOnEvent(ev);
		const int wid = EvInt(ev, "witchid");
		if (CheckpointObserveWitch(wid) && CfFeedbackWanted())
			CfFeedbackEnqueue(0, CfFeedbackWitchTarget(wid), 0, 1, 0, 2);
	}
	else if (!strcmp(n, "witch_killed")) {
		if (g_optClientNoCorpseCi || DissCiWanted()) ClientUxOnCorpseWitchKilled(EvInt(ev, "witchid", 0));
		ElimUndoCiForWitch(EvInt(ev, "userid", 0));
		const bool localWitch = IsLocalWitchKiller(ev);
		if (localWitch && CfFeedbackWanted())
			CfFeedbackEnqueue(2, CfFeedbackWitchTarget(CheckpointWitchKillTarget(ev)), 100, 1, 0, 2);
		ElimCreditWitch(ev, localWitch);
		if (localWitch && DamageKillHudWanted())
			DamageKillHudOnKill(DamageKillTier::Boss, CheckpointWitchKillTarget(ev), nullptr, EvBool(ev, "oneshot"), true);
		ScriptExtrasOnWitch(localWitch);
		OnWitchKillFx(ev);
		WorldNoticeOnWitchKilled(ev);
		GameEventsLocalPlayOnWitchKilled(ev);
		WitchHpHudNoteKilled();
		KillFeedOnWitchKilled(ev);
		BossDmgBoardOnWitchKilled(EvInt(ev, "witchid", 0));
		CheckpointOnWitchKilled();
	}
	else if (!strcmp(n, "round_start")) {
		SilentSiClear(false);
		TongueCutHudClear();
		TongueDodgeReset();
		HudMapEnterStableArm("round_start");
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
		ClientUxClearNoCorpseTracks();
		WorldNoticeClear();
		AttackClearMovement();
		KillStreakHudClear();
		ClientUxClearScreenFade();
		ClientUxClearDelayedSfx();
		GameEventsLocalPlayOnRoundBoundary(true);
		ClientUxDmgReset();
		DamageKillHudReset();
		ClientUxResetHealthCueArms();
		if (g_optClientNoCorpseSi || g_optClientNoCorpseCi)
			ClientUxApplyNoCorpseCvars(true);
		ClientUxDissolveShutdown(false);
			ClientUxAcidOutlineClear();
		RoundTimerOnStart();
		FinaleRescueHudClear();
		TankSpawnNoticeClear();
		TankRockNoticeClear();
		WitchStartleHudClear();
		VoiceHudClear();
		KillFeedClear();
		TabBoardResetCheckpointKills(true); // first ckpt sample may still hold the previous attempt
		MateAlertClear();
		DirectorPhaseHudReset();
		HazHudClearZones();
		BossDmgBoardOnRoundStart(); // Paint re-baselines checkpoint totals after entities settle
		IdleFlashlightRoundBoundary();
		IdleViewRestoreReset("round_start");
		IdlePersonRestoreReset();
		skeeto_nav::ProgressRoundBoundary(false);
		IdleWepRestoreReset("round_start");

	}
	else if (!strcmp(n, "round_end")) {
		TabBoardResetCheckpointKills(false); // keep absolute ckpt values if the board is still painted
		SilentSiClear(false);
		TongueCutHudClear();
		TongueDodgeReset();
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
		WorldNoticeClear();
		AttackClearMovement();
		TankRockNoticeClear();
		WitchStartleHudClear();
		VoiceHudClear();
		KillFeedClear();
		MateAlertClear();
		KillStreakHudClear();
		GameEventsLocalPlayOnRoundBoundary(false);
		XhairHideNow();
		RoundTimerOnEnd();
		FinaleRescueHudClear();
		DirectorPhaseHudReset();
		HazHudClearZones();
		IdleFlashlightRoundBoundary();
		IdleViewRestoreReset("round_end");
		IdlePersonRestoreReset();
		skeeto_nav::ProgressRoundBoundary(true);
		IdleWepRestoreReset("round_end");
		ClientUxDissolveShutdown(false);
			ClientUxAcidOutlineClear();
		HudPostMissionQuietBegin("round_end");
	}
	else if (!strcmp(n, "map_transition")) {
		TabBoardResetCheckpointKills(false);
		SilentSiClear(false);
		TongueCutHudClear();
		TongueDodgeReset();
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
		WorldNoticeClear();
		AttackClearMovement();
		TankRockNoticeClear();
		WorldTankPredictClear();
		WitchStartleHudClear();
		VoiceHudClear();
		KillFeedClear();
		MateAlertClear();
		KillStreakHudClear();
		XhairHideNow();
		FinaleRescueHudClear();
		DirectorPhaseHudReset();
		HazHudClearZones();
		IdleFlashlightRoundBoundary();
		IdleViewRestoreReset("map_transition");
		IdlePersonRestoreReset();
		skeeto_nav::ProgressRoundBoundary(true);
		IdleWepRestoreReset("map_transition");
		ClientUxDissolveShutdown(false);
			ClientUxAcidOutlineClear();
		HudPostMissionQuietBegin("map_transition");
	}
	else if (!strcmp(n, "mission_lost")) {
		TabBoardResetCheckpointKills(true); // next attempt's first sample is the leftover base
		SilentSiClear(false);
		TongueCutHudClear();
		TongueDodgeReset();
		g_overlayBoundaryClearPending.store(true, std::memory_order_release);
		WorldNoticeClear();
		AttackClearMovement();
		TankRockNoticeClear();
		WorldTankPredictClear();
		WitchStartleHudClear();
		VoiceHudClear();
		KillFeedClear();
		MateAlertClear();
		KillStreakHudClear();
		ElimOnMissionLost();
		FinaleRescueHudClear();
		DirectorPhaseHudReset();
		HazHudClearZones();
		IdleFlashlightRoundBoundary();
		IdleViewRestoreReset("mission_lost");
		IdlePersonRestoreReset();
		skeeto_nav::ProgressRoundBoundary(true);
		IdleWepRestoreReset("mission_lost");
		ClientUxDissolveShutdown(false);
			ClientUxAcidOutlineClear();
		HudPostMissionQuietBegin("mission_lost");
	}
	else if (!strcmp(n, "finale_start") || !strcmp(n, "finale_radio_start"))
		FinaleRescueHudStart(n);
	else if (!strcmp(n, "finale_radio_end") || !strcmp(n, "finale_failed"))
		FinaleRescueHudClear();
	else if (!strcmp(n, "tank_spawn")) {
		CheckpointOnTankSpawn(EvInt(ev, "userid", 0));
		if (TankNoticeTankEnabled())
			TankSpawnNoticeTrigger();
		if (g_optFinaleRescueHud)
			FinaleRescueHudOnTankSpawn();
	}
	else if (!strcmp(n, "ability_use")) {
		TankRockNoticeOnAbilityUse(ev);
	}
	else if (!strcmp(n, "tank_rock_killed")) {
		TankRockNoticeOnRockKilled();
		RefreshLocalUserId();
		if (g_localUserId > 0 && EvInt(ev, "userid") == g_localUserId) {
			ScriptExtrasOnLocalRockSkeet();
			TankRockSkeetQueue();
		}
	}
	else if (!strcmp(n, "tank_killed")) {
		DispatchTankKill(ev);
	}
	else if (!strcmp(n, "tank_frustrated")) {
		TankRockNoticeClearUser(EvInt(ev, "userid"));
	}
	else if (!strcmp(n, "create_panic_event")) {
		if (TankNoticeHordeEnabled())
			HordeNoticeTrigger();
	}
	else if (!strcmp(n, "finale_vehicle_ready")) {
		skeeto_nav::NavigationVehicleReady();
		FinaleRescueHudOnVehicleReady();
	}
	else if (!strcmp(n, "finale_vehicle_leaving") || !strcmp(n, "finale_win")) {
		FinaleRescueHudClear();
		HudPostMissionQuietBegin(n);
	}
	else if (!strcmp(n, "bot_player_replace") || !strcmp(n, "player_bot_replace")) {
		const int playerUid = EvInt(ev, "player");
		const int botUid = EvInt(ev, "bot");
		TpsAimOnPlayerLifecycle(playerUid);
		GameEventsLocalPlayOnCharBotSwap(ev, n[0] == 'b');
		IdleSwapHudOnSwapEvent(n, playerUid, botUid);
		ChapStatsOnSwap(playerUid, botUid, n[0] == 'b');
		TongueDodgeOnSwap(playerUid, botUid, n[0] == 'b');
		IdleFlashlightOnSwap(n, playerUid, botUid);
		IdleViewRestoreOnSwap(n, playerUid, botUid);
		IdlePersonRestoreOnSwap(n, playerUid, botUid);
		IdleWepRestoreOnSwap(n, playerUid, botUid);
		if (g_localUserId > 0 && (playerUid == g_localUserId || botUid == g_localUserId))
			ClientUxHealthCueOnIdleSwap();
	}
	else if (!strcmp(n, "weapon_reload")) {
		ClientUxOnWeaponReloadClank(ev);
	}
	else if (!strcmp(n, "pills_used")) {
		skmacro::OnMedicineUse(EvInt(ev, "userid"));
		ClientUxOnHealFadeEvent(ev);
	}
	else if (!strcmp(n, "pills_used_fail")) {
		skmacro::OnMedicineUse(EvInt(ev, "userid"));
	}
	else if (!strcmp(n, "adrenaline_used")) {
		ClientUxOnHealFadeEvent(ev);
		const int uid = EvInt(ev, "userid");
		skmacro::OnMedicineUse(uid);
		bool localUse = false;
		if (uid > 0 && g_localUserId > 0 && uid == g_localUserId)
			localUse = true;
		else if (uid > 0) {
			const int ent = EngPlayerForUserID(uid);
			if (ent > 0 && ent == EngLocal())
				localUse = true;
		}
		if (localUse)
			AdrenHudOnLocalUsed();
	}
}

// IGameEventListener2 (MSVC vtable[0]=dtor, [1]=FireGameEvent, [2]=GetEventDebugID=42)
struct SkeetoEventListener {
	virtual ~SkeetoEventListener() {}
	virtual void FireGameEvent(void* ev) { GameEventsHandle(ev); }
	virtual int GetEventDebugID() { return 42; }
};
static SkeetoEventListener g_pod;

struct ListenDamageEventListener final : SkeetoEventListener {
	void FireGameEvent(void* event) override {
		const char* name = EvName(event);
		if (!name) return;
		if (!strcmp(name, "tank_spawn")) EnqueueListenBossSpawn(event, true);
		else if (!strcmp(name, "witch_spawn")) EnqueueListenBossSpawn(event, false);
		else EnqueueListenDamageEvent(event, !strcmp(name, "infected_hurt"));
	}
};
static ListenDamageEventListener g_listenDamagePod;

void GameEventsSyncListenDamage() {
	static bool attempted = false;
	static unsigned boundEpoch = 0;
	if (!g_events) return;
	const bool wanted = ListenDamageWanted();
	const unsigned epoch = g_feedbackQueueEpoch.load(std::memory_order_relaxed);
	if (attempted == wanted && (!wanted || boundEpoch == epoch)) return;
	auto remove = (RemoveListenerFn)VGet(g_events, 5);
	if (!remove || !IsExec((void*)remove)) return;
	if (attempted) remove(g_events, &g_listenDamagePod);
	attempted = wanted;
	boundEpoch = epoch;
	if (!wanted) return;
	auto add = (AddListenerFn)VGet(g_events, 3);
	if (!add || !IsExec((void*)add)) return;
	// SERVER listeners receive the original event before network encoding.
	add(g_events, &g_listenDamagePod, "player_hurt", true);
	add(g_events, &g_listenDamagePod, "infected_hurt", true);
	add(g_events, &g_listenDamagePod, "tank_spawn", true);
	add(g_events, &g_listenDamagePod, "witch_spawn", true);
}

static bool GameEventsAddListener(const char* name) {
	if (!g_events) return false;
	auto fn = (AddListenerFn)VGet(g_events, 3);
	if (!fn || !IsExec((void*)fn)) {
		Log("AddListener fn invalid");
		return false;
	}
	bool ok = fn(g_events, &g_pod, name, false);
	if (!ok) Log("AddListener('%s') failed", name);
	return ok;
}

static void* g_listenerManagerAtRegistration = nullptr;

bool GameEventsListening() {
	return g_listenerManagerAtRegistration && g_listenerManagerAtRegistration == g_events;
}

void GameEventsEnsureListeners() {
	if (!g_events || !g_ready.load()) return;
	// Map change may reset the manager; remove our pod first so re-register
	// does not stack duplicate handlers or repeat their FX.
	auto removeFn = (RemoveListenerFn)VGet(g_events, 5);
	if (removeFn && IsExec((void*)removeFn))
		removeFn(g_events, &g_pod);
	// Try every event even after the first success. Optional events alone must
	// not suppress a later retry of the regular listener set.
	bool listening = false;
	listening |= GameEventsAddListener("player_spawn");
	listening |= GameEventsAddListener("server_spawn");
	listening |= GameEventsAddListener("player_say");
	listening |= GameEventsAddListener("player_death");
	listening |= GameEventsAddListener("tongue_pull_stopped");
	listening |= GameEventsAddListener("infected_death");
	GameEventsAddListener("melee_kill");
	listening |= GameEventsAddListener("bullet_impact"); // local impact stamp + deferred CI TraceRay
	listening |= GameEventsAddListener("witch_spawn");
	listening |= GameEventsAddListener("witch_killed");
	listening |= GameEventsAddListener("round_start");
	GameEventsAddListener("break_prop");
	GameEventsAddListener("game_newmap");
	listening |= GameEventsAddListener("round_end");
	listening |= GameEventsAddListener("bot_player_replace");
	listening |= GameEventsAddListener("player_bot_replace");
	listening |= GameEventsAddListener("weapon_reload");
	listening |= GameEventsAddListener("map_transition");
	listening |= GameEventsAddListener("mission_lost");
	listening |= GameEventsAddListener("pills_used");
	listening |= GameEventsAddListener("pills_used_fail");
	listening |= GameEventsAddListener("adrenaline_used");
	listening |= GameEventsAddListener("finale_start");
	listening |= GameEventsAddListener("finale_radio_start");
	listening |= GameEventsAddListener("finale_radio_end");
	listening |= GameEventsAddListener("finale_failed");
	listening |= GameEventsAddListener("finale_vehicle_ready");
	listening |= GameEventsAddListener("finale_win");
	listening |= GameEventsAddListener("finale_vehicle_leaving");
	listening |= GameEventsAddListener("tank_spawn");
	listening |= GameEventsAddListener("create_panic_event");
	listening |= GameEventsAddListener("player_shoved");
	listening |= GameEventsAddListener("revive_success");
	listening |= GameEventsAddListener("pounce_stopped");
	listening |= GameEventsAddListener("jockey_ride_end");
	listening |= GameEventsAddListener("charger_carry_end");
	listening |= GameEventsAddListener("charger_pummel_end");
	listening |= GameEventsAddListener("charger_charge_start");
	listening |= GameEventsAddListener("charger_charge_end");
	listening |= GameEventsAddListener("charger_carry_start");
	listening |= GameEventsAddListener("defibrillator_used");
	listening |= GameEventsAddListener("player_now_it");
	listening |= GameEventsAddListener("player_no_longer_it");
	listening |= GameEventsAddListener("tongue_grab");
	listening |= GameEventsAddListener("choke_start"); // chapter pin penalty, not initial tongue contact
	listening |= GameEventsAddListener("lunge_pounce");
	listening |= GameEventsAddListener("jockey_ride");
	listening |= GameEventsAddListener("charger_pummel_start");
	listening |= GameEventsAddListener("witch_harasser_set");
	listening |= GameEventsAddListener("ability_use");
	listening |= GameEventsAddListener("tank_rock_killed");
	listening |= GameEventsAddListener("tank_killed");
	listening |= GameEventsAddListener("tank_frustrated");
	listening |= GameEventsAddListener("zombie_ignited"); // IgniteHud; handler returns at once when off
	listening |= GameEventsAddListener("heal_success");         // chapter stats (networked, see modevents.res)
	listening |= GameEventsAddListener("player_incapacitated"); // chapter stats
	listening |= GameEventsAddListener("player_hurt_concise");
	// zombie_death: verified functional dissolve source.
	listening |= GameEventsAddListener("zombie_death");
	// CS2 kill-feed gold rows: may be absent on remote servers; handlers no-op when unused.
	GameEventsAddListener("charger_killed");
	GameEventsAddListener("hunter_headshot");
	GameEventsAddListener("jockey_headshot");
	g_listenerManagerAtRegistration = listening ? g_events : nullptr;
}
