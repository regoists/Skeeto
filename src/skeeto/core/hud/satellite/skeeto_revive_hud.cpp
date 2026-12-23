// Revive (rescue) progress HUD: owns its settings state, fonts, position helpers and Paint.
// INI keys stay in settings/skeeto_satellite_hud_settings.cpp.
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "hud/satellite/skeeto_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>

bool g_optReviveHud = false;
int g_revHudAlign = 4;
bool g_revHudAbs = false;
int g_revHudOffX = 0;
int g_revHudOffY = 168;
int g_revHudFont = 20;
int g_revHudScale = 100;
int g_revHudLayoutFont = 20;
unsigned long g_revHudFontId = 0;
int g_revHudFontTall = 0;
unsigned long g_revHudFontSmId = 0;
int g_revHudFontSmTall = 0;

void ClampReviveHud() { ClampHud6(&g_revHudAlign, &g_revHudOffX, &g_revHudOffY, &g_revHudFont, g_revHudAbs); }

void ReviveHudResetPos() {
	g_revHudAlign = 4;
	g_revHudOffX = 0;
	g_revHudOffY = 168;
	g_revHudAbs = false;
}

void ReviveHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_revHudAbs, &g_revHudOffX, &g_revHudOffY, g_revHudAlign, dx, dy);
}

void ReviveHudInvalidateFont() {
	g_revHudFontId = 0;
	g_revHudFontTall = 0;
	g_revHudFontSmId = 0;
	g_revHudFontSmTall = 0;
}

void ReviveHudEnsureFonts() {
	ClampReviveHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	int sm = g_revHudFont * 3 / 4;
	if (sm < 15) sm = 15;
	const int mainWant = HudFontPx(g_revHudFont), smWant = HudFontPx(sm);
	if (!g_revHudFontId || g_revHudFontTall != mainWant) {
		static SurfOwnedHudFont reviveFont;
		unsigned long f = SurfAcquireOwnedHudFont(reviveFont, mainWant, 800, flags);
		if (f) { g_revHudFontId = f; g_revHudFontTall = mainWant; }
	}
	if (!g_revHudFontSmId || g_revHudFontSmTall != smWant) {
		static SurfOwnedHudFont reviveSmallFont;
		unsigned long f = SurfAcquireOwnedHudFont(reviveSmallFont, smWant, 650, kFontFlagAntiAlias | kFontFlagDropShadow);
		if (f) { g_revHudFontSmId = f; g_revHudFontSmTall = smWant; }
	}
}

void ReviveHudPaint() {
	const bool preview = HudMenuPage(24);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optReviveHud, 24)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	ReviveHudEnsureFonts();
	if (!g_revHudFontId) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_revHudScale;

	struct Row { const TeamHudSlot* s; };
	Row rows[kTeamHudMax + 1]{};
	int n = 0;
	auto pushRev = [&](const TeamHudSlot& sl) {
		if (!sl.present || sl.dead || sl.revive < 0.f) return;
		if (n < kTeamHudMax + 1) rows[n++].s = &sl;
	};
	pushRev(g_teamHudLocal);
	for (int i = 0; i < kTeamHudMax; ++i)
		pushRev(g_teamHudSlots[i]);
	const bool fake = (preview || HudLayoutPeer(g_optReviveHud, 24)) && n == 0;
	const int shown = fake ? 1 : n;
	if (shown <= 0) return;

	const int padX = HudScalePx(12, sc);
	const int padY = HudScalePx(8, sc);
	const int h1 = HudScalePx(g_revHudLayoutFont, sc) + 2;
	const int h2 = HudScalePx(HudSmLayoutBase(g_revHudLayoutFont), sc) + 2;
	const int barH = HudScalePx(8, sc);
	const int rowH = h1 + HudScalePx(4, sc) + barH + HudScalePx(4, sc) + h2;
	const int titleH = h2;
	const int innerW = HudScalePx(200, sc);
	const int panelW = padX * 2 + innerW;
	const int panelH = padY * 2 + titleH + HudScalePx(6, sc) + shown * (rowH + HudScalePx(10, sc)) - HudScalePx(10, sc);

	int x = 0, y = 0;
	HudFinalizePos(&g_revHudAbs, &g_revHudOffX, &g_revHudOffY, g_revHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(255, 168, 72);
	HudPanelShadow(x, y, panelW, panelH);
	HudGlassBody(x, y, panelW, panelH);
	HudCornerBrackets(x, y, panelW, panelH, 10, accent, preview ? 200 : 120);

	const int tx = x + padX;
	int ty = y + padY;
	if (g_revHudFontSmId)
		SurfTextAt(g_revHudFontSmId, tx, ty, RGB(255, 224, 174), UiText(UiId::Text_8048d5e0, L"倒地救援"));
	ty += titleH + 6;

	for (int r = 0; r < shown; ++r) {
		wchar_t who[40]{};
		wchar_t pct[16]{};
		wchar_t by[48]{};
		float frac = 0.62f;
		if (fake) {
			swprintf_s(who, 40, L"Ellis");
			wcsncpy(pct, L"62%", 15);
			pct[15] = 0;
			swprintf_s(by, 48, UiText(UiId::Text_96b37180, L"救援者  Nick"));
		} else {
			const TeamHudSlot& s = *rows[r].s;
			StatusHudNameId(who, 40, s.name, s.userid, false);
			frac = s.revive;
			const bool unknown = frac > 1.f;
			if (unknown) {
				frac = (SkeetoAnimationMs() % 1100u) / 1100.f;
				wcsncpy(pct, L"--", 15);
				pct[15] = 0;
			} else {
				if (frac < 0.f) frac = 0.f;
				if (frac > 1.f) frac = 1.f;
				swprintf_s(pct, 16, L"%d%%", (int)(frac * 100.f + 0.5f));
			}
			if (s.reviveByName[0] || s.reviveByUserId > 0) {
				wchar_t bn[32]{};
				StatusHudNameId(bn, 32, s.reviveByName, s.reviveByUserId, false);
				swprintf_s(by, 48, UiText(UiId::Text_99afa0ec, L"救援者  %s"), bn);
			} else {
				wcsncpy(by, UiText(UiId::Text_fda6dd7a, L"正在救援"), 47);
			}
		}
		SurfTextAt(g_revHudFontId, tx, ty, RGB(255, 242, 220), who);
		const int pw = SurfTextWFont(g_revHudFontId, pct);
		const int pctX = x + panelW - padX - pw;
		SurfTextAt(g_revHudFontId, pctX, ty, RGB(255, 202, 112), pct);
		ty += h1 + 4;
		const int barW = innerW;
		int fw = (int)(barW * frac + 0.5f);
		if (fw < 0) fw = 0;
		if (fw > barW) fw = barW;
		SurfColor(255, 255, 255, 28);
		SurfFill(tx, ty, tx + barW, ty + barH);
		SurfColor(255, 168, 64, 220);
		if (fw > 0)
			SurfFill(tx, ty, tx + fw, ty + barH);
		if (fw > 0) {
			SurfColor(255, 244, 210, 50);
			SurfFill(tx, ty, tx + fw, ty + 1);
		}
		SurfColor(255, 214, 140, 80);
		SurfOutline(tx, ty, tx + barW, ty + barH);
		ty += barH + 4;
		if (g_revHudFontSmId && by[0])
			SurfTextAt(g_revHudFontSmId, tx, ty, RGB(210, 198, 180), by);
		ty += h2 + 10;
	}
}
