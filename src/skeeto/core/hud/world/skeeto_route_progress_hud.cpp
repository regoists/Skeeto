#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "hud/world/skeeto_route_progress_hud.h"
#include "hud/world/skeeto_route_progress_hud_externs.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/ui_ids/navigation.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "navigation/skeeto_navigation.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cwchar>

bool g_optRouteProgressHud = false;
int g_routeProgressMode = 0; // 0: threshold notices (default), 1: live percentage
bool g_routeProgressAbs = false;
int g_routeProgressX = 0, g_routeProgressY = 120;
void RouteProgressHudPaint() {
	const bool preview = HudMenuPage(kMenuPageRouteProgressHud)
		|| HudLayoutPeer(g_optRouteProgressHud, kMenuPageRouteProgressHud);
	const int threshold = preview ? 50 : g_routeProgressMode == 1
		? skeeto_nav::ProgressPercent() : skeeto_nav::ProgressNotice();
	if (threshold < 0 || (!preview && g_routeProgressMode == 0 && threshold == 0) || !MenuEnsureSurf()) return;
	const int tall = HudFontPx(28);
	static SurfOwnedHudFont progressFont;
	const unsigned long font = SurfAcquireOwnedHudFont(progressFont, HudFontPx(17), 700, kFontFlagAntiAlias | kFontFlagOutline);
	if (!font) return;
	// Cached percentage label, remeasured only on value/font/language changes.
	static wchar_t text[96]{}, value[12]{};
	static int previous = 0, previousTall = 0, previousEpoch = 0, textWidth = 0;
	static int numberW = 0, valueBox = 0;
	static unsigned long previousFont = 0; static bool previousEnglish = false;
	const bool serverFlow = !preview && skeeto_nav::ProgressAuthoritative();
	static bool previousServerFlow = false;
	const bool english = g_uiEnglish.load(std::memory_order_relaxed);
	if (threshold != previous || font != previousFont || tall != previousTall
		|| serverFlow != previousServerFlow || english != previousEnglish || previousEpoch != progressFont.epoch) {
		previousEpoch = progressFont.epoch;
		previous = threshold; previousFont = font; previousTall = tall; previousEnglish = english;
		previousServerFlow = serverFlow;
		swprintf_s(text, serverFlow ? UiText(UiId::ProgressServerToast, L"章节完成度 %d%%")
			: UiText(UiId::ProgressToast, L"章节路程约 %d%%"), threshold);
		// Both translations end in a percentage. Keep the localized
		// approximate/authoritative qualifier attached to the label.
		swprintf_s(value, L"%d%%", threshold);
		const size_t length = wcslen(text), suffix = wcslen(value);
		if (length > suffix && wcscmp(text + length - suffix, value) == 0) {
			size_t end = length - suffix;
			if (text[end - 1] == L' ') --end;
			text[end] = 0;
		} else {
			value[0] = 0;
		}
		textWidth = SurfTextWFont(font, text);
		numberW = skfinish::DigitsWidth(tall, value);
		valueBox = (std::max)(skfinish::DigitsWidth(tall, L"100%"), SurfTextWFont(font, L"100%"));
	}
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int pad = HudScalePx(10, 100), gap = HudScalePx(5, 100);
	const int labelH = (std::max)(tall, progressFont.linePx);
	const int width = textWidth + pad * 2 + (value[0] ? pad + valueBox : 0);
	const int height = labelH + gap * 4;
	int x = 0, y = 0;
	HudFinalizePos(&g_routeProgressAbs, &g_routeProgressX, &g_routeProgressY, 4,
		sw, sh, width, height, &x, &y);
	const COLORREF accent = serverFlow ? RGB(107, 235, 201) : RGB(255, 201, 104);
	skfinish::Wash(x, y, width, height, RGB(6, 16, 23), 96);
	const int tx = x + pad, ty = y + gap;
	const int end = x + width - pad;
	SurfTextAt(font, tx, ty + (labelH - progressFont.linePx) / 2, RGB(242, 247, 249), text);
	if (value[0] && !skfinish::Digits(end - numberW, ty + (labelH - tall) / 2, tall, accent, value))
		SurfTextAt(font, end - SurfTextWFont(font, value), ty + (labelH - progressFont.linePx) / 2, accent, value);

	// A route with a moving marker. Separate the travelled portion from the
	// unvisited milestones, even when the scene washes out their hues.
	const int stroke = HudScalePx(2, 100);
	const int mid = ty + labelH + gap + 1;
	const int line = mid - stroke / 2;
	const int cursor = tx + (end - tx) * (std::clamp)(threshold, 0, 100) / 100;
	SurfColor(6, 15, 23, 207);
	SurfFill(tx - 1, line - 1, end + 1, line + stroke + 1);
	SurfColor(178, 198, 213, 138);
	if (cursor < end) SurfFill(cursor, line, end, line + stroke);
	SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 242);
	if (cursor > tx) SurfFill(tx, line, cursor, line + stroke);
	for (int i = 1; i <= 4; ++i) {
		const int station = tx + (end - tx) * i / 4;
		if (station <= cursor + gap) continue;
		SurfColor(183, 211, 227, 223);
		SurfFill(station - 1, line - stroke, station + 1, line + 2 * stroke);
	}
	SurfColor(6, 15, 23, 226);
	SurfFill(cursor - gap, mid - gap, cursor + gap, mid + gap);
	SurfColor(255, 250, 233, 255);
	SurfFill(cursor - stroke, mid - stroke, cursor + stroke, mid + stroke);
}

bool g_routeProgressSound = true;

static const SkeetoSettingsField kRouteProgressHudFields[] = {
	SkeetoField("route_progress_hud", g_optRouteProgressHud),
	SkeetoField("route_progress_abs", g_routeProgressAbs),
	SkeetoField("route_progress_x", g_routeProgressX),
	SkeetoField("route_progress_y", g_routeProgressY),
	SkeetoField("route_progress_mode", g_routeProgressMode).Normalize([](int v) -> int { return v == 1 ? 1 : 0; }),
	SkeetoField("route_progress_sound", g_routeProgressSound),
};

struct RouteProgressHudSettingsReg {
	RouteProgressHudSettingsReg() {
		SkeetoSettingsRegisterFields("route_progress_hud", kRouteProgressHudFields);
	}
};
static RouteProgressHudSettingsReg g_routeProgressHudSettingsReg;
