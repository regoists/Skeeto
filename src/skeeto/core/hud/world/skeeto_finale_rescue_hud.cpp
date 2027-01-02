#include "hud/world/skeeto_finale_rescue_hud.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/satellite/skeeto_hud.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/ui_ids/world.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_bounded_step.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <algorithm>
#include <Windows.h>
#include <cstdio>

static constexpr int kFinaleTankNodeMax = 8;
static bool g_finaleRescueActive = false;
static DWORD g_finaleRescueT0 = 0;
static bool g_finaleRescueVehicleReady = false;
static DWORD g_finaleRescueVehicleAt = 0;
static int g_finaleTankNodeCount = 0;
bool g_optFinaleRescueHud = false;    // finale rescue countdown HUD
int g_finaleHudAlign = 4;
bool g_finaleHudAbs = false;
int g_finaleHudOffX = 0;
int g_finaleHudOffY = 34;
int g_finaleHudFont = 15;
int g_finaleHudScale = 100;
int g_finaleHudLayoutFont = 15;
static unsigned long g_finaleHudFontId = 0;
static int g_finaleHudFontTall = 0;
static unsigned long g_finaleHudFontSmId = 0;
static int g_finaleHudFontSmTall = 0;

void ClampFinaleHud() { ClampHud6(&g_finaleHudAlign, &g_finaleHudOffX, &g_finaleHudOffY, &g_finaleHudFont, g_finaleHudAbs); }
void FinaleHudResetPos() {
	g_finaleHudAlign = 4;
	g_finaleHudOffX = 0;
	g_finaleHudOffY = 34;
	g_finaleHudAbs = false;
}
void FinaleHudInvalidateFont() {
	g_finaleHudFontId = 0;
	g_finaleHudFontTall = 0;
	g_finaleHudFontSmId = 0;
	g_finaleHudFontSmTall = 0;
}

void FinaleHudAdjustSize(int direction, bool font) {
	if (font) {
		g_finaleHudFont = ClampAdd(g_finaleHudFont, direction * kHudFontStep, kHudFontMin, kHudFontMax);
		FinaleHudInvalidateFont();
		ClampFinaleHud();
	} else {
		const int scale = ClampAdd(g_finaleHudScale, direction * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_finaleHudScale = HudClampScale(scale);
	}
}

void FinaleHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_finaleHudAbs, &g_finaleHudOffX, &g_finaleHudOffY, g_finaleHudAlign, dx, dy);
}
bool FinaleRescueHudIsLive() { return g_finaleRescueActive; }

static void FinaleHudEnsureFonts() {
	ClampFinaleHud();
	const int flags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int subFlags = kFontFlagAntiAlias | kFontFlagDropShadow;
	int sm = g_finaleHudFont * 11 / 20;
	if (sm < 12) sm = 12;
	const int mainWant = HudFontPx(g_finaleHudFont);
	const int smWant = HudFontPx(sm);
	if (!g_finaleHudFontId || g_finaleHudFontTall != mainWant) {
		static SurfOwnedHudFont finaleMainFont;
		unsigned long f = SurfAcquireOwnedHudFont(finaleMainFont, mainWant, 800, flags);
		if (f) { g_finaleHudFontId = f; g_finaleHudFontTall = mainWant; }
	}
	if (!g_finaleHudFontSmId || g_finaleHudFontSmTall != smWant) {
		static SurfOwnedHudFont finaleSmallFont;
		unsigned long f = SurfAcquireOwnedHudFont(finaleSmallFont, smWant, 650, subFlags);
		if (f) { g_finaleHudFontSmId = f; g_finaleHudFontSmTall = smWant; }
	}
}
// Finale HUD is deliberately event-driven: no entity scan, no cvar writes,
// and no persistent per-frame state work beyond timestamps and Surface drawing.
void FinaleRescueHudClear() {
	g_finaleRescueActive = false;
	g_finaleRescueT0 = 0;
	g_finaleRescueVehicleReady = false;
	g_finaleRescueVehicleAt = 0;
	g_finaleTankNodeCount = 0;
}

void FinaleRescueHudReset() {
	g_optFinaleRescueHud = false;
	FinaleHudResetPos();
	FinaleRescueHudClear();
}

void FinaleRescueHudToggle() {
	g_optFinaleRescueHud = !g_optFinaleRescueHud;
	if (!g_optFinaleRescueHud) FinaleRescueHudClear();
}

void FinaleRescueHudStart(const char* eventName) {
	if (!g_optFinaleRescueHud || !SkeetoFeaturesOn()) return;
	if (g_finaleRescueActive) return;
	g_finaleRescueActive = true;
	g_finaleRescueT0 = GetTickCount();
	g_finaleRescueVehicleReady = false;
	g_finaleRescueVehicleAt = 0;
	g_finaleTankNodeCount = 0;
	Log("finale rescue HUD start event=%s", eventName ? eventName : "?");
}

void FinaleRescueHudOnTankSpawn() {
	if (!g_finaleRescueActive || g_finaleRescueVehicleReady) return;
	const DWORD now = GetTickCount();
	if (g_finaleTankNodeCount < kFinaleTankNodeMax)
		++g_finaleTankNodeCount;
	Log("finale rescue tank node=%d elapsed=%lus", g_finaleTankNodeCount,
		(unsigned long)((now >= g_finaleRescueT0) ? (now - g_finaleRescueT0) / 1000 : 0));
}

void FinaleRescueHudOnVehicleReady() {
	if (!g_finaleRescueActive) return;
	g_finaleRescueVehicleReady = true;
	g_finaleRescueVehicleAt = GetTickCount();
	Log("finale rescue vehicle_ready elapsed=%lus",
		(unsigned long)((g_finaleRescueVehicleAt >= g_finaleRescueT0)
			? (g_finaleRescueVehicleAt - g_finaleRescueT0) / 1000 : 0));
}
void FinaleRescueHudPaint() {
	const bool preview = HudMenuPage(32);
	if (IdleSwapDeferEntityHud(preview)) return;
	if (!HudWantsDraw(g_optFinaleRescueHud, 32)) return;
	const bool live = g_finaleRescueActive;
	const bool fake = (preview || HudLayoutPeer(g_optFinaleRescueHud, 32)) && !live;
	if (!live && !fake) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	FinaleHudEnsureFonts();
	if (!g_finaleHudFontId || !g_finaleHudFontSmId) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_finaleHudScale;

	const DWORD now = GetTickCount();
	DWORD elapsedMs = 0;
	bool vehicleReady = false;
	int tankNodeCount = 0;
	if (fake) {
		elapsedMs = 155000;
		vehicleReady = false;
		tankNodeCount = 2;
	} else {
		elapsedMs = now >= g_finaleRescueT0 ? now - g_finaleRescueT0 : 0;
		vehicleReady = g_finaleRescueVehicleReady;
		tankNodeCount = g_finaleTankNodeCount;
	}

	const int elapsedSec = (int)(elapsedMs / 1000);
	wchar_t num[16]{};
	swprintf_s(num, 16, L"%02d:%02d", elapsedSec / 60, elapsedSec % 60);

	wchar_t status[48]{};
	swprintf_s(status, 48, tankNodeCount >= kFinaleTankNodeMax
		? UiText(UiId::Text_97534a94, L"%s / 坦克事件 %d+")
		: UiText(UiId::Text_f725d4ab, L"%s / 坦克事件 %d"),
		vehicleReady ? UiText(UiId::Text_4d42322d, L"救援车已到") : UiText(UiId::Text_5c760429, L"等待救援车"), tankNodeCount);
	const wchar_t* title = UiText(UiId::Text_3f855867, L"终局救援");
	const int titleW = SurfTextWFont(g_finaleHudFontSmId, title);
	const int digitH = g_finaleHudFontTall + HudScalePx(2, sc);
	const int digitW = skfinish::DigitsWidth(digitH, num);
	const int fallbackW = SurfTextWFont(g_finaleHudFontId, num);
	const int numW = digitW > fallbackW ? digitW : fallbackW;
	const int statusW = SurfTextWFont(g_finaleHudFontSmId, status);
	const int titleGap = HudScalePx(16, sc);
	int inner = titleW + titleGap + numW;
	if (statusW > inner) inner = statusW;
	if (inner < HudScalePx(112, sc)) inner = HudScalePx(112, sc);

	const int numH = digitH;
	const int smH = g_finaleHudFontSmTall > 0 ? g_finaleHudFontSmTall + 2 : 12;
	const int topH = numH > smH ? numH : smH;
	const int padX = HudScalePx(10, sc);
	const int padY = HudScalePx(6, sc);
	const int barH = HudScalePx(4, sc);
	const int panelW = padX * 2 + inner;
	const int panelH = padY * 2 + topH + HudScalePx(5, sc) + barH
		+ HudScalePx(5, sc) + smH;

	int x = 0, y = 0;
	HudFinalizePos(&g_finaleHudAbs, &g_finaleHudOffX, &g_finaleHudOffY,
		g_finaleHudAlign, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = vehicleReady ? RGB(110, 239, 189) : RGB(255, 190, 84);
	skfinish::Plate(x, y, panelW, panelH, accent, 106);
	const int tx = x + padX;
	int ty = y + padY;
	SurfTextAt(g_finaleHudFontSmId, tx, ty + (topH - smH) / 2, accent, title);
	const COLORREF white = RGB(248, 244, 232);
	const int right = tx + inner;
	if (!skfinish::Digits(right - digitW, ty, digitH, white, num))
		SurfTextAt(g_finaleHudFontId, right - fallbackW, ty, white, num);
	ty += topH + HudScalePx(5, sc);
	// Each notch is one observed Tank event, not an ETA for the rescue vehicle.
	const int gap = HudScalePx(3, sc);
	for (int i = 0; i < kFinaleTankNodeMax; ++i) {
		const int left = tx + i * (inner + gap) / kFinaleTankNodeMax;
		const int end = tx + (i + 1) * (inner + gap) / kFinaleTankNodeMax - gap;
		if (i < tankNodeCount) SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 236);
		else SurfColor(160, 191, 214, 74);
		SurfFill(left, ty, end, ty + barH);
	}
	ty += barH + HudScalePx(5, sc);
	SurfTextAt(g_finaleHudFontSmId, tx, ty, vehicleReady ? accent : RGB(209, 224, 234), status);
}
