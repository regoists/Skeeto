#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "hud/satellite/skeeto_clock_hud.h"
#include "hud/satellite/skeeto_instrument_skin.h"
#include "hud/satellite/skeeto_clock_hud_externs.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/pages/skeeto_clock_hud_menu.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>

static SurfOwnedHudFont clockLayoutTimeFontSlot;
static SurfOwnedHudFont clockLayoutDateFontSlot;

bool g_optClock = false;
int g_clockAlign = 1;    // legacy; ignored once g_clockAbs
bool g_clockAbs = false;
int g_clockOffX = 16;
int g_clockOffY = 16;
int g_clockFont = 26;    // time px; date is derived
int g_clockScale = 100;
bool g_clockTexture = false;
int g_clockLayoutFont = 26;
static bool g_clockHudSawLayoutFont = false;

void ClockSettingsLoadBegin() {
	g_clockHudSawLayoutFont = false;
}

void ClockSettingsLoadEnd() {
	if (!g_clockHudSawLayoutFont) g_clockLayoutFont = g_clockFont;
	HudClampFont(&g_clockLayoutFont);
}

static unsigned long g_clockTimeFont = 0;
static int g_clockTimeFontTall = 0;
static unsigned long g_clockDateFont = 0;
static int g_clockDateFontTall = 0;

void ClampClockHud() {
	if (g_clockAlign < 0) g_clockAlign = 0;
	if (g_clockAlign > 3) g_clockAlign = 3;
	ClampHudAbsCoord(g_clockAbs, &g_clockOffX, &g_clockOffY, 0, 600);
	if (g_clockFont < kHudFontMin) g_clockFont = kHudFontMin;
	if (g_clockFont > kHudFontMax) g_clockFont = kHudFontMax;
}

void ClockInvalidateFont() {
	g_clockTimeFont = 0;
	g_clockTimeFontTall = 0;
	g_clockDateFont = 0;
	g_clockDateFontTall = 0;
}

void ClockResetPos() {
	g_clockAlign = 1;
	g_clockOffX = 16;
	g_clockOffY = 16;
	g_clockAbs = false;
}

int ClockDateLayoutTall(int layoutTimeFont) {
	int d = layoutTimeFont * 3 / 4;
	if (d < 18) d = 18;
	if (layoutTimeFont > 20 && d > layoutTimeFont - 2) d = layoutTimeFont - 2;
	return d;
}

void ClockNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&g_clockAbs, &g_clockOffX, &g_clockOffY, g_clockAlign, dx, dy);
}

int ClockDateTall() {
	int d = g_clockFont * 3 / 4;
	if (d < 18) d = 18;
	if (g_clockFont > 20 && d > g_clockFont - 2) d = g_clockFont - 2;
	return d;
}

void SurfEnsureClockFonts() {
	ClampClockHud();
	const int timeTall = HudFontPx(g_clockFont);
	const int dateTall = HudFontPx(ClockDateTall());
	if (g_clockTimeFont && g_clockTimeFontTall == timeTall
		&& g_clockDateFont && g_clockDateFontTall == dateTall)
		return;
	const int timeFlags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int dateFlags = kFontFlagAntiAlias | kFontFlagDropShadow;
	static SurfOwnedHudFont timeFont;
	unsigned long tf = SurfAcquireOwnedHudFont(timeFont, timeTall, 800, timeFlags);
	static SurfOwnedHudFont dateFont;
	unsigned long df = SurfAcquireOwnedHudFont(dateFont, dateTall, 600, dateFlags);
	if (!tf || !df) return;
	g_clockTimeFont = tf;
	g_clockTimeFontTall = timeTall;
	g_clockDateFont = df;
	g_clockDateFontTall = dateTall;
}

void ClockPaintHud() {
	const bool preview = HudMenuPage(kMenuPageWorldClock);
	if (!HudWantsDraw(g_optClock, kMenuPageWorldClock)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	SurfEnsureClockFonts();
	if (!g_clockTimeFont || !g_clockDateFont) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = g_clockScale;
	SYSTEMTIME st{};
	GetLocalTime(&st);
	static constexpr UiTextList<7> kWeek = {{
		{UiId::Text_7f01ae09, L"日"},
		{UiId::Text_0eeab7b8, L"一"},
		{UiId::Text_a1db2cda, L"二"},
		{UiId::Text_df280cf1, L"三"},
		{UiId::Text_256be3fe, L"四"},
		{UiId::Text_23c0b483, L"五"},
		{UiId::Text_bacffcf1, L"六"}
	}};
	const wchar_t* week = kWeek[st.wDayOfWeek <= 6 ? st.wDayOfWeek : 0];

	wchar_t timeBuf[16]{};
	swprintf_s(timeBuf, 16, L"%02u:%02u:%02u", st.wHour, st.wMinute, st.wSecond);
	wchar_t dateBuf[40]{};
	swprintf_s(dateBuf, 40, UiText(UiId::Text_f0e98150, L"%u月%u日  周%s"), st.wMonth, st.wDay, week);

	const int timeW = SurfTextWFont(g_clockTimeFont, timeBuf);
	const int dateW = SurfTextWFont(g_clockDateFont, dateBuf);

	if (g_clockTexture) {
		using namespace instrument;
		const int reserved = SurfTextWFont(g_clockTimeFont, L"88:88:88");
		Size size = Fit({HudScalePx(214, sc), HudScalePx(76, sc)}, ClockDigits,
			timeW > reserved ? timeW : reserved, g_clockTimeFontTall);
		size = Fit(size, ClockDate, dateW, g_clockDateFontTall);
		int x = 0, y = 0;
		if (DrawPlate(Clock, &g_clockAbs, &g_clockOffX, &g_clockOffY, g_clockAlign, sw, sh, size, &x, &y)) {
			DrawCenter(x, y, size, ClockDigits, g_clockTimeFont, timeW, g_clockTimeFontTall,
				RGB(236, 252, 255), timeBuf);
			DrawCenter(x, y, size, ClockDate, g_clockDateFont, dateW, g_clockDateFontTall,
				RGB(164, 216, 228), dateBuf);
			const int bx = x + Px(size.w, 13), by = y + Px(size.h, 87);
			const int width = Px(size.w, 76);
			const int fill = width * st.wSecond / 59;
			SurfColor(64, 214, 232, 200);
			if (fill > 0) SurfFill(bx, by, bx + fill, by + 2);
			SurfColor(255, 255, 255, 28);
			SurfFill(bx + fill, by, bx + width, by + 2);
			return;
		}
	}

	const int layoutTimePx = HudScalePx(g_clockLayoutFont, sc);
	const int layoutDatePx = HudScalePx(ClockDateLayoutTall(g_clockLayoutFont), sc);
	unsigned long layoutTimeFont = HudAcquireLayoutFont(layoutTimePx, clockLayoutTimeFontSlot, 800);
	unsigned long layoutDateFont = HudAcquireLayoutFont(layoutDatePx, clockLayoutDateFontSlot, 600);
	if (!layoutTimeFont || !layoutDateFont) return;

	const int padX = HudScalePx(13, sc), padY = HudScalePx(8, sc);
	const int gap = HudScalePx(5, sc), trackH = HudScalePx(3, sc);
	const int timeH = (std::max)(g_clockTimeFontTall, clockLayoutTimeFontSlot.linePx);
	const int dateH = (std::max)(g_clockDateFontTall, clockLayoutDateFontSlot.linePx);
	const int digitH = g_clockTimeFontTall, secH = (std::max)(kSurfOwnedFontMinPx, digitH * 2 / 3);
	// Split only the clock readout. The localized date remains a single run.
	timeBuf[5] = 0;
	const wchar_t* seconds = timeBuf + 6;
	const int hmW = skfinish::DigitsWidth(digitH, timeBuf);
	const int secW = skfinish::DigitsWidth(secH, seconds);
	const int faceW = hmW + gap + secW;
	const int inner = (std::max)({faceW, timeW, dateW, SurfTextWFont(layoutTimeFont, L"88:88:88"),
		SurfTextWFont(layoutDateFont, dateBuf), HudScalePx(112, sc)});
	const int panelW = padX * 2 + inner;
	const int panelH = padY * 2 + timeH + dateH + gap * 2 + trackH;
	int x = 0, y = 0;
	HudFinalizePos(&g_clockAbs, &g_clockOffX, &g_clockOffY, g_clockAlign, sw, sh, panelW, panelH, &x, &y);

	const COLORREF accent = RGB(117, 225, 248), white = RGB(255, 249, 232);
	skfinish::Plate(x, y, panelW, panelH, accent, preview ? 155 : 105);
	const int tx = x + padX, ty = y + padY;
	const int dx = tx + (inner - faceW) / 2, dy = ty + (timeH - digitH) / 2;
	if (skfinish::Digits(dx, dy, digitH, white, timeBuf)) {
		if (!skfinish::Digits(dx + hmW + gap, dy + digitH - secH, secH, accent, seconds))
			SurfTextAt(g_clockDateFont, dx + hmW + gap, dy + digitH - g_clockDateFontTall, accent, seconds);
	} else {
		timeBuf[5] = L':';
		SurfTextAt(g_clockTimeFont, tx + (inner - timeW) / 2, dy, white, timeBuf);
	}
	const int line = ty + timeH + gap;
	skfinish::Meter(tx, line, inner, trackH, (st.wSecond + st.wMilliseconds * .001f) / 60.f, accent);
	for (int i = 1; i < 6; ++i) {
		const int tick = tx + i * inner / 6;
		SurfColor(223, 244, 255, i == 3 ? 185 : 100);
		SurfFill(tick, line - 1, tick + 1, line + trackH + 1);
	}
	SurfTextAt(g_clockDateFont, tx + (inner - dateW) / 2, line + trackH + gap + (dateH - g_clockDateFontTall) / 2,
		RGB(183, 213, 231), dateBuf);
}

static const SkeetoSettingsField kClockHudFields[] = {
	SkeetoField("clock", g_optClock),
	SkeetoField("clock_align", g_clockAlign),
	SkeetoField("clock_abs", g_clockAbs),
	SkeetoField("clock_offset_x", g_clockOffX),
	SkeetoField("clock_offset_y", g_clockOffY),
	SkeetoField("clock_font", g_clockFont),
	SkeetoField("clock_scale", g_clockScale),
	SkeetoField("clock_layout_font", g_clockLayoutFont).OnSet([] { g_clockHudSawLayoutFont = true; }),
	SkeetoField("clock_texture", g_clockTexture),
};

struct ClockHudSettingsReg {
	ClockHudSettingsReg() {
		SkeetoSettingsRegisterFields("clock_hud", kClockHudFields);
	}
};
static ClockHudSettingsReg g_clockHudSettingsReg;

static void ClockHudMenuAdjustFont(int delta) {
	g_clockFont += delta;
	ClampClockHud();
	ClockInvalidateFont();
	SaveSettings();
	Log("menu: clockFont=%d", g_clockFont);
	EngClientCmd("play buttons/button14");
}

bool ClockHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageWorldClock) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ClockHudMenuItem* item = MenuRowAt(kClockHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ClockHudMenuAction::Toggle:
		g_optClock = !g_optClock;
		break;
	case ClockHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case ClockHudMenuAction::ToggleTexture:
		return MenuSelectChoice(digit);
	case ClockHudMenuAction::ResetPosition:
		ClockResetPos();
		break;
	default:
		return false;
	}
	ClampClockHud();
	SaveSettings();
	Log("menu: clock=%d align=%d ox=%d oy=%d font=%d",
		g_optClock ? 1 : 0, g_clockAlign, g_clockOffX, g_clockOffY, g_clockFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool ClockHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageWorldClock) return false;
	const auto* selected = MenuRowAt(kClockHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == ClockHudMenuAction::ToggleTexture) {
		g_clockTexture = !g_clockTexture;
		SaveSettings();
		return true;
	}
	if (MenuFontAdjustHeld()) ClockHudMenuAdjustFont(dir * kHudFontStep);
	else {
		g_clockScale = ClampAdd(g_clockScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_clockScale = HudClampScale(g_clockScale);
		SaveSettings();
	}
	return true;
}
