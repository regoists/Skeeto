#include "hud/shared/skeeto_hud_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "settings/skeeto_settings_save_schedule.h"

#include <algorithm>

int g_hudResolutionScalePct = 100;
int g_hudResolutionScaleRawPct = 100;

namespace {
constexpr int kMaxX = 7680;
constexpr int kMaxY = 4320;

int ScalePixels(int base, int scalePct, int resolutionPct) {
	const int scale = HudClampScale(scalePct);
	return (std::max)(1, (base * scale * resolutionPct + 5000) / 10000);
}
} // namespace

void HudRefreshResolutionScale() {
	int raw = 100;
	int sw = 0, sh = 0;
	if (SurfGetScreenSize(&sw, &sh)) {
		raw = (sh * 100 + 540) / 1080;
		raw = std::clamp(((raw + 2) / 5) * 5, 65, 200);
	}
	g_hudResolutionScaleRawPct = raw;
	g_hudResolutionScalePct = g_optHudResolutionScale ? raw : 100;
}

int HudClampScale(int scalePct) {
	const int scale = std::clamp(scalePct, kHudScaleMin, kHudScaleMax);
	return ((scale + kHudScaleStep / 2) / kHudScaleStep) * kHudScaleStep;
}

int HudScalePx(int base, int scalePct) {
	return ScalePixels(base, scalePct, g_hudResolutionScalePct);
}

int HudScalePxPanel(int base, int scalePct, bool panelResScale) {
	return ScalePixels(base, scalePct, panelResScale ? g_hudResolutionScaleRawPct : 100);
}

void HudClampFont(int* font) {
	if (font) *font = std::clamp(*font, kHudFontMin, kHudFontMax);
}

int HudFontPx(int base) {
	// Match the actual Surface glyph height, including the minimum at 720p.
	const int pixels = (base * g_hudResolutionScalePct + 50) / 100;
	return std::clamp(pixels, kSurfOwnedFontMinPx, kSurfOwnedFontMaxPx);
}

int HudSmLayoutBase(int layoutMain) {
	return (std::max)(16, layoutMain * 3 / 4);
}

void ClampHudAbsCoord(bool abs, int* ox, int* oy, int oxLo, int oxHi) {
	if (!ox || !oy) return;
	*ox = std::clamp(*ox, abs ? 0 : oxLo, abs ? kMaxX : oxHi);
	*oy = std::clamp(*oy, 0, abs ? kMaxY : 600);
}

void ClampHud6(int* align, int* ox, int* oy, int* font, bool abs) {
	*align = std::clamp(*align, 0, 5);
	const bool middle = *align == 4 || *align == 5;
	ClampHudAbsCoord(abs, ox, oy, middle ? -400 : 0, middle ? 400 : 600);
	HudClampFont(font);
}

void HudPlacePanel(int sw, int sh, int pw, int ph, int align, int ox, int oy, int* x, int* y) {
	int px = ox, py = oy;
	if (align == 4 || align == 5)
		px = (sw - pw) / 2 + ox;
	else if (align == 1 || align == 3)
		px = sw - pw - ox;
	if (align == 2 || align == 3 || align == 5)
		py = sh - ph - oy;
	// An oversized anchored panel keeps its far edge on screen. Absolute
	// placement below instead keeps the origin non-negative.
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
	if (*abs) {
		HudPlaceAbs(sw, sh, pw, ph, *ox, *oy, x, y);
		return;
	}
	HudPlacePanel(sw, sh, pw, ph, align, *ox, *oy, x, y);
	*ox = *x;
	*oy = *y;
	*abs = true;
	RequestDeferredSettingsSave(GetTickCount() + 800u);
}

void HudNudgeAbs(bool* abs, int* ox, int* oy, int align, int dx, int dy) {
	if (!dx && !dy) return;
	if (abs && ox && oy && !*abs) {
		int sw = 0, sh = 0;
		if (SurfGetScreenSize(&sw, &sh)) {
			// A move can precede the first measured frame. Use the established
			// default footprint only for that initial anchor conversion.
			HudPlacePanel(sw, sh, 240, 72, align, *ox, *oy, ox, oy);
			*abs = true;
		}
	}
	if (ox) *ox += dx;
	if (oy) *oy += dy;
	if (ox) *ox = std::clamp(*ox, 0, kMaxX);
	if (oy) *oy = std::clamp(*oy, 0, kMaxY);
	RequestDeferredSettingsSave(GetTickCount() + 400u);
}
