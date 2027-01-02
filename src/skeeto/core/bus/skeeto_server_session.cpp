#include "bus/skeeto_server_session.h"
#include "bus/engine/skeeto_server_rules.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/skeeto_world_lifecycle.h"
#include "bus/skeeto_world_state.h"
#include "clientux/listen/skeeto_listen_local_externs.h"
#include "clientux/music/skeeto_last_music.h"
#include "clientux/system/skeeto_laser_round.h"
#include "clientux/system/skeeto_skt_cvar.h"
#include "clientux/system/skeeto_tank_predict.h"
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "hud/satellite/skeeto_netgraph_hud_externs.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "shared/skeeto_runtime.h"
#include "ui_esc/skeeto_escui_editor.h"
#include "ui_main/skeeto_mainui_background.h"
#include "ui_main/skeeto_mainui_battle_capture.h"
#include "ui_main/skeeto_mainui_services.h"
#include "view/skeeto_freecam_fpb.h"
#include "view/skeeto_tps_aim.h"

#include <atomic>
#include <cstring>

bool g_worldHudRealism = false;

// Remote mod-ban: Left4DHooks l4d2_addons_eclipse is FCVAR_NOTIFY only — the client
// never has that ConVar. Engine copies SVC_ServerInfo+0x5D into server_spawn.vanilla.
// sv_pure whitelist is a second lock. Recheck on event / connect / LevelInit / map-enter.
static std::atomic_bool g_pureSuppress{ false };
static std::atomic<int> g_eclipseVanilla{ -1 }; // -1 unknown, 0 addons on, 1 vanilla
static std::atomic_bool g_policyDirty{ false };

void ServerSessionOnSpawn(bool vanilla) {
	g_eclipseVanilla.store(vanilla ? 1 : 0, std::memory_order_relaxed);
	g_policyDirty.store(true, std::memory_order_release);
	Log("server_spawn vanilla=%d (addons %s)", vanilla ? 1 : 0, vanilla ? "off" : "on");
}

bool SkeetoFeaturesOn() {
	return !g_pureSuppress.load(std::memory_order_relaxed);
}

static void PurePolicyApply(bool lock, int eclipse, int pureMode, const char* mode, const char* trigger) {
	const bool was = g_pureSuppress.exchange(lock);
	if (lock == was) return;
	if (lock) {
		MenuForceClose();
		NetGraphHudApplyVanilla(false);
		SktCvarSuspendLive();
		Log("eclipse=%d sv_pure=%d mp_gamemode=%s — Skeeto features off (mod-ban policy) [%s]",
			eclipse, pureMode, mode ? mode : "?", trigger);
	} else {
		SktCvarResumeLive();
		if (g_optNetGraphHud) NetGraphHudApplyVanilla(true);
		Log("server policy clear — Skeeto features on (eclipse=%d sv_pure=%d mp_gamemode=%s) [%s]",
			eclipse, pureMode, mode ? mode : "?", trigger);
	}
}

void ServerSessionRecheckPolicy(const char* trigger) {
	const char* mode = ReadMpGamemode();
	g_worldHudRealism = mode && _stricmp(mode, "realism") == 0;
	const bool listen = ListenIsHost();
	const int eclipse = g_eclipseVanilla.load(std::memory_order_relaxed);
	const int pureMode = ReadClientSvPureMode();
	const bool lock = !listen && (eclipse == 1 || pureMode >= 1);
	Log("mod-ban probe: eclipse=%d sv_pure=%d lock=%d listen=%d gamemode=%s [%s]",
		eclipse, pureMode, lock ? 1 : 0, listen ? 1 : 0, mode ? mode : "?", trigger ? trigger : "?");
	PurePolicyApply(lock, eclipse, pureMode, mode, trigger);
}

// Edge-triggered on Paint. LevelInit also rechecks on the game thread.
void ServerSessionPaint(bool connected, bool ingame) {
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;

	static bool wasConnected = false;
	static bool wasInGame = false;

	if (!connected) {
		if (wasConnected) {
			g_eclipseVanilla.store(-1, std::memory_order_relaxed);
			g_policyDirty.store(false, std::memory_order_relaxed);
			if (g_pureSuppress.exchange(false)) {
				SktCvarResumeLive();
				Log("server policy: disconnected — Skeeto features re-enabled");
			}
			FreeCamEndSession();
			FpbEndSession();
			// Drop menu black-hold so disconnect→homepage cannot open under a stuck cover.
			BackgroundResetHoldBudget();
			// L4D2 无 game_disconnect 事件；退服清理只靠已验证的 !connected 边沿。
			TpsAimRequestReset();
			LastMusicRequestReset();
			ClientWorldInvalidateMap();
			MainUiBattleOnDisconnect();
			LaserRoundRequestClear();
			WorldTankPredictClear();
			EscUiSetServerMax(0);
			if (TryAcquireSRWLockExclusive(&g_mainUiServerLock)) {
				g_mainUiCurrentServer = MainUiServerRecord{};
				ReleaseSRWLockExclusive(&g_mainUiServerLock);
			}
		}
		wasConnected = false;
		wasInGame = false;
		g_worldHudRealism = false;
		return;
	}

	const bool connectEdge = !wasConnected;
	const bool mapEdge = ingame && !wasInGame;
	const bool eventEdge = g_policyDirty.exchange(false, std::memory_order_acquire);
	wasConnected = true;
	wasInGame = ingame;

	if (connectEdge || eventEdge || mapEdge) {
		const char* why = connectEdge ? "connect" : (eventEdge ? "server_spawn" : "map_enter");
		ServerSessionRecheckPolicy(why);
	}
}
