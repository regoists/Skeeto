#include "chapstats/skeeto_chapstats_lifecycle.h"

#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_world_state.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "hud/world/skeeto_map_hud.h"
#include "chapstats/skeeto_chapstats_display.h"
#include "chapstats/skeeto_chapstats_event_state.h"
#include "chapstats/skeeto_chapstats_lifecycle_host.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "chapstats/skeeto_chapstats_native.h"
#include "chapstats/skeeto_chapstats_paint.h"
#include "chapstats/skeeto_chapstats_panel_assets.h"
#include "chapstats/skeeto_chapstats_score_config.h"
#include "chapstats/skeeto_chapstats_roster.h"
#include "settings/skeeto_chapstats_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "tab/skeeto_tab_avatar.h"

static void ChapStatsAvatarFlush() {
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	TabAvatarUploadTick(2);
}

static void ChapStatsClearAll() {
	ChapStatsClearScoreToasts();
	ChapStatsSetClear(ChapStatsLiveRecords());
	ChapStatsSnapshotReset();
	ChapStatsResetPanelWarmup();
	ChapStatsNativeDisarm();
	ChapStatsDisplayReset();
	ChapStatsResetTankDedup(true);
	ChapStatsNatRelease();
}

void ChapStatsFreezeChapter() {
	ChapStatsFreezeRecords();
	ChapStatsSnapshotMarkFrozen(GetTickCount());
	ChapStatsResetPanelWarmup();
	ChapStatsNativeDisarm();
	wchar_t campaign[64], chapter[64];
	MapHudCopyDisplayNames(g_lastChapterMap, campaign, 64, chapter, 64);
	ChapStatsSnapshotSetLocation(g_lastChapterMap, campaign, chapter);
	// Account for the next chapter immediately — do not wait for round_start.
	// Human userid is stable across maps; bots get new userids — both must wipe.
	ChapStatsSetClear(ChapStatsLiveRecords());
	ChapStatsClearScoreToasts();
	ChapStatsResetTankDedup(true);
	ChapStatsNativeRestartSearch();
	ChapStatsResetPage();
}

ChapStatsPhase ChapStatsPreparePaint() {
	if (!g_chapStatsSettings.enabled || !g_engine || !EngConnected())
		return ChapStatsPhase::Reset;
	if (!ChapStatsSnapshotPending()) return ChapStatsPhase::Live;
	// Resolve the last copied damage before refreshing the outgoing roster,
	// even during loading. A cancelled settlement must not freeze new rows.
	ChapStatsDrainPendingDamage();
	if (!ChapStatsSnapshotConsumeRequest()) return ChapStatsPhase::Live;
	ChapStatsRefreshPlayers();
	return ChapStatsPhase::BeforeFreeze;
}

void ChapStatsFinishPaint(ChapStatsPhase phase) {
	if (phase == ChapStatsPhase::Reset) {
		if (ChapStatsLiveRecords().n || ChapStatsSnapshot().valid || ChapStatsHeld() || ChapStatsSnapshotPending())
			ChapStatsClearAll();
		return;
	}
	if (phase == ChapStatsPhase::BeforeFreeze) {
		ChapStatsFreezeChapter();
		ChapStatsAvatarFlush();
		ChapStatsWarmPanel();
	}
	// Event freezes leave fonts and faces cold until the next in-game Paint.
	if (ChapStatsSnapshot().valid && EngInGame() && !EngDrawingLoading())
		ChapStatsWarmPanel();
	if (!EngInGame() || EngDrawingLoading()) return;
	if (ChapStatsSnapshot().valid && !g_hudPostMissionQuiet
		&& ChapStatsSnapshotExpire(GetTickCount())) {
		ChapStatsNativeDisarm();
		ChapStatsSetClear(ChapStatsFrozenRecords());
		ChapStatsNativeReleaseIfTracked();
	}
}

void ChapStatsTransitionPaint(bool uiPanels, bool inGamePanels) {
	if (!g_chapStatsSettings.enabled) return;
	if (!uiPanels && !inGamePanels) return;
	if (!ChapStatsSnapshot().valid) return;
	const bool loading = g_engine && EngDrawingLoading();
	const bool inGame = g_engine && EngInGame();
	const bool gameUi = ChapStatsGameUiVisible();
	// Align with stock: paint only after settle is armed, and only while the stock
	// page would be up (loading / !inGame / transition_stats visible) — not the
	// door-close head or the post-load quiet tail.
	const bool nativePhase = ChapStatsNativeInSettlePhase(loading, inGame);
	const bool quietOk = ChapStatsQuietWanted() && nativePhase;
	if (quietOk && uiPanels && !(gameUi && inGame && !loading)
		&& g_chapStatsSettings.view != 2) {
		SurfDrawingLease drawing;
		if (drawing.ready) {
			const bool drew = ChapStatsPaint(true);
			if (drew) SurfFillFlush();
		}
	}
}

void ChapStatsOnToggle() {
	ChapStatsClearAll();
	if (g_chapStatsSettings.enabled && g_chapStatsSettings.score) ChapStatsScoreLoad();
}
