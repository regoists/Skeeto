#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "hud/world/skeeto_route_progress_hud.h"
#include "hud/world/skeeto_route_progress_hud_externs.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_ui_text.h"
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
	const int tall = HudFontPx(24);
	static SurfOwnedHudFont progressFont;
	const unsigned long font = SurfAcquireOwnedHudFont(progressFont, tall, 700, kFontFlagAntiAlias | kFontFlagDropShadow);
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
		if (length > suffix && wcscmp(text + length - suffix, value) == 0)
			text[length - suffix] = 0;
		else
			value[0] = 0;
		textWidth = SurfTextWFont(font, text);
		numberW = skfinish::DigitsWidth(tall, value);
		valueBox = (std::max)(skfinish::DigitsWidth(tall, L"100%"), SurfTextWFont(font, L"100%"));
	}
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	const int pad = HudScalePx(14, 100), trackH = HudScalePx(4, 100);
	const int labelH = (std::max)(tall, progressFont.linePx);
	const int width = textWidth + pad * 2 + (value[0] ? pad + valueBox : 0);
	const int height = labelH + pad + trackH + HudScalePx(8, 100);
	int x = 0, y = 0;
	HudFinalizePos(&g_routeProgressAbs, &g_routeProgressX, &g_routeProgressY, 4,
		sw, sh, width, height, &x, &y);
	const COLORREF accent = serverFlow ? RGB(107, 235, 201) : RGB(255, 196, 101);
	skfinish::Plate(x, y, width, height, accent, preview ? 155 : 118);
	const int tx = x + pad, ty = y + pad / 2;
	SurfTextAt(font, tx, ty + (labelH - progressFont.linePx) / 2, RGB(242, 247, 249), text);
	if (value[0] && !skfinish::Digits(x + width - pad - numberW, ty + (labelH - tall) / 2, tall, accent, value))
		SurfTextAt(font, x + width - pad - SurfTextWFont(font, value), ty, accent, value);
	const int line = y + height - pad / 2 - trackH, inner = width - pad * 2;
	skfinish::Meter(tx, line, inner, trackH, threshold * .01f, accent);
	for (int i = 1; i < 4; ++i) {
		const int tick = tx + i * inner / 4;
		SurfColor(5, 17, 28, 220);
		SurfFill(tick - 1, line, tick + 1, line + trackH);
	}
	const int cursor = tx + inner * (std::clamp)(threshold, 0, 100) / 100;
	SurfColor(255, 252, 233, 248);
	SurfFill(cursor - 1, line - trackH / 2, cursor + 1, line + trackH + trackH / 2);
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
