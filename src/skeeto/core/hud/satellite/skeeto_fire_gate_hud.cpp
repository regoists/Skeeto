#include "hud/shared/skeeto_hud_finish.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/satellite/skeeto_fire_gate_hud.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/satellite/skeeto_hud.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "clientux/system/skeeto_reload_progress.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"

bool g_optFireGateHud = false;
bool g_fireGateHudReload=true,g_fireGateHudFire=true;
bool g_fireGateHudAbs = true; // always absolute from center after first place
int g_fireGateHudOffX = 0; // from screen center
int g_fireGateHudOffY = 0;
int g_fireGateHudSize = 56; // radius px at 1080p-ish; clamped
int g_fireGateHudSide = 0; // 0下 1上 2左 3右 — arc opens away from crosshair

void FireGateHudResetPos() {
	g_fireGateHudOffX = 0;
	g_fireGateHudOffY = 0;
	g_fireGateHudAbs = true; // always absolute from center after first place
}
void ClampFireGateHud() {
	ClampHudAbsCoord(g_fireGateHudAbs, &g_fireGateHudOffX, &g_fireGateHudOffY, -2000, 2000);
	if (g_fireGateHudSize < 36) g_fireGateHudSize = 36;
	if (g_fireGateHudSize > 180) g_fireGateHudSize = 180;
	if (g_fireGateHudSide < 0) g_fireGateHudSide = 0;
	if (g_fireGateHudSide > 3) g_fireGateHudSide = 3;
}
void FireGateHudNudgeScreen(int dx, int dy) {
	if (!dx && !dy) return;
	g_fireGateHudAbs = true;
	g_fireGateHudOffX += dx;
	g_fireGateHudOffY += dy;
	ClampFireGateHud();
	RequestDeferredSettingsSave(GetTickCount() + 800);
}

static bool FireGateHudSample(bool* reloadOut, float* fireRemainOut, float* reloadFracOut) {
	return ReloadProgressSample(reloadOut, reloadFracOut, fireRemainOut);
}

void FireGateHudPaint() {
	if(!g_fireGateHudReload && !g_fireGateHudFire)return;
	const bool preview = HudMenuPage(29);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optFireGateHud, 29)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;

	bool reloading = false;
	float fireRem = 0.f, reloadFrac = 0.f;
	bool on = FireGateHudSample(&reloading, &fireRem, &reloadFrac);
	reloading = reloading && g_fireGateHudReload; if(!g_fireGateHudFire)fireRem=0.f;
	on=on && (reloading || fireRem>.04f);
	if ((preview || HudLayoutPeer(g_optFireGateHud, 29)) && !on) {
		on = true;
		reloading = g_fireGateHudReload;
		reloadFrac = 0.62f;
		fireRem = g_fireGateHudFire ? 0.35f : 0.f;
	}
	if (!on) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	ClampFireGateHud();

	// Centered radial — nudge offsets from screen center (not glass panel).
	if (!g_fireGateHudAbs) {
		g_fireGateHudOffX = 0;
		g_fireGateHudOffY = 0;
		g_fireGateHudAbs = true;
		RequestDeferredSettingsSave(GetTickCount() + 800);
	}
	const int cx = sw / 2 + g_fireGateHudOffX;
	const int cy = sh / 2 + g_fireGateHudOffY;
	const int R = g_fireGateHudSize;
	// Match the original turn direction and timing. Keep the tracks distinct
	// at the smallest radius and preserve the reticle's open center.
	const int side = g_fireGateHudSide;
	if (g_fireGateHudReload)
		skfinish::Arc(cx, cy, R, side, reloading ? reloadFrac : 0.f, false, RGB(213, 139, 255));
	if (g_fireGateHudFire) {
		const float edge = fireRem > .04f ? 1.f - fireRem / .85f : 1.f;
		skfinish::Arc(cx, cy, skfinish::InnerArcRadius(R), side, edge, true, RGB(98, 240, 191));
	}
}
