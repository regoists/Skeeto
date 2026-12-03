// Platform Surface / HUD layout helpers (Phase F wave 1). Decls in skeeto_surf_helpers.h.
#include "skeeto_surf_helpers.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_proxy_bridge.h"

extern int g_hudResolutionScalePct;


void ClampHudAbsCoord(bool abs, int* ox, int* oy, int oxLo, int oxHi) {
	if (!ox || !oy) return;
	if (abs) {
		if (*ox < 0) *ox = 0;
		if (*oy < 0) *oy = 0;
		if (*ox > 7680) *ox = 7680;
		if (*oy > 4320) *oy = 4320;
		return;
	}
	if (*ox < oxLo) *ox = oxLo;
	if (*ox > oxHi) *ox = oxHi;
	if (*oy < 0) *oy = 0;
	if (*oy > 600) *oy = 600;
}
void HudPlacePanel(int sw, int sh, int pw, int ph, int align, int ox, int oy, int* x, int* y) {
	int px = ox, py = oy;
	if (align == 4 || align == 5)
		px = (sw - pw) / 2 + ox;
	else if (align == 1 || align == 3)
		px = sw - pw - ox;
	if (align == 2 || align == 3 || align == 5)
		py = sh - ph - oy;
	if (px < 0) px = 0;
	if (py < 0) py = 0;
	if (px + pw > sw) px = sw - pw;
	if (py + ph > sh) py = sh - ph;
	*x = px;
	*y = py;
}

void HudPlaceAbs(int sw, int sh, int pw, int ph, int ox, int oy, int* x, int* y) {
	int px = ox, py = oy;
	if (px < 0) px = 0;
	if (py < 0) py = 0;
	if (pw > 0 && px + pw > sw) px = sw - pw;
	if (ph > 0 && py + ph > sh) py = sh - ph;
	if (px < 0) px = 0;
	if (py < 0) py = 0;
	*x = px;
	*y = py;
}

void HudFinalizePos(bool* abs, int* ox, int* oy, int align, int sw, int sh, int pw, int ph, int* x, int* y) {
	if (!abs || !ox || !oy || !x || !y) return;
	if (!*abs) {
		HudPlacePanel(sw, sh, pw, ph, align, *ox, *oy, x, y);
		*ox = *x;
		*oy = *y;
		*abs = true;
		g_settingsDirty = true;
		g_settingsSaveAt = GetTickCount() + 800;
		return;
	}
	HudPlaceAbs(sw, sh, pw, ph, *ox, *oy, x, y);
}


int HudClampScale(int s) {
	if (s < kHudScaleMin) s = kHudScaleMin;
	if (s > kHudScaleMax) s = kHudScaleMax;
	s = ((s + kHudScaleStep / 2) / kHudScaleStep) * kHudScaleStep;
	if (s < kHudScaleMin) s = kHudScaleMin;
	return s;
}

int HudScalePx(int base, int scalePct) {
	const int s = HudClampScale(scalePct);
	const int autoPct = g_hudResolutionScalePct;
	int n = (base * s * autoPct + 5000) / 10000;
	return n < 1 ? 1 : n;
}

bool MenuEnsureSurf() {
	if (g_surf) return true;
	g_surf = GetIface("vguimatsurface.dll", "VGUI_Surface031");
	return g_surf && IfaceAlive(g_surf);
}
