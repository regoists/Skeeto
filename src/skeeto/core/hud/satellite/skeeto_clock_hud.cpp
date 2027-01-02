#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "hud/satellite/skeeto_clock_hud.h"
#include "hud/satellite/skeeto_instrument_skin.h"
#include "shared/skeeto_bounded_step.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_feature_gate.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>

static SurfOwnedHudFont clockLayoutTimeFontSlot;
static SurfOwnedHudFont clockLayoutDateFontSlot;

static ClockHudSettings clockHud{};
const ClockHudSettings& g_clockHud = clockHud;
static bool sawLayoutFont = false;

static void ClockSettingsLoadBegin() {
	sawLayoutFont = false;
}

static void ClampClockHud() {
	clockHud.align = std::clamp(clockHud.align, 0, 3);
	ClampHudAbsCoord(clockHud.absolute, &clockHud.x, &clockHud.y, 0, 600);
	HudClampFont(&clockHud.font);
}

void ClockSettingsLoadEnd() {
	ClampClockHud();
	clockHud.scale = HudClampScale(clockHud.scale);
	if (!sawLayoutFont) clockHud.layoutFont = clockHud.font;
	HudClampFont(&clockHud.layoutFont);
}

// Keep the last complete time/date pair until both requested fonts are ready.
struct ClockFonts {
	unsigned long time, date;
	int timeTall, dateTall;
};
static ClockFonts clockFonts{};

void ClockInvalidateFont() {
	clockFonts = {};
}

void ClockHudApplyEdit(ClockHudEdit edit, int direction) {
	switch (edit) {
	case ClockHudEdit::Toggle:
		clockHud.enabled = !clockHud.enabled;
		break;
	case ClockHudEdit::AdjustScale:
		clockHud.scale = HudClampScale(ClampAdd(clockHud.scale, direction * kHudScaleStep, kHudScaleMin, kHudScaleMax));
		return;
	case ClockHudEdit::AdjustFont:
		clockHud.font += direction * kHudFontStep;
		ClampClockHud();
		ClockInvalidateFont();
		return;
	case ClockHudEdit::ToggleTexture:
		clockHud.texture = !clockHud.texture;
		return;
	case ClockHudEdit::ResetPosition: {
		constexpr ClockHudSettings defaults;
		clockHud.absolute = defaults.absolute;
		clockHud.align = defaults.align;
		clockHud.x = defaults.x;
		clockHud.y = defaults.y;
		break;
	}
	}
	ClampClockHud();
}

void ClockNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&clockHud.absolute, &clockHud.x, &clockHud.y, clockHud.align, dx, dy);
}

static int ClockDateTall(int timeFont) {
	return (std::max)(18, timeFont * 3 / 4);
}

static void SurfEnsureClockFonts() {
	const int timeTall = HudFontPx(clockHud.font);
	const int dateTall = HudFontPx(ClockDateTall(clockHud.font));
	if (clockFonts.time && clockFonts.timeTall == timeTall
		&& clockFonts.date && clockFonts.dateTall == dateTall)
		return;
	const int timeFlags = kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline;
	const int dateFlags = kFontFlagAntiAlias | kFontFlagDropShadow;
	static SurfOwnedHudFont timeFont;
	unsigned long tf = SurfAcquireOwnedHudFont(timeFont, timeTall, 800, timeFlags);
	static SurfOwnedHudFont dateFont;
	unsigned long df = SurfAcquireOwnedHudFont(dateFont, dateTall, 600, dateFlags);
	if (!tf || !df) return;
	clockFonts = {tf, df, timeTall, dateTall};
}

void ClockPaintHud() {
	if (!HudWantsDraw(clockHud.enabled, kMenuPageWorldClock)) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame()) return;
	if (!MenuEnsureSurf()) return;
	ClampHudAbsCoord(clockHud.absolute, &clockHud.x, &clockHud.y, 0, 600);
	SurfEnsureClockFonts();
	if (!clockFonts.time || !clockFonts.date) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	const int sc = clockHud.scale;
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

	const int timeW = SurfTextWFont(clockFonts.time, timeBuf);
	const int dateW = SurfTextWFont(clockFonts.date, dateBuf);

	if (clockHud.texture) {
		using namespace instrument;
		const int reserved = SurfTextWFont(clockFonts.time, L"88:88:88");
		Size size = Fit({HudScalePx(214, sc), HudScalePx(76, sc)}, ClockDigits,
			timeW > reserved ? timeW : reserved, clockFonts.timeTall);
		size = Fit(size, ClockDate, dateW, clockFonts.dateTall);
		int x = 0, y = 0;
		if (DrawPlate(Clock, &clockHud.absolute, &clockHud.x, &clockHud.y, clockHud.align, sw, sh, size, &x, &y)) {
			DrawCenter(x, y, size, ClockDigits, clockFonts.time, timeW, clockFonts.timeTall,
				RGB(236, 252, 255), timeBuf);
			DrawCenter(x, y, size, ClockDate, clockFonts.date, dateW, clockFonts.dateTall,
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

	const int layoutTimePx = HudScalePx(clockHud.layoutFont, sc);
	const int layoutDatePx = HudScalePx(ClockDateTall(clockHud.layoutFont), sc);
	unsigned long layoutTimeFont = HudAcquireLayoutFont(layoutTimePx, clockLayoutTimeFontSlot, 800);
	unsigned long layoutDateFont = HudAcquireLayoutFont(layoutDatePx, clockLayoutDateFontSlot, 600);
	if (!layoutTimeFont || !layoutDateFont) return;

	const int gap = HudScalePx(5, sc);
	const int digitH = clockFonts.timeTall;
	const int timeH = (std::max)({digitH, clockFonts.dateTall, clockLayoutTimeFontSlot.linePx});
	const int dateH = (std::max)(clockFonts.dateTall, clockLayoutDateFontSlot.linePx);
	const int secH = (std::max)(kSurfOwnedFontMinPx, digitH*2/3);
	timeBuf[5] = 0;
	const wchar_t* seconds = timeBuf + 6;
	const int hmW = skfinish::DigitsWidth(digitH, timeBuf);
	const int secW = skfinish::DigitsWidth(secH, seconds);
	// The two sizes can exhaust their atlas pools independently.
	const int fallbackW = SurfTextWFont(clockFonts.date, seconds);
	const int faceW = hmW + gap + (std::max)(secW, fallbackW);
	const int inner = (std::max)({faceW, timeW, dateW, SurfTextWFont(layoutTimeFont, L"88:88:88"),
		SurfTextWFont(layoutDateFont, dateBuf)});
	const int icon = (std::max)(20, (timeH+dateH)*4/5);
	const int panelW = inner + icon + 5*gap, panelH = 2*gap + timeH + dateH;
	int x = 0, y = 0;
	HudFinalizePos(&clockHud.absolute, &clockHud.x, &clockHud.y, clockHud.align, sw, sh, panelW, panelH, &x, &y);

	// A local-time dial. The warm and cool silhouettes also distinguish it
	// from the elapsed-time stopwatch when both are in the same corner.
	const bool night = st.wHour < 6 || st.wHour >= 18;
	const COLORREF ink = night ? RGB(158, 210, 255) : RGB(255, 202, 117);
	const COLORREF white = RGB(255, 249, 235);
	const int right = x + panelW - 2*gap, top = y + gap;
	const int dy = top + (timeH-digitH)/2;
	skfinish::Ribbon(x, y, panelW, panelH, 106);
	skfinish::ClockIcon(night, x+2*gap, y+(panelH-icon)/2, icon, ink);
	if (skfinish::Digits(right-faceW, dy, digitH, white, timeBuf)) {
		if (skfinish::Digits(right-secW, dy, secH, ink, seconds)) {
			const int rule = dy + digitH - (std::max)(1,gap/2);
			const int length = (st.wSecond+1)*secW/60;
			if (length && digitH > secH + 2) {
				SurfColor(GetRValue(ink),GetGValue(ink),GetBValue(ink),240);
				SurfFill(right-secW,rule,right-secW+length,rule+(std::max)(1,gap/3));
			}
		} else {
			SurfTextAt(clockFonts.date, right-fallbackW, top+(timeH-clockFonts.dateTall)/2, ink, seconds);
		}
	} else {
		timeBuf[5] = L':';
		SurfTextAt(clockFonts.time, right-timeW, dy, white, timeBuf);
	}
	SurfTextAt(clockFonts.date, right-dateW, top+timeH+(dateH-clockFonts.dateTall)/2,
		RGB(217, 230, 241), dateBuf);
}

static const SkeetoSettingsField kClockHudFields[] = {
	SkeetoField("clock", clockHud.enabled),
	SkeetoField("clock_align", clockHud.align),
	SkeetoField("clock_abs", clockHud.absolute),
	SkeetoField("clock_offset_x", clockHud.x),
	SkeetoField("clock_offset_y", clockHud.y),
	SkeetoField("clock_font", clockHud.font),
	SkeetoField("clock_scale", clockHud.scale),
	SkeetoField("clock_layout_font", clockHud.layoutFont).OnSet([] { sawLayoutFont = true; }),
	SkeetoField("clock_texture", clockHud.texture),
};

struct ClockHudSettingsReg {
	ClockHudSettingsReg() {
		SkeetoSettingsRegisterFields("clock_hud", kClockHudFields, nullptr, &ClockSettingsLoadBegin);
	}
};
static ClockHudSettingsReg g_clockHudSettingsReg;
