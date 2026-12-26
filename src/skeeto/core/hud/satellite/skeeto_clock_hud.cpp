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

	const int gap = HudScalePx(5, sc);
	const int digitH = g_clockTimeFontTall;
	const int timeH = (std::max)({digitH, g_clockDateFontTall, clockLayoutTimeFontSlot.linePx});
	const int dateH = (std::max)(g_clockDateFontTall, clockLayoutDateFontSlot.linePx);
	const int secH = (std::max)(kSurfOwnedFontMinPx, digitH*2/3);
	timeBuf[5] = 0;
	const wchar_t* seconds = timeBuf + 6;
	const int hmW = skfinish::DigitsWidth(digitH, timeBuf);
	const int secW = skfinish::DigitsWidth(secH, seconds);
	// The two sizes can exhaust their atlas pools independently.
	const int fallbackW = SurfTextWFont(g_clockDateFont, seconds);
	const int faceW = hmW + gap + (std::max)(secW, fallbackW);
	const int inner = (std::max)({faceW, timeW, dateW, SurfTextWFont(layoutTimeFont, L"88:88:88"),
		SurfTextWFont(layoutDateFont, dateBuf)});
	const int icon = (std::max)(20, (timeH+dateH)*4/5);
	const int panelW = inner + icon + 5*gap, panelH = 2*gap + timeH + dateH;
	int x = 0, y = 0;
	HudFinalizePos(&g_clockAbs, &g_clockOffX, &g_clockOffY, g_clockAlign, sw, sh, panelW, panelH, &x, &y);

	// A local-time dial. The warm and cool silhouettes also distinguish it
	// from the elapsed-time stopwatch when both are in the same corner.
	const bool night = st.wHour < 6 || st.wHour >= 18;
	const COLORREF ink = night ? RGB(158, 210, 255) : RGB(255, 202, 117);
	const COLORREF white = RGB(255, 249, 235);
	const int right = x + panelW - 2*gap, top = y + gap;
	const int dy = top + (timeH-digitH)/2;
	skfinish::Ribbon(x, y, panelW, panelH, 106);
	skfinish::Emblem(night ? skfinish::Stamp::Night : skfinish::Stamp::Day,
		x+2*gap, y+(panelH-icon)/2, icon, ink);
	if (skfinish::Digits(right-faceW, dy, digitH, white, timeBuf)) {
		if (skfinish::Digits(right-secW, dy, secH, ink, seconds)) {
			const int rule = dy + digitH - (std::max)(1,gap/2);
			const int length = (st.wSecond+1)*secW/60;
			if (length && digitH > secH + 2) {
				SurfColor(GetRValue(ink),GetGValue(ink),GetBValue(ink),240);
				SurfFill(right-secW,rule,right-secW+length,rule+(std::max)(1,gap/3));
			}
		} else {
			SurfTextAt(g_clockDateFont, right-fallbackW, top+(timeH-g_clockDateFontTall)/2, ink, seconds);
		}
	} else {
		timeBuf[5] = L':';
		SurfTextAt(g_clockTimeFont, right-timeW, dy, white, timeBuf);
	}
	SurfTextAt(g_clockDateFont, right-dateW, top+timeH+(dateH-g_clockDateFontTall)/2,
		RGB(217, 230, 241), dateBuf);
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
