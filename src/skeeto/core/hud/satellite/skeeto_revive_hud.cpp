// Revive (rescue) progress HUD: owns its settings state, fonts, position helpers and Paint.
// INI keys stay in settings/skeeto_satellite_hud_settings.cpp.
#include "hud/team/skeeto_survivor_readout.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_feature_gate.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_satellite_hud_paint.h"
#include "hud/satellite/skeeto_revive_hud.h"
#include "hud/satellite/skeeto_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud_status.generated.h"
#include <Windows.h>
#include <algorithm>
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
static unsigned long g_revHudFontId = 0;
static int g_revHudFontTall = 0;
static unsigned long g_revHudFontSmId = 0;
static int g_revHudFontSmTall = 0;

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
	const int h1 = (std::max)(g_revHudFontTall, HudScalePx(g_revHudLayoutFont, sc)) + 2;
	const int h2 = (std::max)(g_revHudFontSmTall, HudScalePx(HudSmLayoutBase(g_revHudLayoutFont), sc)) + 2;
	const int barH = HudScalePx(7, sc);
	const int gap = HudScalePx(5, sc);
	const int rowH = h1 + gap * 2 + barH + h2;
	const int titleH = h2;
	const int innerW = (std::max)(HudScalePx(210, sc), g_revHudFontTall * 8);
	const int panelW = padX * 2 + innerW;
	const int panelH = padY * 2 + titleH + gap + shown * rowH + (shown - 1) * padY;

	int x = 0, y = 0;
	HudFinalizePos(&g_revHudAbs, &g_revHudOffX, &g_revHudOffY, g_revHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = RGB(255, 195, 90);
	skfinish::Plate(x, y, panelW, panelH, accent, preview ? 110 : 104);
	const int tx = x + padX;
	int ty = y + padY;
	const int cross = titleH * 2 / 3;
	survivor::Cross(tx, ty + (titleH - cross) / 2, cross, accent, 255);
	if (g_revHudFontSmId)
		SurfTextAt(g_revHudFontSmId, tx + cross + gap, ty, accent, UiText(UiId::Text_8048d5e0, L"倒地救援"));
	ty += titleH + gap;

	for (int r = 0; r < shown; ++r) {
		wchar_t who[40]{};
		wchar_t pct[16]{};
		wchar_t by[48]{};
		float frac = 0.62f;
		bool unknown = false;
		if (fake) {
			swprintf_s(who, 40, L"Ellis");
			wcsncpy(pct, L"62%", 15);
			pct[15] = 0;
			swprintf_s(by, 48, UiText(UiId::Text_96b37180, L"救援者  Nick"));
		} else {
			const TeamHudSlot& s = *rows[r].s;
			StatusHudNameId(who, 40, s.name, s.userid, false);
			frac = s.revive;
			unknown = frac > 1.f;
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
		const int digitsH = (std::max)(kSurfOwnedFontMinPx, g_revHudFontTall * 5 / 6);
		const int right = tx + innerW;
		const COLORREF progress = !unknown && frac >= 0.85f ? RGB(104, 244, 193) : accent;
		int pctX = right - skfinish::DigitsWidth(digitsH, pct);
		if (!skfinish::Digits(pctX, ty + (h1 - digitsH) / 2, digitsH, progress, pct)) {
			pctX = right - SurfTextWFont(g_revHudFontId, pct);
			SurfTextAt(g_revHudFontId, pctX, ty, progress, pct);
		}
		hud_text::FitText(who, pctX - tx - gap, [](const wchar_t* t) { return SurfTextWFont(g_revHudFontId, t); });
		SurfTextAt(g_revHudFontId, tx, ty + (h1 - g_revHudFontTall) / 2, RGB(255, 248, 236), who);
		ty += h1 + gap;
		skfinish::Meter(tx, ty, innerW, barH, frac, progress);
		ty += barH + gap;
		if (g_revHudFontSmId && by[0]) {
			hud_text::FitText(by, innerW, [](const wchar_t* t) { return SurfTextWFont(g_revHudFontSmId, t); });
			SurfTextAt(g_revHudFontSmId, tx, ty, RGB(198, 224, 234), by);
		}
		ty += h2 + padY;
	}
}
