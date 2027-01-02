#include "bus/skeeto_world_lifecycle.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/skeeto_world_state.h"
#include "chapstats/skeeto_chapstats_roster.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "clientux/combat/skeeto_si_health.h"
#include "clientux/loading/skeeto_fastload_game_pump.h"
#include "clientux/system/skeeto_catalog_precache.h"
#include "clientux/system/skeeto_cfg_override_impl.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "clientux/system/skeeto_game_events.h"
#include "clientux/system/skeeto_laser_round.h"
#include "clientux/system/skeeto_local_play.h"
#include "clientux/system/skeeto_reload_progress.h"
#include "clientux/system/skeeto_screenfade.h"
#include "clientux/system/skeeto_skt_cvar.h"
#include "clientux/system/skeeto_throw_land.h"
#include "hud/ammo/skeeto_overlay_frame.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include "hud/satellite/skeeto_item_hud.h"
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "hud/satellite/skeeto_netgraph_hud_externs.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "hud/suites/skeeto_hud_suites.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/team/skeeto_team_roster.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "shared/skeeto_runtime.h"
#include "view/skeeto_cf_xhair.h"
#include "view/skeeto_freecam_fpb.h"
#include "view/skeeto_xhair_engine.h"
#include "view/skeeto_xhair_runtime.h"
#include "view/skeeto_xhair_style.h"

#include <cstring>

char g_lastChapterMap[64]{};
std::atomic<unsigned> g_campaignMapEpoch{1};
std::atomic_bool g_hudPostMissionQuiet{false};
static bool g_mapRoundStartSeen = false;
std::atomic<DWORD> g_levelInitResetRequestedAt{0};
std::atomic_bool g_mapEnterGameThreadResetPending{false};
std::atomic_bool g_mapEnterCvarReapplyPending{false};

void ClientWorldInvalidateMap() {
	g_campaignMapEpoch.fetch_add(1, std::memory_order_relaxed);
}

void ClientWorldEnterChapter(const char* mapName) {
	const bool sameMap = mapName && mapName[0] && g_lastChapterMap[0]
		&& _stricmp(g_lastChapterMap, mapName) == 0;
	DamageKillHudOnChapter(sameMap);
	ElimOnChapterLoad(sameMap);
	if (!mapName || !mapName[0]) {
		g_lastChapterMap[0] = 0;
		return;
	}
	strncpy(g_lastChapterMap, mapName, sizeof(g_lastChapterMap) - 1);
	g_lastChapterMap[sizeof(g_lastChapterMap) - 1] = 0;
}

void ClientWorldMissionLost() {
	DamageKillHudOnMissionLost();
	ElimOnMissionLost();
}

void HudPostMissionQuietBegin(const char* why) {
	SiPresenceHudRequestReset();
	if (g_hudPostMissionQuiet.exchange(true, std::memory_order_relaxed)) return;
	// The static crosshair is an ownerless topmost layered window.  Do not carry
	// that HWND across renderer/map transitions: its UI thread will release it
	// now, and XhairTick recreates it when the new map is no longer loading.
	XhairResetWindowOnBoundary();
	Log("hud post-mission quiet on [%s]", why ? why : "?");
}

static void HudPostMissionQuietClear(const char* why) {
	if (!g_hudPostMissionQuiet.exchange(false, std::memory_order_relaxed)) return;
	Log("hud post-mission quiet off [%s]", why ? why : "?");
}

void HudMapEnterStableArm(WorldEntry entry) {
	ClientUxForceCvarsOnMapEnter();
	SiPresenceHudRequestReset();
	if (LaserRoundNoticeEnabled()) LaserRoundRequestArm(); // LevelInit also covers loads with no loading Paint.
	g_mapRoundStartSeen = entry == WorldEntry::RoundStart;
	g_levelInitResetRequestedAt.store(GetTickCount(), std::memory_order_relaxed);
	g_mapEnterGameThreadResetPending.store(true, std::memory_order_release);
	g_mapEnterCvarReapplyPending.store(true, std::memory_order_release);
	// Drop free-cam flight / FPB decorate before the first new-map view; Paint may lag one frame.
	if (GetCurrentThreadId() == g_paintTid || !g_paintTid) {
		FreeCamEndSession();
		FpbEndSession();
	}
	HudPostMissionQuietClear(entry == WorldEntry::RoundStart ? "round_start" : "LevelInit");
}

// Paint owns feature teardown. A loading frame can report disconnected; do
// not consume the connection edge or cancel a pending map entry on that frame.
void PumpClientWorldTransition(bool connected, bool playable, bool loading) {
	ElimPersistApplyLoaded();
	static bool hadConnection = false;
	static bool hadPlayableWorld = false;
	const bool disconnected = hadConnection && !connected && !loading && !playable;
	const bool leavingWorld = hadPlayableWorld && !playable;
	const bool enteringWorld = !hadPlayableWorld && playable;
	if (leavingWorld || enteringWorld)
		MenuForceClose();
	if (enteringWorld || disconnected) {
		InvalidateLocalUserId();
		IdleSwapHudClearQuiet();
		if (ElimPersistOnWorldBoundary(disconnected))
			g_lastChapterMap[0] = 0;
	}
	if (leavingWorld) XhairHideNow();
	if (enteringWorld) {
		const DWORD now = GetTickCount();
		ThrowLandOnWorldEnter(now);
		LocalPlayInvalidateCharacterOffset();
		// The first ready Paint also covers startup and a missed LevelInit.
		// An already armed reset is consumed below, even after a long load.
		const DWORD levelAt = g_levelInitResetRequestedAt.load(std::memory_order_relaxed);
		if (!levelAt || now - levelAt > 10000u) {
			g_mapEnterGameThreadResetPending.store(true, std::memory_order_release);
			g_mapEnterCvarReapplyPending.store(true, std::memory_order_release);
			HitFeedbackRequestOverlayClear();
		} else if (!g_mapEnterGameThreadResetPending.load(std::memory_order_acquire)) {
			// A short loading interruption can follow an already consumed chapter reset.
			HitFeedbackResetStyleStreaks();
		}
	}
	if (connected || playable) hadConnection = true;
	hadPlayableWorld = playable;
	if (disconnected) {
		hadConnection = false;
		g_mapEnterGameThreadResetPending.store(false, std::memory_order_release);
		g_mapEnterCvarReapplyPending.store(false, std::memory_order_release);
		g_levelInitResetRequestedAt.store(0, std::memory_order_relaxed);
		DamageKillHudOnDisconnect();
		ChapStatsResetIdleKills();
	}
	if (leavingWorld || disconnected) {
		CfXhairBoundaryReset();
		NetGraphHudClearSample();
		ClientUxResetShotCues();
		HitFeedbackClearOnMapBoundary();
		TeamHudResetSurvivorSetCache();
		TeamHudResetRuntimeState();
		ItemHudClearSample();
		ReloadProgressReset();
		HudLayerResetReload();
		HudSuitesReset();
	}
}

void PumpGameThreadMapEnterReset() {
	if (!g_mapEnterGameThreadResetPending.load(std::memory_order_acquire))
		return;
	if (!g_paintInGame.load(std::memory_order_relaxed)
		|| g_paintLoading.load(std::memory_order_relaxed)) {
		return;
	}
	if (g_mapEnterGameThreadResetPending.exchange(false, std::memory_order_acq_rel)) {
		// This Paint consumes pending before FeedbackCatalogPump can see it.
		// Cancel unfinished work even when no loading Paint preceded this map.
		FeedbackCatalogSuspendRecovery();
		CfXhairBoundaryReset();
		NetGraphHudClearSample();
		ClientUxResetShotCues();
		HitFeedbackClearOnMapBoundary();
		SiHealthResetCombatCache();
		TeamHudResetSurvivorSetCache();
		TeamHudResetRuntimeState();
		ItemHudClearSample();
		ReloadProgressReset();
		HudLayerResetReload();
		HudSuitesReset();
		// Receiving round_start proves that this listener pod survived the map
		// boundary. Avoid removing and re-adding the whole event set on the same
		// Paint that releases HUDs; only repair a genuinely missing/stale binding.
		if (!GameEventsListening() || !g_mapRoundStartSeen)
			GameEventsEnsureListeners();
		HudPostMissionQuietClear("map-enter-paint");
		Log("map enter: feedback/listener reset on first ready Paint");
	}
}

void ClientUxApplyMapStableCvars() {
	// Without early view, IsDrawingLoadingImage stays up until this freeze
	// clears, so the chapter exec lands at the real start. Early view hides
	// that plaque first; consuming the one-shot exec then lets the later
	// start overwrite it. Chapter changes usually are not frozen here.
	if (FastLoadHoldsFrozenPreview())
		return;
	if (!g_mapEnterCvarReapplyPending.exchange(false, std::memory_order_acq_rel))
		return;
	SktCvarReapplyOnMapEnter();
	ClientUxApplyForceCvars(true);
	ClientPerfPump(true);
	ClientUxApplyDirectorHud(true);
	NetGraphHudApplyVanilla(g_optNetGraphHud && SkeetoFeaturesOn());
	ClientUxApplyViewRoll(true);
	// Chapter edge: restore earlier preset leftovers, then exec current only.
	CfgOvOnChapterStart();
	// A map may reset the engine circle Cvars. Re-arm only when the ring owns
	// them; a completely disabled crosshair must have zero chapter-edge writes.
	if (g_xhairSettings.enabled || g_xhairSettings.ringEnabled || g_xhairSettings.textureEnabled || XhairEngineHasOverride())
		XhairEngineInvalidate();
}
