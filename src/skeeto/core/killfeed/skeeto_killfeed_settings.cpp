#include "killfeed/skeeto_killfeed_settings.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "hud/satellite/skeeto_stock_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_settings_registry.h"
#include "shared/skeeto_bounded_step.h"
#include "shared/skeeto_ui_text.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

static KillFeedSettings killFeedSettings{};
const KillFeedSettings& g_killFeedSettings = killFeedSettings;
static bool iconModeLoaded = false;

void ClampKillFeedPosition() {
	auto& settings = killFeedSettings;
	ClampHudAbsCoord(settings.absolute, &settings.x, &settings.y, -400, 600);
}

void ClampKillFeed() {
	auto& settings = killFeedSettings;
	ClampKillFeedPosition();
	settings.align = std::clamp(settings.align, 0, 5);
	settings.scale = HudClampScale(settings.scale);
	settings.language = UiNormalizeHudLanguage(settings.language);
	settings.side = settings.side ? 1 : 0;
	settings.style = std::clamp(settings.style, 0, 1);
	settings.iconMode = std::clamp(settings.iconMode, 0, 2);
}

void KillFeedNudgeScreen(int dx, int dy) {
	auto& settings = killFeedSettings;
	HudNudgeAbs(&settings.absolute, &settings.x, &settings.y, settings.align, dx, dy);
}

void KillFeedPlace(int sw, int sh, int width, int height, int& x, int& y) {
	auto& settings = killFeedSettings;
	if (!settings.absolute) {
		const bool cs2 = settings.style == 1;
		const int scale = settings.scale;
		settings.x = (std::max)(0, sw - width - HudScalePx(cs2 ? 10 : 28, scale));
		settings.y = HudScalePx(cs2 ? 72 : 48, scale);
		settings.absolute = true;
	}
	HudPlaceAbs(sw, sh, width, height, settings.x, settings.y, &x, &y);
}

static int CycleThree(int current, int direction) {
	const int next = current + direction;
	return next > 2 ? 0 : next < 0 ? 2 : next;
}

void KillFeedApplyEdit(KillFeedEdit edit, int direction) {
	auto& settings = killFeedSettings;
	switch (edit) {
	case KillFeedEdit::Toggle:
		settings.enabled = !settings.enabled;
		if (!settings.enabled) KillFeedClear();
		StockDamageRecordResetSearch();
		break;
	case KillFeedEdit::AdjustScale:
		settings.scale = ClampAdd(settings.scale, direction * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		break;
	case KillFeedEdit::ResetPosition: {
		constexpr KillFeedSettings defaults;
		settings.absolute = defaults.absolute;
		settings.align = defaults.align;
		settings.x = defaults.x;
		settings.y = defaults.y;
		break;
	}
	case KillFeedEdit::CycleSiLang:
		settings.language = CycleThree(settings.language, direction);
		break;
	case KillFeedEdit::CycleSide:
		settings.side = settings.side ? 0 : 1;
		break;
	case KillFeedEdit::CycleStyle:
		settings.style = settings.style ? 0 : 1;
		KillFeedClear();
		break;
	case KillFeedEdit::CycleIconStyle:
		if (settings.style == 1)
			settings.cs2ModIcons = !settings.cs2ModIcons;
		else
			settings.iconMode = CycleThree(settings.iconMode, direction);
		break;
	}
	ClampKillFeed();
}

static void KillFeedResetForLoad() {
	iconModeLoaded = false;
	KillFeedClear();
}

// Read-only legacy key: only applies while killfeed_icon_mode has not been seen.
static void KillFeedLegacyLoad(const char* key, const char* value) {
	int v = 0;
	if (!_stricmp(key, "killfeed_icon_style") && sscanf(value, "%d", &v) == 1 && !iconModeLoaded)
		killFeedSettings.iconMode = (v <= 0) ? 0 : 2;
}

static const SkeetoSettingsField kKillFeedFields[] = {
	SkeetoField("killfeed_hud", killFeedSettings.enabled),
	SkeetoField("killfeed_style", killFeedSettings.style),
	SkeetoField("killfeed_hud_abs", killFeedSettings.absolute),
	SkeetoField("killfeed_hud_align", killFeedSettings.align),
	SkeetoField("killfeed_hud_offset_x", killFeedSettings.x),
	SkeetoField("killfeed_hud_offset_y", killFeedSettings.y),
	SkeetoField("killfeed_hud_scale", killFeedSettings.scale),
	SkeetoField("killfeed_si_lang", killFeedSettings.language).Normalize([](int v) -> int { return UiNormalizeHudLanguage(v); }),
	SkeetoField("killfeed_hud_side", killFeedSettings.side).Flag(),
	SkeetoField("killfeed_icon_mode", killFeedSettings.iconMode)
		.Normalize([](int v) -> int { return std::clamp(v, 0, 2); })
		.OnSet([] { iconModeLoaded = true; }),
	SkeetoField("killfeed_cs2_mod_icons", killFeedSettings.cs2ModIcons),
};

static void KillFeedClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "killfeed_icon_style"); }

struct KillFeedSettingsReg {
	KillFeedSettingsReg() {
		SkeetoSettingsRegisterFields("killfeed", kKillFeedFields, &KillFeedLegacyLoad, &KillFeedResetForLoad, false, &KillFeedClaims);
	}
};
static KillFeedSettingsReg g_killFeedSettingsReg;
