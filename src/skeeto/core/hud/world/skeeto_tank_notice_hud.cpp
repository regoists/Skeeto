#include "hud/world/skeeto_tank_notice_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>

static bool g_optTankSpawnNotice = false;    // tank_spawn flash (any map)
static bool g_optHordeNotice = false;        // create_panic_event flash; no polling
static DWORD g_tankNoticeFlashUntil = 0;
static DWORD g_tankNoticeFlashT0 = 0;
static DWORD g_hordeNoticeFlashUntil = 0;
static DWORD g_hordeNoticeFlashT0 = 0;
static int g_tankNoticeHudAlign = 4;
static bool g_tankNoticeHudAbs = false;
static int g_tankNoticeHudOffX = 0;
static int g_tankNoticeHudOffY = 72;
static int g_tankNoticeHudFont = 22;
static int g_tankNoticeHudScale = 100;
static int g_tankNoticeHudLayoutFont = 22;
static bool g_tankNoticeHadLayoutFont = false;
static unsigned long g_tankNoticeFontId = 0;
static int g_tankNoticeFontTall = 0;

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

void TankSpawnNoticeTrigger() {
	const DWORD now = SkeetoAnimationMs();
	g_tankNoticeFlashT0 = now;
	g_tankNoticeFlashUntil = now + 2200;
}

void HordeNoticeTrigger() {
	const DWORD now = SkeetoAnimationMs();
	g_hordeNoticeFlashT0 = now;
	g_hordeNoticeFlashUntil = now + 2200;
}

static void TankNoticeHudEnsureFonts() {
	ClampTankNoticeHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int want = HudFontPx(g_tankNoticeHudFont);
	if (!g_tankNoticeFontId || g_tankNoticeFontTall != want) {
		static SurfOwnedHudFont noticeFont;
		unsigned long f = SurfAcquireOwnedHudFont(noticeFont, want, 900, flags);
		if (f) { g_tankNoticeFontId = f; g_tankNoticeFontTall = want; }
	}
}

void TankSpawnNoticePaint() {
	const bool preview = HudMenuPage(kMenuPageTankSpawnNotice);
	if (!HudWantsDraw(g_optTankSpawnNotice || g_optHordeNotice, kMenuPageTankSpawnNotice)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	const DWORD now = SkeetoAnimationMs();
	bool show = preview;
	DWORD t0 = 0;
	constexpr DWORD dur = 2200;
	bool horde = preview && g_optHordeNotice && !g_optTankSpawnNotice;
	if (!preview && g_tankNoticeFlashUntil && now < g_tankNoticeFlashUntil) {
		show = true;
		t0 = g_tankNoticeFlashT0;
	} else if (!preview && g_hordeNoticeFlashUntil && now < g_hordeNoticeFlashUntil) {
		show = true;
		horde = true;
		t0 = g_hordeNoticeFlashT0;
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
		alpha = SkeetoNoticeAlpha(now - t0, dur);
		if (alpha < 12) return;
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

void TankNoticeHudResetPos() {
	g_tankNoticeHudAlign = 4;
	g_tankNoticeHudOffX = 0;
	g_tankNoticeHudOffY = 72;
	g_tankNoticeHudAbs = false;
}

bool TankNoticeTankEnabled() { return g_optTankSpawnNotice; }
bool TankNoticeHordeEnabled() { return g_optHordeNotice; }

bool TankNoticeFlashActive(DWORD now) {
	return (g_optTankSpawnNotice && g_tankNoticeFlashUntil && now < g_tankNoticeFlashUntil)
		|| (g_optHordeNotice && g_hordeNoticeFlashUntil && now < g_hordeNoticeFlashUntil);
}

void TankNoticeResetFlashes() {
	g_tankNoticeFlashUntil = g_tankNoticeFlashT0 = 0;
	g_hordeNoticeFlashUntil = g_hordeNoticeFlashT0 = 0;
}

void TankNoticeToggleTank() {
	g_optTankSpawnNotice = !g_optTankSpawnNotice;
	if (!g_optTankSpawnNotice) g_tankNoticeFlashUntil = g_tankNoticeFlashT0 = 0;
}

void TankNoticeToggleHorde() {
	g_optHordeNotice = !g_optHordeNotice;
	if (!g_optHordeNotice) g_hordeNoticeFlashUntil = g_hordeNoticeFlashT0 = 0;
}

TankNoticeHudMenuState TankNoticeMenuState() {
	return {g_tankNoticeHudFont, g_tankNoticeHudScale, g_tankNoticeHudOffX, g_tankNoticeHudOffY};
}

void TankNoticeSetFont(int font) { g_tankNoticeHudFont = font; }
void TankNoticeSetScale(int scale) { g_tankNoticeHudScale = scale; }

void TankNoticeResetSettings() {
	g_optTankSpawnNotice = g_optHordeNotice = false;
	TankNoticeHudResetPos();
	g_tankNoticeHudFont = 22;
	g_tankNoticeHadLayoutFont = false;
	// Keep the current scale across reloads when the key is absent.
}

void TankNoticeSettingsLoadEnd() {
	TankNoticeFinishSettings(g_tankNoticeHadLayoutFont);
}

void TankNoticeFinishSettings(bool hadLayoutFont) {
	g_tankNoticeHudScale = HudClampScale(g_tankNoticeHudScale);
	if (!hadLayoutFont) g_tankNoticeHudLayoutFont = g_tankNoticeHudFont;
	HudClampFont(&g_tankNoticeHudLayoutFont);
}

static const SkeetoSettingsField kTankNoticeHudFields[] = {
	SkeetoField("tank_spawn_notice", g_optTankSpawnNotice),
	SkeetoField("horde_notice", g_optHordeNotice),
	SkeetoField("tanknoticehud_abs", g_tankNoticeHudAbs),
	SkeetoField("tanknoticehud_align", g_tankNoticeHudAlign),
	SkeetoField("tanknoticehud_offset_x", g_tankNoticeHudOffX),
	SkeetoField("tanknoticehud_offset_y", g_tankNoticeHudOffY),
	SkeetoField("tanknoticehud_font", g_tankNoticeHudFont),
	SkeetoField("tanknoticehud_scale", g_tankNoticeHudScale).KeepOnReset(),
	SkeetoField("tanknoticehud_layout_font", g_tankNoticeHudLayoutFont).OnSet([] { g_tankNoticeHadLayoutFont = true; }),
};

static void TankNoticeSettingsReset() {
	TankNoticeResetSettings();
	TankNoticeResetFlashes();
}

struct TankNoticeHudSettingsReg {
	TankNoticeHudSettingsReg() {
		SkeetoSettingsRegisterFields("tank_notice_hud", kTankNoticeHudFields, nullptr, &TankNoticeSettingsReset);
	}
};
static TankNoticeHudSettingsReg g_tankNoticeHudSettingsReg;
