#include "hud/world/skeeto_tank_notice_hud.h"
#include "shared/skeeto_animation_clock.h"
#include "hud/skeeto_infected_portrait.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_feature_gate.h"
#include "hud/shared/skeeto_boss_skin.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/world.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <algorithm>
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

void TankSpawnNoticePaint(RECT& occupied) {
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

	const wchar_t* tankText = UiText(UiId::Text_467dd523, L"坦克出现");
	const wchar_t* hordeText = UiText(UiId::Text_1466adfe, L"尸潮来袭");
	const int tankW = SurfTextWFont(g_tankNoticeFontId, tankText);
	const int hordeW = SurfTextWFont(g_tankNoticeFontId, hordeText);
	const int textW = horde ? hordeW : tankW;
	const int textH = g_tankNoticeFontTall;
	const int pad = HudScalePx(8, sc), icon = textH + pad;
	const int wing = icon, panelH = icon + pad * 2;
	const int panelW = (std::min)(sw, (std::max)(tankW, hordeW) + icon + wing * 2 + pad * 5);
	int x = 0, y = 0;
	HudFinalizePos(&g_tankNoticeHudAbs, &g_tankNoticeHudOffX, &g_tankNoticeHudOffY,
		g_tankNoticeHudAlign, sw, sh, panelW, panelH, &x, &y);
	occupied = {x, y, x + panelW, y + panelH};
	const COLORREF accent = horde ? RGB(255, 192, 86) : RGB(255, 98, 82);
	const int portrait = horde ? -1 : HudBindInfectedPortrait(8);
	const int span = textW + (horde || portrait >= 0 ? icon + pad : 0);
	const int ix = x + (panelW - span) / 2, iy = y + pad;
	skfinish::BossBanner(x + wing - pad, y, panelW - 2 * (wing - pad), panelH, alpha);
	if (ix - x >= wing) {
		const int slide = (std::min)(ix - x - wing, pad * alpha / 255);
		skfinish::BossIcon(skfinish::BossMark::Left, x + slide, iy, wing, accent, alpha);
		skfinish::BossIcon(skfinish::BossMark::Right, x + panelW - wing - slide, iy, wing, accent, alpha);
	}
	if (portrait >= 0) {
		SurfColor(255, 174, 152, alpha);
		SurfDrawTextured(ix, iy, ix + icon, iy + icon, portrait);
	} else if (horde) {
		constexpr int peaks[] = {3, 6, 4, 9, 5, 7, 3};
		const int mid = y + panelH / 2;
		for (int k = 0; k < 7; ++k) {
			const int h = (peaks[k] * icon + 10) / 20;
			boss_hud::Fill(ix + k * icon / 7, mid - h, (icon + 13) / 14, h * 2, accent, alpha);
		}
	}
	SurfTextAtAlpha(g_tankNoticeFontId, ix + span - textW, y + (panelH - textH) / 2,
		RGB(255, 244, 224), horde ? hordeText : tankText, alpha);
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
