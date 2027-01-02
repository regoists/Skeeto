#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/engine/skeeto_netvars.h"
#include "hud/ammo/skeeto_weapon_capacity.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/world/skeeto_ammo_map_hud_runtime.h"

#include "hud/satellite/skeeto_hud.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_frame.h"

#include "settings/skeeto_elim_hud_settings.h"
#include <algorithm>
#include <cstdio>

// Ammo / ammo-gfx / upgrade-ammo HUD paint. Settings + clamp live here; bus calls paint entry points only.


bool g_optAmmoHud = false;
bool g_optAmmoHudClipOnly = false;
bool g_optAmmoHudSecClip = false; // show secondary (pistol/magnum/saw) magazine
int g_ammoGfxStyle = 0;     // 0 off / 1 segments / 3 straight bar; 2 is retired
int g_ammoGfxPos = 3;       // bar: 0 up / 1 down / 2 left / 3 right; default right
int g_ammoGfxScale = 100;   // 50-200 shared
bool g_ammoSegAbs = false;  // segment free XY
int g_ammoSegOffX = 0;
int g_ammoSegOffY = 0;
bool g_ammoHudAbs = false;
int g_ammoHudOffX = 0;
int g_ammoHudOffY = 0;
int g_ammoHudFont = 36;
int g_ammoHudScale = 100;
int g_ammoHudLayoutFont = 36;
UpgradeAmmoHudSettings g_upgradeAmmoHud;
bool g_upgradeAmmoHudAbs = false;
int g_upgradeAmmoHudAlign = 4;
int g_upgradeAmmoHudOffX = 0;
int g_upgradeAmmoHudOffY = 0;
int g_upgradeAmmoHudScale = 100;

void ClampAmmoHud() {
	ClampHudAbsCoord(g_ammoHudAbs, &g_ammoHudOffX, &g_ammoHudOffY, 0, 7680);
	if (g_ammoHudFont < kElimFontMin) g_ammoHudFont = kElimFontMin;
	if (g_ammoHudFont > kElimFontMax) g_ammoHudFont = kElimFontMax;
}

void ClampUpgradeAmmoHud() {
	if (g_upgradeAmmoHudAlign < 0) g_upgradeAmmoHudAlign = 0;
	if (g_upgradeAmmoHudAlign > 5) g_upgradeAmmoHudAlign = 5;
	ClampHudAbsCoord(g_upgradeAmmoHudAbs, &g_upgradeAmmoHudOffX, &g_upgradeAmmoHudOffY, -400, 600);
	g_upgradeAmmoHudScale = HudClampScale(g_upgradeAmmoHudScale);
}
// Position / font helpers (hud.cpp split).
void AmmoHudResetPos() {
	g_ammoHudAbs = false;
	g_ammoHudOffX = 0;
	g_ammoHudOffY = 0;
}

void UpgradeAmmoHudResetPos() {
	g_upgradeAmmoHudAbs = false;
	g_upgradeAmmoHudAlign = 4;
	g_upgradeAmmoHudOffX = 0;
	g_upgradeAmmoHudOffY = 0;
}
void AmmoHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_ammoHudAbs, &g_ammoHudOffX, &g_ammoHudOffY, 0, dx, dy);
}

void UpgradeAmmoHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_upgradeAmmoHudAbs, &g_upgradeAmmoHudOffX, &g_upgradeAmmoHudOffY,
		g_upgradeAmmoHudAlign, dx, dy);
}

void ClampAmmoSegHud() {
	ClampHudAbsCoord(g_ammoSegAbs, &g_ammoSegOffX, &g_ammoSegOffY, 0, 7680);
}

void ClampAmmoGfxHud() {
	if (g_ammoGfxStyle < 0 || g_ammoGfxStyle > 3 || g_ammoGfxStyle == 2) g_ammoGfxStyle = 0;
	if (g_ammoGfxPos < 0) g_ammoGfxPos = 0;
	if (g_ammoGfxPos > 3) g_ammoGfxPos = 3;
	if (g_ammoGfxScale < 50) g_ammoGfxScale = 50;
	if (g_ammoGfxScale > 200) g_ammoGfxScale = 200;
	ClampAmmoSegHud();
}

void AmmoHudPaintHud() {
	const bool preview = HudMenuPage(21);
	if (!preview && IdleSwapHudQuietActive()) return;
	const bool wantPri = g_optAmmoHud || preview || (HudLayoutSubPage() && g_optAmmoHud);
	// Secondary magazine can show alone — not tied to primary ammo HUD.
	if (!wantPri && !g_optAmmoHudSecClip && !(HudLayoutSubPage() && g_optAmmoHudSecClip)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	ClampAmmoHud();
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_ammoHudScale;
	// Same base as the adjustable font: layout_font used to freeze panel size while
	// draw ignored scale, so 整体% and Shift 字号 could leave text tiny or stuck.
	g_ammoHudLayoutFont = g_ammoHudFont;
	const int mainPx = HudScalePx(g_ammoHudFont, sc);
	const int smPx = HudScalePx(HudSmLayoutBase(g_ammoHudFont), sc);
	static SurfOwnedHudFont ammoMainFont;
	static SurfOwnedHudFont ammoSmallFont;
	constexpr int fontFlags = kFontFlagAntiAlias | kFontFlagDropShadow;
	const unsigned long mainFont = SurfAcquireOwnedHudFont(ammoMainFont, mainPx, 800, fontFlags);
	if (!mainFont) return;
	const unsigned long smFont = SurfAcquireOwnedHudFont(ammoSmallFont, smPx, 650, fontFlags);
	const int mainFontTall = ammoMainFont.px;
	const int smFontTall = smFont ? ammoSmallFont.px : 0;

	int clip = -1, ammo = -1, secClip = -1;
	int priWepIdx = 0, secWepIdx = 0;
	const int local = EngLocal();
	if (local > 0) {
		void* me = EntGet(local);
		if (EntReadable(me)) {
			// Inventory topology is comparatively slow-changing. Reuse the bounded
			// Team HUD gear cache instead of resolving all 16 weapon handles and
			// network class names every Paint. Active-weapon changes invalidate the
			// local slot immediately; clip/reserve values remain freshly sampled below.
			static int s_ownerEnt = 0;
			static int s_activeHandle = 0;
			int activeHandle = 0;
			if (g_offActiveWeapon >= 0 && g_offActiveWeapon <= 0x4000) {
				int* ph = (int*)((uint8_t*)me + g_offActiveWeapon);
				if (PtrCommitted(ph)) activeHandle = *ph;
			}
			if (s_ownerEnt != local || s_activeHandle != activeHandle) {
				if (local <= 32)
					g_teamHudGearCache[local].nextReadAt = 0;
				s_ownerEnt = local;
				s_activeHandle = activeHandle;
			}
			TeamHudSlot tmp{};
			if (local <= 32)
				TeamHudReadWepsCached(me, local, &tmp, 100u);
			else
				TeamHudReadWeps(me, &tmp);
			const int activeIdx = activeHandle ? EntIndexFromHandle(activeHandle) : 0;
			// Identity stays cached; refresh only the held gun's numbers each Paint.
			if (wantPri && activeIdx > 0 && activeIdx == tmp.priWepIdx
				&& WeaponIsPrimary(tmp.wep) && WeaponUsesPrimaryOrSideSlot(tmp.wep)) {
				ReadWeaponAmmo(me, tmp.priWepIdx, tmp.wep, &tmp.clip, &tmp.ammo);
				priWepIdx = tmp.priWepIdx;
				clip = tmp.clip;
				ammo = tmp.ammo;
			} else if (g_optAmmoHudSecClip && activeIdx > 0 && activeIdx == tmp.sideWepIdx
				&& WeaponUsesPrimaryOrSideSlot(tmp.side)) {
				ReadWeaponAmmo(me, tmp.sideWepIdx, tmp.side, &tmp.sideClip, nullptr);
				secClip = tmp.sideClip;
				secWepIdx = tmp.sideWepIdx;
			}
		}
	}
	if (preview || HudLayoutPeer(g_optAmmoHud, 21) || (HudLayoutSubPage() && g_optAmmoHudSecClip)) {
		if (wantPri && clip < 0) { clip = 32; ammo = 180; priWepIdx = 1; }
		if (g_optAmmoHudSecClip && secClip < 0) secClip = 15;
	}
	const bool drawPri = wantPri && clip >= 0;
	const bool drawSec = g_optAmmoHudSecClip && secClip >= 0;
	if (!drawPri && !drawSec) return;

	wchar_t clipBuf[8]{};
	wchar_t ammoBuf[12]{};
	wchar_t secBuf[16]{};
	if (drawPri) {
		swprintf_s(clipBuf, 8, L"%d", clip);
		if (ammo >= 0 && !g_optAmmoHudClipOnly)
			swprintf_s(ammoBuf, 12, L"/ %d", ammo);
	}
	if (drawSec)
		swprintf_s(secBuf, 16, L"%d", secClip);

	const int maxClip = drawPri ? WepClipCapResolve(priWepIdx) : 0;
	COLORREF clipCol = AmmoHudClipColor(drawPri ? clip : -1, maxClip);
	COLORREF ammoCol = (ammo == 0) ? RGB(255, 150, 96) : RGB(208, 221, 235);
	const int secMaxClip = drawSec ? (secWepIdx > 0 ? WepClipCapResolve(secWepIdx) : 15) : 0;
	const COLORREF secCol = AmmoHudClipColor(secClip, secMaxClip, RGB(157, 206, 234));

	// Reserve magazine columns by capacity. Going from 10 to 9 rounds must
	// not move the slash, the secondary magazine or the end of either rail.
	auto poolWidth = [](int h, const wchar_t* text, int capacity) {
		const int places = capacity >= 100 ? 3 : capacity >= 10 ? 2 : 1;
		return std::max(skfinish::DigitsWidth(h, text), places * skfinish::DigitsWidth(h, L"0"));
	};
	const int clipW = drawPri ? poolWidth(mainFontTall, clipBuf, maxClip) : 0;
	const int smallH = smFont ? smFontTall : mainFontTall;
	const unsigned long reserveFont = smFont ? smFont : mainFont;
	const int ammoW = ammoBuf[0] ? std::max(skfinish::DigitsWidth(smallH, ammoBuf),
		skfinish::DigitsWidth(smallH, L"/ 000")) : 0;
	const int secH = drawPri ? smallH : mainFontTall;
	const int secW = drawSec ? poolWidth(secH, secBuf, secMaxClip) : 0;
	const int gap = HudScalePx(6, sc);
	const int primaryW = clipW + (ammoW ? gap + ammoW : 0);
	const int panelW = primaryW + (drawPri && drawSec ? 2 * gap : 0) + secW;
	const int panelH = mainFontTall + HudScalePx(8, sc);

	if (!g_ammoHudAbs) {
		g_ammoHudOffX = sw / 2 + 48;
		g_ammoHudOffY = sh / 2 + 36;
		g_ammoHudAbs = true;
	}
	int x = 0, y = 0;
	HudPlaceAbs(sw, sh, panelW > 0 ? panelW : 40, panelH, g_ammoHudOffX, g_ammoHudOffY, &x, &y);

	// Separate ammunition pools have separate rails. Align both small
	// readouts to the magazine baseline without a panel over the target.
	auto number = [&](int left, int h, unsigned long font, const wchar_t* text, COLORREF ink, int width = 0) {
		const int top = y + mainFontTall - h;
		const int offset = width ? width - skfinish::DigitsWidth(h, text) : 0;
		if (!skfinish::Digits(left + offset, top, h, ink, text))
			SurfTextAt(font, left + (width ? width - SurfTextWFont(font, text) : 0), top, ink, text);
	};
	const int railY = y + mainFontTall + HudScalePx(2, sc);
	const int railH = HudScalePx(3, sc);
	if (drawPri) {
		number(x, mainFontTall, mainFont, clipBuf, clipCol, clipW);
		if (ammoW) number(x + clipW + gap, smallH, reserveFont, ammoBuf, ammoCol);
		if (maxClip > 0)
			skfinish::Meter(x, railY, primaryW, railH, float(clip) / maxClip, clipCol);
	}
	if (drawSec) {
		const int left = x + (drawPri ? primaryW + gap * 2 : 0);
		number(left, secH, drawPri ? reserveFont : mainFont, secBuf, secCol, secW);
		if (secMaxClip > 0)
			skfinish::Meter(left, railY, secW, railH, float(secClip) / secMaxClip, secCol);
	}
	if (preview) {
		SurfColor(80, 230, 255, 180);
		SurfOutline(x - HudScalePx(6, sc), y - HudScalePx(4, sc), x + panelW + HudScalePx(6, sc), y + panelH + HudScalePx(4, sc));
	}
}

// Independent ammo graphic HUDs (style: off/seg/arc/bar). Not tied to AmmoHud number panel.
static void AmmoGfxHealthRgb(float frac, int* rr, int* gg, int* bb) {
	if (frac < 0.f) frac = 0.f;
	if (frac > 1.f) frac = 1.f;
	if (frac >= 0.55f) {
		const float t = (1.f - frac) / 0.45f;
		*rr = 255; *gg = 255; *bb = (int)(255.f * (1.f - t) + 0.5f);
	} else {
		const float t = frac / 0.55f;
		*rr = 255; *gg = (int)(255.f * t + 0.5f); *bb = 0;
	}
}

// Segment cells: stepped thresholds (same yellowTh/redTh as AmmoHudClipColor), healthy = white.
static void AmmoGfxSegRgb(int clip, int maxClip, int* rr, int* gg, int* bb) {
	if (maxClip <= 0) maxClip = clip > 0 ? clip : 1;
	int yellowTh = (maxClip * 20 + 99) / 100;
	int redTh = (maxClip * 10 + 99) / 100;
	if (yellowTh < 1) yellowTh = 1;
	if (redTh < 1) redTh = 1;
	if (clip <= redTh) { *rr = 255; *gg = 72; *bb = 72; }
	else if (clip <= yellowTh) { *rr = 255; *gg = 196; *bb = 72; }
	else { *rr = 255; *gg = 255; *bb = 255; }
}

static bool AmmoGfxSampleClip(int* outClip, int* outMax) {
	*outClip = -1; *outMax = 0;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me)) return false;
	// Same active-weapon invalidation as AmmoHudPaintHud: gear cache is 100ms,
	// but graphic ammo must follow primary↔side swaps immediately.
	static int s_ownerEnt = 0;
	static int s_activeHandle = 0;
	int activeHandle = 0;
	if (g_offActiveWeapon >= 0 && g_offActiveWeapon <= 0x4000) {
		int* ph = (int*)((uint8_t*)me + g_offActiveWeapon);
		if (PtrCommitted(ph)) activeHandle = *ph;
	}
	if (s_ownerEnt != local || s_activeHandle != activeHandle) {
		if (local <= 32)
			g_teamHudGearCache[local].nextReadAt = 0;
		s_ownerEnt = local;
		s_activeHandle = activeHandle;
	}
	TeamHudSlot tmp{};
	if (local <= 32)
		TeamHudReadWepsCached(me, local, &tmp, 100u);
	else
		TeamHudReadWeps(me, &tmp);

	int activeIdx = 0;
	if (activeHandle)
		activeIdx = EntIndexFromHandle(activeHandle);

	int wepIdx = 0;
	int kind = TW_None;
	// Follow active weapon: primary gun vs pistol/magnum. Melee / throwable → no bar.
	if (activeIdx > 0 && activeIdx == tmp.sideWepIdx && WeaponUsesPrimaryOrSideSlot(tmp.side)) {
		wepIdx = tmp.sideWepIdx;
		kind = tmp.side;
	} else if (activeIdx > 0 && activeIdx == tmp.priWepIdx && WeaponUsesPrimaryOrSideSlot(tmp.wep)) {
		wepIdx = tmp.priWepIdx;
		kind = tmp.wep;
	} else if (activeIdx <= 0 && WeaponUsesPrimaryOrSideSlot(tmp.wep) && tmp.priWepIdx > 0) {
		wepIdx = tmp.priWepIdx;
		kind = tmp.wep;
	} else {
		return false;
	}

	int clip = -1;
	ReadWeaponAmmo(me, wepIdx, kind, &clip, nullptr);
	*outClip = clip;
	*outMax = WepClipCapResolve(wepIdx, kind);
	if (*outMax < 1) *outMax = 1;
	return clip >= 0;
}

void AmmoSegHudResetPos() {
	g_ammoSegAbs = false;
	g_ammoSegOffX = 0;
	g_ammoSegOffY = 0;
}

void AmmoSegHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_ammoSegAbs, &g_ammoSegOffX, &g_ammoSegOffY, 0, dx, dy);
}

static bool AmmoGfxPaintGate(bool preview) {
	if (!preview && IdleSwapHudQuietActive()) return false;
	if (!g_run.load(std::memory_order_relaxed)) return false;
	if (!SkeetoFeaturesOn()) return false;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return false;
	if (!MenuEnsureSurf()) return false;
	return true;
}

void AmmoBarHudPaint() {
	const bool preview = HudMenuPage(kMenuPageAmmoGfxHud);
	if (!preview && g_ammoGfxStyle != 3) return;
	if (preview && g_ammoGfxStyle != 3) return;
	if (!AmmoGfxPaintGate(preview)) return;
	ClampAmmoGfxHud();

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = g_ammoGfxScale;

	int clip = -1, maxClip = 0;
	if (!AmmoGfxSampleClip(&clip, &maxClip)) {
		if (preview) { clip = 18; maxClip = 30; }
		else return;
	}
	float frac = maxClip > 0 ? (float)clip / (float)maxClip : 0.f;
	if (frac < 0.f) frac = 0.f;
	if (frac > 1.f) frac = 1.f;
	int fr = 255, fg = 255, fb = 255;
	AmmoGfxHealthRgb(frac, &fr, &fg, &fb);

	const int cx0 = sw / 2, cy0 = sh / 2;
	const int gap = HudScalePx(34, sc);
	const int thick = HudScalePx(7, sc);
	const int barLen = HudScalePx(52, sc);
	const int pos = g_ammoGfxPos;
	const bool vert = (pos == 2 || pos == 3); // left/right = vertical bar

	int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	if (pos == 3) { // right: vertical, deplete top->bottom (fill at bottom)
		x0 = cx0 + gap; y0 = cy0 - barLen / 2;
		x1 = x0 + thick; y1 = y0 + barLen;
	} else if (pos == 2) { // left
		x1 = cx0 - gap; y0 = cy0 - barLen / 2;
		x0 = x1 - thick; y1 = y0 + barLen;
	} else if (pos == 0) { // up: horizontal, deplete left->right (fill at right)
		y1 = cy0 - gap; x0 = cx0 - barLen / 2;
		y0 = y1 - thick; x1 = x0 + barLen;
	} else { // down
		y0 = cy0 + gap; x0 = cx0 - barLen / 2;
		y1 = y0 + thick; x1 = x0 + barLen;
	}

	// Keep the depleted end open, with fine quarter markings and a bright
	// moving cap. Zero ammo stays at the same end as the last round.
	const int fill = int(frac * barLen + .5f);
	const int edge = (vert ? y1 : x1) - fill;
	const int pad = HudScalePx(2, sc);
	SurfColor(7, 14, 24, 192);
	SurfFill(x0-1, y0-1, x1+1, y1+1);
	if (fill) {
		SurfColor(fr, fg, fb, 214);
		SurfFill(vert ? x0 : edge, vert ? edge : y0, x1, y1);
		SurfColor(255, 255, 255, 114);
		if (vert) SurfFill(x0, edge, x0+1, y1);
		else SurfFill(edge, y0, x1, y0+1);
	}
	SurfColor(8, 19, 26, 166);
	for (int i = 1; i < 4; ++i) {
		const int tick = (vert ? y0 : x0) + i * barLen / 4;
		if (vert) SurfFill(x0, tick, x1, tick+1);
		else SurfFill(tick, y0, tick+1, y1);
	}
	SurfColor(fr, fill ? fg : 78, fill ? fb : 61, 255);
	if (vert) SurfFill(x0-pad, edge-1, x1+pad, edge+1);
	else SurfFill(edge-1, y0-pad, edge+1, y1+pad);

	if (preview) {
		SurfColor(80, 230, 255, 160);
		SurfOutline(cx0 - HudScalePx(70, sc), cy0 - HudScalePx(70, sc),
			cx0 + HudScalePx(70, sc), cy0 + HudScalePx(70, sc));
	}
}

void AmmoSegHudPaint() {
	const bool preview = HudMenuPage(kMenuPageAmmoGfxHud);
	if (!preview && g_ammoGfxStyle != 1) return;
	if (preview && g_ammoGfxStyle != 1) return;
	if (!AmmoGfxPaintGate(preview)) return;
	ClampAmmoGfxHud();

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int sc = g_ammoGfxScale;

	int clip = -1, maxClip = 0;
	if (!AmmoGfxSampleClip(&clip, &maxClip)) {
		if (preview) { clip = 18; maxClip = 30; }
		else return;
	}
	int fr = 255, fg = 255, fb = 255;
	AmmoGfxSegRgb(clip, maxClip, &fr, &fg, &fb);

	float frac = maxClip > 0 ? (float)clip / (float)maxClip : 0.f;
	if (frac < 0.f) frac = 0.f;
	if (frac > 1.f) frac = 1.f;

	int cells = maxClip;
	if (cells > 50) cells = 50;
	if (cells < 1) cells = 1;
	int lit;
	if (maxClip > 50)
		lit = (int)(frac * 50.f + 0.5f);
	else
		lit = clip;
	if (lit < 0) lit = 0;
	if (lit > cells) lit = cells;
	const int cols = (cells + 9) / 10;
	const int cell = HudScalePx(7, sc);
	const int gapC = HudScalePx(2, sc);
	const int colGap = HudScalePx(3, sc);
	const int gridW = cols * cell + (cols - 1) * colGap;
	const int rowsFull = 10;
	const int gridH = rowsFull * cell + (rowsFull - 1) * gapC;

	if (!g_ammoSegAbs) {
		// Default: right of crosshair (same visual as former pos==3).
		g_ammoSegOffX = sw / 2 + HudScalePx(34, sc);
		g_ammoSegOffY = sh / 2 - gridH / 2;
		if (g_ammoSegOffX < 0) g_ammoSegOffX = 0;
		if (g_ammoSegOffY < 0) g_ammoSegOffY = 0;
		g_ammoSegAbs = true;
	}
	int ox = 0, oy = 0;
	HudPlaceAbs(sw, sh, gridW, gridH, g_ammoSegOffX, g_ammoSegOffY, &ox, &oy);

	skfinish::Magazine(ox, oy, cell, cell + gapC, colGap, cells, lit, RGB(fr, fg, fb));

	if (preview) {
		SurfColor(80, 230, 255, 160);
		SurfOutline(ox - 4, oy - 4, ox + gridW + 4, oy + gridH + 4);
	}
}

void AmmoGfxHudPaint() {
	AmmoBarHudPaint();
	AmmoSegHudPaint();
}

void HudOverlayAmmoArcPaint() {
	int offX = 0, offY = 0, scale = 100, side = 3;
	bool preview = false;
	if (!HudOverlayGetAmmoArcConfig(&offX, &offY, &scale, &side, &preview)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	int clip = -1, maxClip = 0;
	if (!AmmoGfxSampleClip(&clip, &maxClip)) {
		if (!preview) return;
		clip = 18;
		maxClip = 30;
	}
	float frac = maxClip > 0 ? (float)clip / (float)maxClip : 0.f;
	if (frac < 0.f) frac = 0.f;
	if (frac > 1.f) frac = 1.f;
	int red = 255, green = 255, blue = 255;
	AmmoGfxHealthRgb(frac, &red, &green, &blue);

	const int radius = HudScalePx(46, scale);
	const int thick = HudScalePx(8, scale);
	const float pi = 3.14159265f;
	// Rotate the whole original right-side layout, including its 76px circle-center
	// offset. Menu offsets are additional translation, not the circle's base anchor.
	const int centerGap = 76;
	offX += side == 2 ? -centerGap : side == 3 ? centerGap : 0;
	offY += side == 1 ? -centerGap : side == 0 ? centerGap : 0;
	const float center = side == 1 ? -pi * 0.5f : side == 2 ? pi : side == 3 ? 0.f : pi * 0.5f;
	const float a0 = center - pi * 0.28f;
	const float a1 = center + pi * 0.28f;
	HudOverlaySetAmmoArc(sw, sh, offX, offY, radius, thick, a0, a1, frac,
		clip, maxClip, red, green, blue, preview);
}

// =============================================================================
// Graphic reload progress HUD — full ring + center rifle bullet (independent of FireGate).
// =============================================================================
void HudOverlayReloadRingPaint() {
	int offX = 0, offY = 0, radius = 44;
	bool preview = false;
	if (!HudOverlayGetReloadRingConfig(&offX, &offY, &radius, &preview)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	static bool s_wasReloading = false;
	static DWORD s_holdUntil = 0;
	bool reloading = false;
	float frac = 0.f;
	const bool sampled = ReloadProgressSample(&reloading, &frac, nullptr);
	const DWORD now = GetTickCount();
	if (sampled && reloading) {
		s_wasReloading = true;
		s_holdUntil = 0;
	} else if (s_wasReloading) {
		s_wasReloading = false;
		s_holdUntil = now + 120;
		frac = 1.f;
	}
	const bool hold = s_holdUntil != 0 && (LONG)(s_holdUntil - now) > 0;
	if (hold) frac = 1.f;
	else if (!reloading) s_holdUntil = 0;
	bool show = (sampled && reloading) || hold;
	if (preview && !show) {
		show = true;
		frac = 0.58f;
	}
	if (!show) return;
	if (frac < 0.f) frac = 0.f;
	if (frac > 1.f) frac = 1.f;
	const int thick = (radius <= 36) ? 3 : (radius <= 48) ? 4 : (radius <= 64) ? 5 : (radius <= 96) ? 6 : 7;
	HudOverlaySetReloadRing(sw, sh, offX, offY, radius, thick, frac, preview);
}


void UpgradeAmmoHudPaint() {
	const bool preview = HudMenuPage(kMenuPageUpgradeAmmoHud);
	const auto& parts = g_upgradeAmmoHud;
	if (!parts.Any() || (!preview && !parts.enabled)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	if (!preview && IdleSwapHudQuietActive()) return;

	bool inc = false;
	bool exp = false;
	bool laser = false;
	int upgraded = -1;
	const int local = preview ? 0 : EngLocal();
	if (local > 0 && g_offUpgradeBitVec >= 0 && g_offUpgradeBitVec <= 0x4000) {
		void* me = EntGet(local);
		if (EntReadable(me)) {
			TeamHudSlot tmp{};
			if (local <= 32)
				TeamHudReadWepsCached(me, local, &tmp, 100u);
			else
				TeamHudReadWeps(me, &tmp);
			const int wepIdx = tmp.priWepIdx;
			if (wepIdx > 0 && wepIdx < 2048 && WeaponUsesPrimaryOrSideSlot(tmp.wep)) {
				void* wep = EntGet(wepIdx);
				if (EntReadable(wep) && EntNetworkable(wepIdx)) {
					int* pb = (int*)((uint8_t*)wep + g_offUpgradeBitVec);
					if (PtrCommitted(pb)) {
						const int bits = *pb;
						inc = parts.incendiary && (bits & 1) != 0;
						exp = parts.explosive && (bits & 2) != 0;
						laser = parts.laser && (bits & 4) != 0;
					}
					// Client RecvPropInt writes this unsigned char field as one byte.
					if ((inc || exp) && g_offUpgradedAmmo >= 0 && g_offUpgradedAmmo <= 0x4000) {
						unsigned char* pc = (unsigned char*)wep + g_offUpgradedAmmo;
						if (PtrCommitted(pc)) upgraded = *pc;
					}
				}
			}
		}
	}
	if (preview || (!inc && !exp && !laser
		&& HudLayoutPeer(parts.enabled, kMenuPageUpgradeAmmoHud))) {
		inc = parts.incendiary;
		exp = parts.explosive;
		laser = parts.laser;
		if (inc || exp) upgraded = 15;
	}
	if (!inc && !exp && !laser) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 160 || sh < 120) return;
	const int sc = HudClampScale(g_upgradeAmmoHudScale);
	// Keep the laser anchored when a temporary ammo upgrade runs out.
	const int icon = (std::max)(16, HudScalePx(28, sc));
	const int module = (std::max)(20, icon);
	const int gap = HudScalePx(5, sc), countGap = HudScalePx(2, sc);
	static SurfOwnedHudFont upgradeCountFont;
	const int countPx = HudScalePx(19, sc);
	wchar_t countBuf[8]{};
	if (upgraded >= 0) swprintf_s(countBuf, L"%d", upgraded);
	const int countH = std::clamp(countPx, kSurfOwnedFontMinPx, kSurfOwnedFontMaxPx);
	const int countW = skfinish::DigitsWidth(countH, countBuf);
	// The count is one byte. Keep slots fixed through 100 -> 99 and 10 -> 9.
	const int numberBox = countW ? skfinish::DigitsWidth(countH, L"000") : 0;
	const int groupW = icon + (numberBox ? countGap + numberBox : 0);
	const int groups = inc + exp + laser;
	const int panelW = (laser ? module : 0) + (inc + exp) * groupW + (groups - 1) * gap;
	const int panelH = laser ? module : icon;
	if (!g_upgradeAmmoHudAbs) {
		g_upgradeAmmoHudOffX = sw / 2 - panelW - HudScalePx(56, sc);
		g_upgradeAmmoHudOffY = sh / 2 + HudScalePx(36, sc);
		if (g_upgradeAmmoHudOffX < 0) g_upgradeAmmoHudOffX = 0;
		if (g_upgradeAmmoHudOffY < 0) g_upgradeAmmoHudOffY = 0;
		g_upgradeAmmoHudAbs = true;
	}
	int x = 0, y = 0;
	HudPlaceAbs(sw, sh, panelW, panelH, g_upgradeAmmoHudOffX, g_upgradeAmmoHudOffY, &x, &y);
	int left = x;
	auto fallback = [&](int tx, int w, COLORREF ink, const wchar_t* label) {
		const auto font = SurfAcquireOwnedHudFont(upgradeCountFont, countPx, 700, kFontFlagAntiAlias | kFontFlagOutline);
		if (font) SurfTextAt(font, tx + (w - SurfTextWFont(font, label)) / 2,
			y + (panelH - upgradeCountFont.linePx) / 2, ink, label);
	};
	if (laser) {
		if (!skfinish::LaserSight(left, y, module))
			fallback(left, module, RGB(255, 245, 230), L"LS");
		left += module + gap;
	}
	auto ammo = [&](skfinish::Round kind, COLORREF ink, const wchar_t* label) {
		if (!skfinish::AmmoRound(kind, left, y + (panelH - icon) / 2, icon))
			fallback(left, icon, ink, label);
		if (countW) {
			const int tx = left + icon + countGap;
			if (!skfinish::Digits(tx, y + (panelH - countH) / 2, countH, ink, countBuf))
				fallback(tx, countW, ink, countBuf);
		}
		left += groupW + gap;
	};
	if (inc) ammo(skfinish::Round::Incendiary, RGB(255, 217, 181), L"F");
	if (exp) ammo(skfinish::Round::Explosive, RGB(255, 239, 165), L"HE");
}
