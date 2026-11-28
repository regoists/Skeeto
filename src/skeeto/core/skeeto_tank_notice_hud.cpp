#include "skeeto_tank_notice_hud.h"
#include "skeeto_tank_notice_hud_externs.h"
#include "skeeto_settings_registry.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"
#include "skeeto_ui_text.h"
#include "skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>

void ClampTankNoticeHud() {
	ClampHud6(&g_tankNoticeHudAlign, &g_tankNoticeHudOffX, &g_tankNoticeHudOffY, &g_tankNoticeHudFont, g_tankNoticeHudAbs);
}

void TankNoticeHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_tankNoticeHudAbs, &g_tankNoticeHudOffX, &g_tankNoticeHudOffY, g_tankNoticeHudAlign, dx, dy);
}

void TankNoticeHudInvalidateFont() {
	g_tankNoticeFontId = 0;
	g_tankNoticeFontTall = 0;
}

void HordeNoticeTrigger() {
	const DWORD now = GetTickCount();
	g_hordeNoticeFlashT0 = now;
	g_hordeNoticeFlashUntil = now + 2200;
}

void TankNoticeHudEnsureFonts() {
	ClampTankNoticeHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_tankNoticeHudFont);
	if (!g_tankNoticeFontId || g_tankNoticeFontTall != want) {
		unsigned long f = SurfMakeYahei(want, 900, flags);
		if (f) { g_tankNoticeFontId = f; g_tankNoticeFontTall = want; }
	}
}

void TankSpawnNoticePaint() {
	const bool preview = HudMenuPage(kMenuPageTankSpawnNotice);
	if (!HudWantsDraw(g_optTankSpawnNotice || g_optHordeNotice, kMenuPageTankSpawnNotice)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	const DWORD now = GetTickCount();
	bool show = preview;
	DWORD t0 = now;
	DWORD dur = 2200;
	bool horde = preview && g_optHordeNotice && !g_optTankSpawnNotice;
	if (!preview && g_tankNoticeFlashUntil && now < g_tankNoticeFlashUntil) {
		show = true;
		t0 = g_tankNoticeFlashT0;
		dur = g_tankNoticeFlashUntil - t0;
		if (dur < 400) dur = 400;
	} else if (!preview && g_hordeNoticeFlashUntil && now < g_hordeNoticeFlashUntil) {
		show = true;
		horde = true;
		t0 = g_hordeNoticeFlashT0;
		dur = g_hordeNoticeFlashUntil - t0;
		if (dur < 400) dur = 400;
	}
	const bool peerSnap = !show && HudLayoutPeer(g_optTankSpawnNotice || g_optHordeNotice, kMenuPageTankSpawnNotice);
	if (peerSnap) {
		show = true;
		horde = g_optHordeNotice && !g_optTankSpawnNotice;
	}
	if (!show) return;
	// In flash mode the option stays enabled for the whole session, while the
	// notice is visible only briefly. Avoid Surface/font work on inactive Paints.
	if (!MenuEnsureSurf()) return;
	TankNoticeHudEnsureFonts();
	if (!g_tankNoticeFontId) return;

	int alpha = 255;
	if (!preview && !peerSnap) {
		const DWORD elapsed = now - t0;
		if (elapsed < 100)
			alpha = (int)(elapsed * 255 / 100);
		else if (dur > 450 && elapsed > dur - 450)
			alpha = (int)((dur - elapsed) * 255 / 450);
		if (alpha < 12) return;
		if (alpha > 255) alpha = 255;
	}

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_tankNoticeHudScale;

	const wchar_t* text = horde ? UiText(UiId::Text_1466adfe, L"尸潮来袭") : UiText(UiId::Text_467dd523, L"坦克出现");
	const int textW = SurfTextWFont(g_tankNoticeFontId, text);
	const int textH = g_tankNoticeFontTall > 0 ? g_tankNoticeFontTall + 2 : 20;
	const int stripe = HudScalePx(4, sc);
	const int padX = HudScalePx(14, sc);
	const int padY = HudScalePx(8, sc);
	const int inner = textW < HudScalePx(72, sc) ? HudScalePx(72, sc) : textW;
	const int panelW = stripe + padX * 2 + inner;
	const int panelH = padY * 2 + textH;

	int x = 0, y = 0;
	HudFinalizePos(&g_tankNoticeHudAbs, &g_tankNoticeHudOffX, &g_tankNoticeHudOffY,
		g_tankNoticeHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = horde ? RGB(68, 220, 118) : RGB(255, 92, 48);
	const int ar = GetRValue(accent), ag = GetGValue(accent), ab = GetBValue(accent);

	HudPanelShadow(x, y, panelW, panelH);
	SurfColor(8, 10, 16, alpha * 105 / 255);
	SurfFill(x, y, x + panelW, y + panelH);
	SurfColor(255, 255, 255, alpha * 14 / 255);
	SurfFill(x + stripe + 1, y + 1, x + panelW - 1, y + 2);
	SurfColor(ar, ag, ab, alpha * 235 / 255);
	SurfFill(x, y, x + stripe, y + panelH);
	HudCornerBrackets(x, y, panelW, panelH, 8, accent, preview ? alpha * 190 / 255 : alpha * 150 / 255);

	const int tx = x + stripe + padX + (inner - textW) / 2;
	const int ty = y + padY;
	SurfTextAt(g_tankNoticeFontId, tx, ty, horde ? RGB(218, 255, 228) : RGB(255, 236, 214), text);
	if (preview) {
		SurfColor(ar, ag, ab, alpha * 130 / 255);
		SurfOutline(x, y, x + panelW, y + panelH);
	}
}


static void TankNoticeSettingsSave(FILE* f) {
	if (!f) return;
	// Layout keys (tanknoticehud_*) stay in bus SaveSettings giant fprintf.
	fprintf(f,
		"tank_spawn_notice=%d\n"
		"horde_notice=%d\n",
		g_optTankSpawnNotice ? 1 : 0,
		g_optHordeNotice ? 1 : 0);
}
static void TankNoticeSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "tank_spawn_notice") && sscanf(value, "%d", &v) == 1)
		g_optTankSpawnNotice = v != 0;
	else if (!_stricmp(key, "horde_notice") && sscanf(value, "%d", &v) == 1)
		g_optHordeNotice = v != 0;
}
struct TankNoticeSettingsReg {
	TankNoticeSettingsReg() {
		SkeetoSettingsRegister({ "tank_notice_hud", &TankNoticeSettingsSave, &TankNoticeSettingsLoad });
	}
};
static TankNoticeSettingsReg g_tankNoticeSettingsReg;
