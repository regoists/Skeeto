// Screen interaction-progress HUD: owns its settings state, font, position helpers and Paint.
// INI keys stay in settings/skeeto_satellite_hud_settings.cpp.
#include "hud/shared/skeeto_hud_finish.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/shared/skeeto_interaction_skin.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>

bool g_optInteractHud = false;   // screen HUD: local player's own interaction progress
bool g_optInteractHudAbs = false;
int g_optInteractHudAlign = 4;
int g_interactHudOffX = 0;
int g_interactHudOffY = 168;
int g_interactHudFont = 14;
int g_interactHudScale = 100;

void ClampInteractHud() {
	ClampHud6(&g_optInteractHudAlign, &g_interactHudOffX, &g_interactHudOffY, &g_interactHudFont,
		g_optInteractHudAbs);
	g_interactHudScale = HudClampScale(g_interactHudScale);
}

void InteractHudResetPos() {
	g_optInteractHudAlign = 4;
	g_interactHudOffX = 0;
	g_interactHudOffY = 168;
	g_optInteractHudAbs = false;
}

void InteractHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_optInteractHudAbs, &g_interactHudOffX, &g_interactHudOffY,
		g_optInteractHudAlign, dx, dy);
}

// Screen HUD: the local player's own interaction progress (revive, heal, refuel, hold-E interactions).
// Same visual language as the world notice bar, but laid out through the standard custom-HUD position,
// scale and font settings, so it can be moved and sized like every other screen HUD. Its own menu page
// draws a preview even without an interaction, which is what makes positioning possible.
int g_selfInteractionStyle = interaction_hud::kDefaultStyle;
static unsigned long g_interactHudFontId = 0;
static int g_interactHudFontPx = 0;

void InteractHudDropFont() {
	g_interactHudFontId = 0;
	g_interactHudFontPx = 0;
}

void InteractHudPaint() {
	const bool preview = HudMenuPage(66);   // its own settings page, kMenuPageInteractHud in proxy
	if (!HudWantsDraw(g_optInteractHud, 66)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw <= 0 || sh <= 0) return;

	float frac = -1.f, remain = -1.f;
	const int local = EngLocal();
	if (local >= 1) {
		void* e = EntGet(local);
		if (EntReadable(e)) frac = TeamHudReadProgressFrac(e, &remain);
	}
	if (frac < 0.f) {
		if (!preview) return;   // not interacting: nothing to draw
		frac = 0.62f;           // preview while its own page is open, so it can be positioned
		remain = 1.4f;
	}
	if (frac > 1.f) frac = 1.f;

	const int sc = g_interactHudScale;
	const int h = HudScalePx(9, sc);
	const int pad = HudScalePx(3, sc);
	const int fontPx = (std::max)(kSurfOwnedFontMinPx, HudScalePx(g_interactHudFont, sc));
	if (!g_interactHudFontId || g_interactHudFontPx != fontPx) {
		g_interactHudFontPx = fontPx;
		static SurfOwnedHudFont interactFont;
		g_interactHudFontId = SurfAcquireOwnedHudFont(interactFont, fontPx, 700,
			kFontFlagAntiAlias | kFontFlagDropShadow);
	}
	if (!g_interactHudFontId) return;

	wchar_t text[40]{};
	swprintf_s(text, 40, UiText(UiId::TextInteractHudLabel, L"互动进度  %.1fs"),
		remain > 0.f ? remain : 0.f);
	const int tw = SurfTextWFont(g_interactHudFontId, text);
	if (g_selfInteractionStyle == interaction_hud::kPrintStyle) {
		const int width = (std::max)(tw+pad*2,HudScalePx(210,sc));
		int x=0, y=0;
		HudFinalizePos(&g_optInteractHudAbs,&g_interactHudOffX,&g_interactHudOffY,
			g_optInteractHudAlign,sw,sh,width,fontPx+h+pad*3,&x,&y);
		SurfTextAt(g_interactHudFontId,x+(width-tw)/2,y,RGB(255,239,208),text);
		interaction_hud::DrawPrint(x+pad,y+fontPx+2*pad,width-pad*2,h,frac);
		return;
	}
	if (const auto skin = interaction_hud::Resolve(g_selfInteractionStyle)) {
		const int minimumW = HudScalePx(180, sc);
		const int textW = tw + tw / 4 + HudScalePx(16, sc);
		const int plateW = minimumW > textW ? minimumW : textW;
		const int plateH = interaction_hud::Height(skin, plateW);
		const bool labelInside = g_selfInteractionStyle == 2;
		const int labelAbove = labelInside ? 0 : fontPx + HudScalePx(3, sc);
		if (plateW <= sw && plateH + labelAbove <= sh) {
			int px = 0, py = 0;
			HudFinalizePos(&g_optInteractHudAbs, &g_interactHudOffX, &g_interactHudOffY,
				g_optInteractHudAlign, sw, sh, plateW, plateH + labelAbove, &px, &py);
			if (interaction_hud::Draw(skin, px, py + labelAbove, plateW, plateH, frac)) {
				const int labelY = labelInside ? py + (plateH * 61 / 100 - fontPx) / 2 : py;
				SurfTextAt(g_interactHudFontId, px + (plateW - tw) / 2, labelY,
					RGB(249, 245, 255), text);
				return;
			}
		}
	}
	const int inset = HudScalePx(11, sc);
	const int icon = HudScalePx(15, sc);
	const int labelH = (std::max)(fontPx, icon);
	const int group = icon + 2 * pad + tw;
	const int w = (std::max)(group, HudScalePx(142, sc));
	const int panelW = w + 2 * inset;
	const int panelH = labelH + h + pad * 6;
	int x = 0, y = 0;
	HudFinalizePos(&g_optInteractHudAbs, &g_interactHudOffX, &g_interactHudOffY,
		g_optInteractHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF ink = RGB(106, 230, 244);
	skfinish::Plate(x, y, panelW, panelH, ink, 104);
	const int ix = x + (panelW - group) / 2;
	const int iy = y + 2 * pad + (labelH - icon) / 2;
	const bool mark = skfinish::Icon(skfinish::Mark::Hourglass, ix, iy, icon, ink);
	const int tx = mark ? ix + icon + 2 * pad : x + (panelW - tw) / 2;
	SurfTextAt(g_interactHudFontId, tx, y + 2 * pad + (labelH - fontPx) / 2, RGB(243, 250, 246), text);
	skfinish::Meter(x + inset, y + labelH + pad * 4, w, h, frac, ink);
}
