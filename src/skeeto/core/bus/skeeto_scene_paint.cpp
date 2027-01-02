#include "bus/skeeto_scene_paint.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/skeeto_world_state.h"
#include "chapstats/skeeto_chapstats_lifecycle_host.h"
#include "chapstats/skeeto_chapstats_paint.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "clientux/combat/skeeto_si_health.h"
#include "clientux/combat/skeeto_stagger_hud.h"
#include "clientux/combat/skeeto_stagger_hud_externs.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "clientux/listen/skeeto_listen_director.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "clientux/music/skeeto_last_music.h"
#include "clientux/scan/skeeto_acid_outline.h"
#include "clientux/scan/skeeto_clientux_scan.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_laser_round.h"
#include "clientux/system/skeeto_local_play.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_render_probe.h"
#include "clientux/system/skeeto_screenfade.h"
#include "clientux/system/skeeto_screenfade_externs.h"
#include "clientux/system/skeeto_script_extras.h"
#include "clientux/system/skeeto_tank_predict.h"
#include "clientux/system/skeeto_tank_predict_externs.h"
#include "clientux/system/skeeto_throw_land.h"
#include "clientux/system/skeeto_tongue_cut.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "hud/satellite/skeeto_adren_shove_hud.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"
#include "hud/satellite/skeeto_chapstats_score_hud.h"
#include "hud/satellite/skeeto_clock_hud.h"
#include "hud/satellite/skeeto_clock_hud_externs.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_fire_gate_hud.h"
#include "hud/satellite/skeeto_haz_hud.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_interact_hud.h"
#include "hud/satellite/skeeto_item_hud.h"
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "hud/satellite/skeeto_killstreak_hud_externs.h"
#include "hud/satellite/skeeto_memory_hud.h"
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "hud/satellite/skeeto_netgraph_hud_externs.h"
#include "hud/satellite/skeeto_revive_hud.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "hud/satellite/skeeto_stock_hud.h"
#include "hud/satellite/skeeto_supply_scan_hud.h"
#include "hud/satellite/skeeto_voice_hud.h"
#include "hud/shared/skeeto_director_bounds.h"
#include "hud/suites/skeeto_hud_suites.h"
#include "hud/team/skeeto_mate_alert.h"
#include "hud/team/skeeto_mate_alert_externs.h"
#include "hud/team/skeeto_survivor_glow.h"
#include "hud/team/skeeto_team_roster.h"
#include "hud/team/skeeto_team_world_hud.h"
#include "hud/world/skeeto_corpse_mark.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "hud/world/skeeto_downed_mark.h"
#include "hud/world/skeeto_finale_rescue_hud.h"
#include "hud/world/skeeto_map_hud.h"
#include "hud/world/skeeto_rescue_notice.h"
#include "hud/world/skeeto_route_progress_hud.h"
#include "hud/world/skeeto_si_head_mark.h"
#include "hud/world/skeeto_tank_notice_hud.h"
#include "hud/world/skeeto_tank_rock_notice.h"
#include "hud/world/skeeto_tank_rock_path.h"
#include "hud/world/skeeto_world_notice.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "navigation/skeeto_navigation.h"
#include "settings/skeeto_cap_hud_settings.h"
#include "settings/skeeto_chapstats_settings.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "settings/skeeto_hud_visibility.h"
#include "settings/skeeto_listen_local_settings.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "settings/skeeto_scan_outline_settings.h"
#include "shared/skeeto_animation_clock.h"
#include "shared/skeeto_runtime.h"
#include "tab/skeeto_tab_board.h"
#include "tab/skeeto_tab_input.h"
#include "view/skeeto_cf_xhair.h"
#include "view/skeeto_tps_aim.h"
#include "view/skeeto_xhair_runtime.h"
#include "view/skeeto_xhair_style.h"
#include "view/skeeto_xhair_texture.h"

#include <Windows.h>
#include <atomic>

// Fast gate: skip the whole custom HUD paint block when nothing is enabled (menu layout preview still runs).
static bool HudAnyCustomPaintWanted() {
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return false;
	if (HudMenuCustomPaintPage()) return true;
	if (LastMusicNoticeWanted()) return true;
	if (CacheOffloadHudWanted()) return true;
	if (HudSuitesWanted() || skeeto_nav::PresentationActive() || g_optElim || g_optClock || g_optSpeed || g_optTimer || g_optMapHud || g_optNetGraphHud || g_memoryHud.enabled
		|| PresenceHudEnabled()) return true;
	if (g_overlayHudSettings.AnyEnabled()) return true;
	if (NativeWorldNamesWanted() || TeamWorldNamesWanted() || g_optTeamHud || (!g_worldHudRealism && g_optTeamWorldHud)
		|| g_optWorldFriendlyFire || g_optWorldFriendlyFireDmgNum || g_capHudSettings.enabled || g_optReviveHud || g_optInteractHud
		|| g_optTankTargetHud || g_optDamageSourceHud || g_optFriendlyFireHud || g_optAdrenHud || g_optShoveHud
		|| g_optSiAggroHud || g_optWitchRageHud || g_optWitchHpHud || g_optBossDmgBoardHud || g_optIgniteHud
		|| (g_optFireGateHud && (g_fireGateHudReload || g_fireGateHudFire)) || g_optHazMolotov || g_optHazBileJar || g_optHazSpitter) return true;
	if (g_optAmmoHud || g_optAmmoHudSecClip || g_itemHudSettings.enabled) return true;
	if (g_ammoGauge.style != 0) return true;
	if (g_upgradeAmmoHud.Wanted()) return true;
	if (g_optBwSelfHud) return true;
	if (g_optCustomDirectorHud || g_optDirectorPhaseHud) return true;
	if (g_optRouteProgressHud && (g_routeProgressMode == 1
		? skeeto_nav::ProgressPercent() >= 0 : skeeto_nav::ProgressNotice() != 0)) return true;
	if (LaserRoundNoticePending()) return true;
	if (g_optSupplyScanHud && g_supplyScanHud.live) return true;
	if (g_optClientLowAmmoSound || g_optClientEmptyMagSound) return true;
	if (g_silentSiSettings.enabled || HudMenuPage(kMenuPageSiWarningHud)) return true;
	if (g_optClientShellImpact || (g_optClientClankReload && ClientUxDelayedSfxPending())) return true;
	if (g_optClientLowHealthCue || ClientUxScreenFadePending()) return true;
	if (ScriptExtrasActive()) return true;
	if (g_throwLand.enabled || TankRockPathEnabled() || CorpseMarkEnabled() || DownedMarkEnabled()
		|| SiHeadMarkWanted()) return true;
	if (g_optClientAcidOutline) return true;
	if (g_optClientTongueCutHud) return true;
	if (g_optClientNoCorpseSi || g_optClientNoCorpseCi) return true;
	if (g_optClientDmgNum || DamageKillHudWanted() || g_optClientInfectedHp || g_optStaggerHud) return true;
	if (g_optWorldTankPredict
		&& (g_optWorldTankPredictTimer || g_optWorldTankPredictFacing
			|| g_optWorldTankPredictRange || g_optWorldTankPredictTarget)
		&& !g_optHideAllWorldHud && !g_optPauseSampling) return true;
	if (SurvivorGlowWanted()) return true;
	if (g_optThrowNoticeHud) return true;
	if (g_voiceHud.enabled) return true;
	if (g_optKillFeed) return true;
	if (TabBoardShowing()) return true;
	if (g_chapStatsSettings.enabled || ChapStatsLiveWanted()) return true; // avatar prefetch + held/preview panel
	if (g_optMateLastLife || g_optMateSave || g_optMateLowHp) return true;
	const DWORD now = SkeetoAnimationMs();
	if (g_optKillStreakHud && g_killStreakShowUntil > now) return true;
	if (WorldNoticeWanted(now)) return true;
	if (g_optFinaleRescueHud && FinaleRescueHudIsLive()) return true;
	if (TankNoticeFlashActive(now)) return true;
	if (ThrowNoticeHudFlashActive(now)) return true;
	if (g_optWitchStartleHud && g_witchStartleUntil && now < g_witchStartleUntil) return true;
	if (g_optDirectorPhaseHud && DirectorPhaseHudFlashActive()) return true;
	if (g_optTankRockNotice && TankRockNoticeAnyLive()) return true;
	if (CfXhairWanted()) return true;
	return false;
}

void PaintGameScene(render_probe::Paint& renderProbe, const SuiteInteraction& interaction,
	bool playableWorld, bool stockHudAvatars, bool hudOverlayFrame) {
	const bool gameUiVisible = g_paintGameUiVisible.load(std::memory_order_relaxed);
	if (!g_hudPostMissionQuiet && !gameUiVisible && !g_xhairSettings.hideAll && !SkeetoXhairSuppressed()) {
		const bool spreadDot = XhairPaintSpread();
		SurfDrawTexXhair();
		if (!spreadDot) SurfDrawTpsAimCenter();
		SurfDrawThirdPersonAimMarker();
	}
	// CF owns its draw gate and publishes the melee observation request.
	CfXhairPaint();
	// The director panel and bug boxes are their own consumers, not custom HUD.
	// Decide once, draw once, always under the chapter panel, TAB and score.
	const bool sceneVisible = !g_hudPostMissionQuiet && !gameUiVisible;
	// Listen-server commands and takeover deadlines must work with every HUD switched off.
	if (sceneVisible) LocalPlayCharacterTick();
	const bool directorPanel = sceneVisible && !HudCustomHidden()
		&& HudWantsDraw(g_optLocalDirector, kMenuPageLocalDirector);
	const bool bugBoxes = sceneVisible && skeeto_nav::BugBoxesWanted() && !g_optPauseSampling;
	DirectorHudBounds directorBounds;
	bool markersDrawn = false;
	auto drawMarkers = [&] {
		if (markersDrawn) return;
		markersDrawn = true;
		if (directorPanel) ListenDirectorPanelPaint(directorBounds.local);
		if (bugBoxes && MenuEnsureSurf()) {
			SurfFillFlush();
			SurfDrawColorInvalidate();
			skeeto_nav::PaintBug();
			SurfDrawColorInvalidate();
		}
	};
	if (!g_hudPostMissionQuiet && !gameUiVisible && HudAnyCustomPaintWanted()) {
		HudMatPaintScope hudMaterials;
		const bool worldHudVisible = !g_optHideAllWorldHud && !g_optPauseSampling;
		const bool suiteProgress = worldHudVisible && HudSuitePartEnabled(HudPartWorldInteraction) && HudSuitesWanted();
		if (playableWorld && !g_optPauseSampling && TeamHudEntityPaintWanted())
			TeamHudGather(suiteProgress);
		// Keep module isolation explicit in the shared Paint block. Each module
		// still owns its defensive checks; these outer gates avoid invoking every
		// disabled HUD merely because one unrelated feature needs Paint work.
		SurvivorGlowTick();
		const bool customHudVisible = !HudCustomHidden();
		const bool scoreHudLayoutPreview = HudMenuPage(kMenuPageChapStatsScoreHud);
		const bool tabBoardVisible = customHudVisible && (TabBoardShowing()
			|| HudMenuPage(kMenuPageTabBoard) || HudMenuPage(kMenuPageTabBoardStyle));
		// The large chapter/TAB panels otherwise cover smaller HUD previews while
		// adjusting the score HUD. Put those panels behind their peers only on this
		// settings page; normal gameplay keeps its existing draw order.
		// That page draws the large panels early, so the markers go first.
		if (scoreHudLayoutPreview) drawMarkers();
		if (scoreHudLayoutPreview && customHudVisible) {
			if (ChapStatsLiveWanted()) ChapStatsPaint(false);
			if (tabBoardVisible) TabBoardPaint();
		}
		if ((customHudVisible || worldHudVisible || skeeto_nav::Editing() || skeeto_nav::RadarEditing())
			&& skeeto_nav::PresentationActive() && MenuEnsureSurf()) {
			SurfFillFlush();
			SurfDrawColorInvalidate();
			renderProbe.Enter(render_probe::NavDraw);
			skeeto_nav::Paint(customHudVisible || skeeto_nav::MinimapEditing(), worldHudVisible, customHudVisible);
			SurfDrawColorInvalidate();
		}
		renderProbe.Enter(render_probe::Hud);
		const bool drawElim = customHudVisible && HudWantsDraw(g_optElim, kMenuPageElimHud);
		if (customHudVisible && HudWantsDraw(g_optClock, kMenuPageWorldClock)) ClockPaintHud();
		const bool suiteFrame = customHudVisible && playableWorld && HudSuitesBegin();
		const bool netGraph = customHudVisible && HudWantsDraw(g_optNetGraphHud, kMenuPageNetGraphHud);
		if (netGraph || (suiteFrame && HudSuitePartEnabled(HudPartNetwork))) NetGraphHudSample();
		if (netGraph) NetGraphHudPaint();
		if (customHudVisible && HudWantsDraw(g_memoryHud.enabled, kMenuPageMemoryHud)) MemoryHudPaint();
		if (customHudVisible && CacheOffloadHudWanted()) CacheOffloadHudPaint();
		if (customHudVisible) SiPresenceHudPaint(kMenuPageSiPresenceHud, kMenuPageBossPresenceHud, suiteFrame && HudSuiteSiCountOn());
		const auto* suiteOwner = suiteFrame ? HudSuitesPaint(drawElim ? &directorBounds : nullptr) : nullptr;
		const bool drawPhase = customHudVisible && HudWantsDraw(g_optDirectorPhaseHud, kMenuPageDirectorPhaseHud);
		const bool drawPressure = customHudVisible && HudWantsDraw(g_optCustomDirectorHud, kMenuPageDirectorHud);
		// Stay below world markers and screen effects unless the independent
		// director panels still need to supply their rectangles this frame.
		const bool deferredElim = drawElim && (drawPhase || drawPressure || directorPanel);
		if (drawElim && !deferredElim) ElimPaintHud(directorBounds);
		if (customHudVisible && HudWantsDraw(g_optSpeed, kMenuPageSpeed)) SpeedPaintHud();
		if (customHudVisible && HudWantsDraw(g_optTimer, kMenuPageRoundTimer)) TimerPaintHud();
		if (customHudVisible && (HudWantsDraw(g_optFinaleRescueHud, kMenuPageFinaleHud) || FinaleRescueHudIsLive())) FinaleRescueHudPaint();
		RECT tankNoticeBounds{}, witchRageBounds{};
		if (customHudVisible && HudWantsDraw(TankNoticeTankEnabled() || TankNoticeHordeEnabled(), kMenuPageTankSpawnNotice))
			TankSpawnNoticePaint(tankNoticeBounds);
		if (customHudVisible && (HudMenuPage(kMenuPageTankRockNotice)
			|| HudLayoutPeer(g_optTankRockNotice, kMenuPageTankRockNotice)
			|| (g_optTankRockNotice && TankRockNoticeAnyLive())))
			TankRockNoticePaint();
		if (customHudVisible && (g_optThrowNoticeHud || (g_menuVisible && g_menuPage == kMenuPageThrowNoticeHud)))
			ThrowNoticeHudPaint();
		if (customHudVisible && HudWantsDraw(g_voiceHud.enabled, kMenuPageVoiceHud))
			VoiceHudPaint();
		if (customHudVisible && HudWantsDraw(g_upgradeAmmoHud.Wanted(), kMenuPageUpgradeAmmoHud))
			UpgradeAmmoHudPaint();
		if (customHudVisible && HudWantsDraw(g_optBwSelfHud, kMenuPageBwSelfHud))
			BwSelfHudPaint();
		if (customHudVisible && HudWantsDraw(g_optKillFeed, kMenuPageKillFeed))
			KillFeedPaint();
		if (customHudVisible && (HudWantsDraw(g_optMateLastLife, kMenuPageMateLast)
			|| HudWantsDraw(g_optMateLowHp, kMenuPageMateLow)
			|| HudWantsDraw(g_optMateSave, kMenuPageMateSave))) {
			const bool live = g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn()
				&& g_engine && EngInGame() && !EngDrawingLoading();
			if (live && g_optMateSave) WorldNoticeRescuePump();
			MateAlertPaint(live);
		}
		if (customHudVisible && (HudWantsDraw(g_optWitchStartleHud, kMenuPageWitchStartleHud)
			|| (g_optWitchStartleHud && g_witchStartleUntil)))
			WitchStartleHudPaint();
		if (customHudVisible && HudWantsDraw(LaserRoundNoticeEnabled(), kMenuPageLaserRoundNotice))
			LaserRoundNoticePaint(kMenuPageLaserRoundNotice);
		if (customHudVisible && HudWantsDraw(g_optSupplyScanHud, kMenuPageSupplyScanHud))
			SupplyScanHudPaint();
		if (drawPhase) DirectorPhaseHudPaint(directorBounds.phase);
		if (customHudVisible && HudWantsDraw(g_optRouteProgressHud, kMenuPageRouteProgressHud)) RouteProgressHudPaint();
		if (customHudVisible && (g_optKillStreakHud || g_killStreakShowUntil || HudMenuPage(kMenuPageKillStreakHud)))
			KillStreakHudPaint();
		if (customHudVisible && HudWantsDraw(g_optMapHud, kMenuPageMapProgressHud)) MapHudPaintHud();
		if (customHudVisible && HudWantsDraw(g_optTeamHud, kMenuPageTeamHealth)) TeamHudPaintHud();
		if (worldHudVisible && !g_worldHudRealism
			&& (HudWantsDraw(g_optTeamWorldHud, kMenuPageWorldHud) || TeamWorldNamesWanted()))
			TeamWorldHudPaint();
		if (worldHudVisible) WorldNoticePaint(suiteProgress && suiteFrame && HudSuitesReplacingStock());
		if (customHudVisible && HudWantsDraw(g_capHudSettings.enabled, kMenuPageControlHud)) CapHudPaint();
		if (customHudVisible && HudWantsDraw(g_optReviveHud, kMenuPageRescueProgressHud)) ReviveHudPaint();
		if (customHudVisible && HudWantsDraw(g_optTankTargetHud, kMenuPageTankTargetHud)) TankTargetHudPaint(tankNoticeBounds);
		if (customHudVisible && HudWantsDraw(g_optDamageSourceHud, kMenuPageDamageSourceHud)) DamageSourceHudPaint();
		if (customHudVisible && HudWantsDraw(g_optFriendlyFireHud, kMenuPageFriendlyFireHud)) FriendlyFireHudPaint();
		if (customHudVisible && HudWantsDraw(g_optSiAggroHud, kMenuPageSiAggroHud)) SiAggroHudPaint();
		if (customHudVisible && HudWantsDraw(g_optWitchRageHud, kMenuPageWitchRageHud)) WitchRageHudPaint(witchRageBounds);
		if (customHudVisible && HudWantsDraw(g_optWitchHpHud, kMenuPageWitchHpHud)) WitchHpHudPaint(witchRageBounds);
		if (customHudVisible && HudWantsDraw(g_optBossDmgBoardHud, kMenuPageBossDmgBoardHud)) BossDmgBoardPaint();
		if (customHudVisible && HudWantsDraw(g_optIgniteHud, kMenuPageIgniteHud)) IgniteHudPaint();
		const auto* progressOwner = suiteOwner && HudSuitePartEnabled(HudPartInteraction) ? suiteOwner : nullptr;
		if (customHudVisible && (progressOwner || HudWantsDraw(g_optInteractHud, kMenuPageInteractHud)))
			InteractHudPaint(progressOwner, interaction);
		if (customHudVisible && HudWantsDraw(g_optAdrenHud, kMenuPageAdrenalineHud)) AdrenHudPaint();
		if (customHudVisible && HudWantsDraw(g_optShoveHud, kMenuPageShoveHud)) ShoveHudPaint();
		if (customHudVisible && HudWantsDraw(g_optFireGateHud, kMenuPageFireGateHud)) FireGateHudPaint();
		if (customHudVisible && HudWantsDraw(g_optHazMolotov || g_optHazBileJar || g_optHazSpitter, kMenuPageHazardHud)) HazHudPaint();
		if (customHudVisible && (g_optAmmoHud || g_optAmmoHudSecClip || HudMenuPage(kMenuPageExtraAmmoHud)))
			AmmoHudPaintHud();
		if (customHudVisible && (g_ammoGauge.style != 0 || HudMenuPage(kMenuPageAmmoGfxHud)))
			AmmoGfxHudPaint();
		if (customHudVisible && hudOverlayFrame) {
			HudOverlayAmmoArcPaint();
			HudOverlayReloadRingPaint();
			HudOverlayFireGatePaint();
		}
		if (customHudVisible && HudWantsDraw(g_itemHudSettings.enabled, kMenuPageItemHud)) ItemHudPaint();
		if (g_silentSiSettings.enabled) SilentSiTick();
		if (customHudVisible && (SilentSiWarningHudWanted() || HudMenuPage(kMenuPageSiWarningHud)))
			SilentSiWarningHudPaint();
		if (customHudVisible && (g_optClientTongueCutHud || HudMenuPage(kMenuPageTongueCutHud)))
			TongueCutHudPaint();
		if (ClientUxDelayedSfxPending()) ClientUxPumpDelayedSfx();
		if (g_optClientLowHealthCue) ClientUxHealthCuePaintTick();
		if (ScriptExtrasActive()) ScriptExtrasPaint();
		if (!deferredElim && ClientUxScreenFadePending()) ClientUxPaintScreenFade();
		if (drawPressure) DirectorHudPaint(directorBounds.pressure);
		drawMarkers();
		if (deferredElim) {
			ElimPaintHud(directorBounds);
			if (ClientUxScreenFadePending()) ClientUxPaintScreenFade();
		}
		// Throw-landing prediction (Trace) and the acid scan are paused with the HUDs.
		if (g_throwLand.enabled && !g_optPauseSampling)
			ClientUxPaintThrowLand(worldHudVisible);
		if (AcidOutlineWanted() && !g_optPauseSampling) ClientUxAcidOutlineScanTick();
		if (worldHudVisible && AcidOutlineWanted()) ClientUxAcidOutlinePaint();
		if (g_optClientNoCorpseSi || g_optClientNoCorpseCi)
			ClientUxPaintNoCorpse();
		if (worldHudVisible && g_optClientInfectedHp) SiHealthInfectedHpPaint();
		if (worldHudVisible && (g_optStaggerHud || StaggerHudHasTarget())) StaggerHudPaint();
		if (worldHudVisible && TankRockPathEnabled()) TankRockPathPaint();
		if (worldHudVisible && CorpseMarkEnabled()) CorpseMarkPaint();
		if (worldHudVisible && DownedMarkEnabled()) DownedMarkPaint();
		if (worldHudVisible && SiHeadMarkWanted()) SiHeadMarkPaint();
		if (worldHudVisible && g_optWorldTankPredict) WorldTankPredictPaint();
		else if (g_wtpSlotCount > 0) WorldTankPredictClear();
		if (worldHudVisible && (g_optClientDmgNum || g_optWorldFriendlyFireDmgNum || ClientDmgNumHasActiveSlots()))
			ClientUxPaintDmgNums();
		if (DamageKillHudWanted() || (customHudVisible && HudMenuPage(kMenuPageDamageKillHud)))
			DamageKillHudPaint(worldHudVisible, customHudVisible);
		// Chapter stats (held key / settings preview), then the TAB board on top.
		if (customHudVisible || stockHudAvatars)
			ChapStatsAvatarPrefetch(customHudVisible, stockHudAvatars);
		if (customHudVisible && ChapStatsLiveWanted() && !scoreHudLayoutPreview)
			ChapStatsPaint(false);
		// TAB board last so it sits above every other Skeeto HUD while held.
		if (tabBoardVisible && !scoreHudLayoutPreview)
			TabBoardPaint();
		// Keep the score HUD above its peers on the layout page so its moving
		// preview remains visible even when another HUD uses the same screen area.
		if (scoreHudLayoutPreview || g_chapStatsSettings.scoreHud) ChapStatsScoreHudPaint();
	} else if (g_hudPostMissionQuiet && !gameUiVisible && !HudCustomHidden()
		&& TabBoardShowing()) {
		// Round end / finale / map-enter settle: the moment players want the board.
		// Text, fills and cached Steam avatars only; no HUD material icons here.
		// (The chapter stats snapshot already drew in ChapStatsTransitionPaint.)
		TabBoardPaint(true);
	} else if (stockHudAvatars && !gameUiVisible) {
		ChapStatsAvatarPrefetch(false, true);
	}
	// No custom HUD opened the block above, so nothing there can cover these.
	drawMarkers();
	// Audio consumers are not HUD visibility. Keep them on this Paint phase even
	// without a custom HUD, and never tick them twice.
	if (!g_hudPostMissionQuiet && !gameUiVisible) {
		if (g_optClientLowAmmoSound || g_optClientEmptyMagSound || g_optClientShellImpact || g_optGunReverb || g_optGunFeel)
			ClientUxLowAmmoPaintTick();
		HitFeedbackBloodSplatPaint();
	}
	// Rainie can start on mission_lost, which intentionally silences other HUDs.
	// This short text notice owns its gate and must also draw during that quiet.
	if (!gameUiVisible && !HudCustomHidden() && LastMusicNoticeWanted()) LastMusicNoticePaint();
}
