#include "hud/team/skeeto_idle_swap_hud.h"
#include "bus/helpers/skeeto_player_info.h"
#include "shared/skeeto_runtime.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "bus/skeeto_paint_boundary.h"

static DWORD g_idleSwapHudQuietUntil = 0;

// Remote-server only: defer vgui walks + entity HUD while pawn/observer settle after idle-swap.
void IdleSwapHudClearQuiet() {
	g_idleSwapHudQuietUntil = 0;
}

bool IdleSwapHudQuietActive() {
	if (g_listenHost.load(std::memory_order_relaxed)) return false;
	const DWORD until = g_idleSwapHudQuietUntil;
	if (!until) return false;
	const DWORD now = GetTickCount();
	if ((LONG)(now - until) >= 0) {
		IdleSwapHudClearQuiet();
		return false;
	}
	// Do not end early on one observer/team sample: remote idle/takeover snapshots can
	// flip several times while VGUI destroys and recreates survivor panels.
	return true;
}

void IdleSwapHudOnSwapEvent(const char* evName, int playerUid, int botUid) {
	if (g_listenHost.load(std::memory_order_relaxed)) return; // remote server idle/takeover only
	if (!evName || (playerUid <= 0 && botUid <= 0)) return;
	if (g_localUserId <= 0)
		RefreshLocalUserId();
	if (g_localUserId <= 0 || (playerUid != g_localUserId && botUid != g_localUserId))
		return;
	const bool takeover = (evName[0] == 'b'); // bot_player_replace
	const DWORD ms = takeover ? 700u : 400u;
	const DWORD now = GetTickCount();
	// A burst of replace events belongs to the same transition.
	if (g_idleSwapHudQuietUntil && (LONG)(now - g_idleSwapHudQuietUntil) < 0) return;
	g_idleSwapHudQuietUntil = now + ms;
	Log("idle-swap hud quiet max=%lums [%s] listen=0", (unsigned long)ms, evName);
}

bool IdleSwapDeferEntityHud(bool menuPreview) {
	if (menuPreview) return false;
	if (g_hudPostMissionQuiet) return true;
	return IdleSwapHudQuietActive();
}
