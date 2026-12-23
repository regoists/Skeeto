#include "hud/satellite/skeeto_fire_gate_hud.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/satellite/skeeto_fire_gate_hud_bus_externs.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <cmath>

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

static float FireGateHudArcBiasRad() {
	// Bottom arc: 0.15π..0.85π (bulge down). Rotate for top/left/right.
	const float pi = 3.14159265f;
	switch (g_fireGateHudSide) {
	case 1: return pi;           // top — bulge up
	case 2: return pi * 0.5f;    // left
	case 3: return -pi * 0.5f;   // right
	default: return 0.f;         // bottom (default)
	}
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
	const float pi = 3.14159265f;
	const float bias = FireGateHudArcBiasRad();
	const float aStart = pi * 0.15f + bias;
	const float aEnd = pi * 0.85f + bias;

	// Track (idle rail)
	if(g_fireGateHudReload)SurfDrawArc(cx, cy, R, aStart, aEnd, 24, 40, 50, 70, 90);
	if(g_fireGateHudFire)SurfDrawArc(cx, cy, R - 6, aStart, aEnd, 20, 30, 40, 55, 70);

	// This is the only in-game reload arc; the separate reload-ring overlay has its own switch.
	if (reloading) {
		const float aFill = aStart + (aEnd - aStart) * reloadFrac;
		SurfDrawArc(cx, cy, R, aStart, aFill, 28, 180, 90, 255, 230);
		SurfDrawArc(cx, cy, R - 1, aStart, aFill, 28, 220, 160, 255, 120);
		// Tick marks at ends
		const int tx0 = cx + (int)(cosf(aStart) * (R + 4));
		const int ty0 = cy + (int)(sinf(aStart) * (R + 4));
		const int tx1 = cx + (int)(cosf(aFill) * (R + 4));
		const int ty1 = cy + (int)(sinf(aFill) * (R + 4));
		SurfColor(200, 140, 255, 255);
		SurfFill(tx0 - 1, ty0 - 1, tx0 + 2, ty0 + 2);
		SurfFill(tx1 - 1, ty1 - 1, tx1 + 2, ty1 + 2);
	}

	if (fireRem > 0.04f) {
		float f = fireRem / 0.85f;
		if (f > 1.f) f = 1.f;
		const float aFill = aStart + (aEnd - aStart) * (1.f - f);
		SurfDrawArc(cx, cy, R - 7, aFill, aEnd, 22, 80, 230, 180, 220);
	}

	if (preview) {
		SurfColor(180, 120, 255, 140);
		SurfOutline(cx - R - 8, cy - 8, cx + R + 8, cy + R + 8);
	}
}

// =============================================================================
