#include "settings/skeeto_ammo_map_hud_settings.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/world/skeeto_map_hud.h"
#include "settings/skeeto_settings_registry.h"
#include "shared/skeeto_bounded_step.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

static AmmoHudSettings ammoHud{};
static AmmoGaugeSettings ammoGauge{};
static UpgradeAmmoHudSettings upgradeAmmoHud{};
const AmmoHudSettings& g_ammoHud = ammoHud;
const AmmoGaugeSettings& g_ammoGauge = ammoGauge;
const UpgradeAmmoHudSettings& g_upgradeAmmoHud = upgradeAmmoHud;

// Map fields stay interleaved with ammo in the existing file order.
static MapHudSettings mapHud{};
const MapHudSettings& g_mapHud = mapHud;
static bool g_ammoMapHadMapLayoutFont = false;
static bool g_ammoMapHadAmmoLayoutFont = false;

struct AmmoGfxLoadState {
	int legacyMode = -1;
	int arcOn = -1, segmentsOn = -1;
	int arcPosition = -1, arcScale = -1, segmentsScale = -1;
	bool explicitStyle = false, explicitPosition = false, explicitScale = false;
};

static AmmoGfxLoadState g_ammoGfxLoad;

static bool ApplyAmmoGfxMigration(AmmoGaugeSettings& gauge, const AmmoGfxLoadState& pending) {
	bool migrated = false;
	if (!pending.explicitStyle) {
		if (pending.legacyMode >= 0) {
			gauge.style = pending.legacyMode == 2 ? 0 : pending.legacyMode;
			migrated = true;
		} else if (pending.segmentsOn == 1) {
			gauge.style = 1;
			migrated = true;
		} else if (pending.arcOn == 1) {
			gauge.style = 0;
			migrated = true;
		}
	}
	if (!pending.explicitPosition) {
		if (pending.arcPosition >= 0) { gauge.position = pending.arcPosition; migrated = true; }
	}
	if (!pending.explicitScale) {
		if (gauge.style == 1 && pending.segmentsScale >= 0) { gauge.scale = pending.segmentsScale; migrated = true; }
		else if (pending.arcScale >= 0) { gauge.scale = pending.arcScale; migrated = true; }
	}
	return migrated;
}

static void ClampAmmoHud() {
	ClampHudAbsCoord(ammoHud.absolute, &ammoHud.x, &ammoHud.y, 0, 7680);
}

static void ClampUpgradeAmmoHud() {
	upgradeAmmoHud.align = std::clamp(upgradeAmmoHud.align, 0, 5);
	ClampHudAbsCoord(upgradeAmmoHud.absolute, &upgradeAmmoHud.x, &upgradeAmmoHud.y, -400, 600);
	upgradeAmmoHud.scale = HudClampScale(upgradeAmmoHud.scale);
}

static int AdjustHudScale(int scale, int direction) {
	return HudClampScale(ClampAdd(scale, direction * kHudScaleStep, kHudScaleMin, kHudScaleMax));
}

void AmmoHudApplyEdit(AmmoHudEdit edit, int direction) {
	switch (edit) {
	case AmmoHudEdit::Toggle: ammoHud.enabled = !ammoHud.enabled; break;
	case AmmoHudEdit::ToggleClipOnly: ammoHud.clipOnly = !ammoHud.clipOnly; break;
	case AmmoHudEdit::ToggleSecClip: ammoHud.secondary = !ammoHud.secondary; break;
	case AmmoHudEdit::AdjustScale:
		ammoHud.scale = AdjustHudScale(ammoHud.scale, direction);
		return;
	case AmmoHudEdit::AdjustFont:
		ammoHud.font = ClampAdd(ammoHud.font, direction * kHudFontStep, kHudFontMin, kHudFontMax);
		ammoHud.layoutFont = ammoHud.font;
		break;
	case AmmoHudEdit::ResetPosition:
		ammoHud.absolute = false;
		ammoHud.x = ammoHud.y = 0;
		break;
	}
	ClampAmmoHud();
}

void UpgradeAmmoHudToggle(bool UpgradeAmmoHudSettings::*option) {
	upgradeAmmoHud.*option = !(upgradeAmmoHud.*option);
	ClampUpgradeAmmoHud();
}

void UpgradeAmmoHudAdjustScale(int direction) {
	upgradeAmmoHud.scale = AdjustHudScale(upgradeAmmoHud.scale, direction);
}

void UpgradeAmmoHudResetPos() {
	upgradeAmmoHud.absolute = false;
	upgradeAmmoHud.align = 4;
	upgradeAmmoHud.x = upgradeAmmoHud.y = 0;
}

void ApplyAmmoGauge(AmmoGaugeSettings gauge) {
	if (gauge.style != 1 && gauge.style != 3) gauge.style = 0;
	gauge.position = std::clamp(gauge.position, 0, 3);
	gauge.scale = std::clamp(gauge.scale, 50, 200);
	ClampHudAbsCoord(gauge.absolute, &gauge.x, &gauge.y, 0, 7680);
	ammoGauge = gauge;
}

void AmmoHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&ammoHud.absolute, &ammoHud.x, &ammoHud.y, 0, dx, dy);
}

void UpgradeAmmoHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&upgradeAmmoHud.absolute, &upgradeAmmoHud.x, &upgradeAmmoHud.y, upgradeAmmoHud.align, dx, dy);
}

void AmmoSegHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&ammoGauge.absolute, &ammoGauge.x, &ammoGauge.y, 0, dx, dy);
	ClampHudAbsCoord(ammoGauge.absolute, &ammoGauge.x, &ammoGauge.y, 0, 7680);
}

void AmmoHudMeasureFonts(int& mainPx, int& smallPx) {
	// Keep the explicit INI value until Surface has a usable screen size.
	if (ammoHud.layoutFont != ammoHud.font) ammoHud.layoutFont = ammoHud.font;
	mainPx = HudScalePx(ammoHud.font, ammoHud.scale);
	smallPx = HudScalePx(HudSmLayoutBase(ammoHud.font), ammoHud.scale);
}

// Resolve each default only once, when the widget can actually draw. A smaller
// viewport clips the result without changing the stored anchor or scheduling I/O.
void AmmoHudPlace(int sw, int sh, int width, int height, int& x, int& y) {
	if (!ammoHud.absolute) {
		ammoHud.x = sw / 2 + 48;
		ammoHud.y = sh / 2 + 36;
		ammoHud.absolute = true;
	}
	HudPlaceAbs(sw, sh, width, height, ammoHud.x, ammoHud.y, &x, &y);
}

void AmmoSegHudPlace(int sw, int sh, int width, int height, int& x, int& y) {
	if (!ammoGauge.absolute) {
		ammoGauge.x = sw / 2 + HudScalePx(34, ammoGauge.scale);
		ammoGauge.y = (std::max)(0, sh / 2 - height / 2);
		ammoGauge.absolute = true;
	}
	HudPlaceAbs(sw, sh, width, height, ammoGauge.x, ammoGauge.y, &x, &y);
}

void UpgradeAmmoHudPlace(int sw, int sh, int width, int height, int& x, int& y) {
	if (!upgradeAmmoHud.absolute) {
		upgradeAmmoHud.x = (std::max)(0, sw / 2 - width - HudScalePx(56, upgradeAmmoHud.scale));
		upgradeAmmoHud.y = sh / 2 + HudScalePx(36, upgradeAmmoHud.scale);
		upgradeAmmoHud.absolute = true;
	}
	HudPlaceAbs(sw, sh, width, height, upgradeAmmoHud.x, upgradeAmmoHud.y, &x, &y);
}

void ClampMapHud() {
	ClampHud6(&mapHud.align, &mapHud.x, &mapHud.y, &mapHud.font, mapHud.absolute);
}

void MapHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&mapHud.absolute, &mapHud.x, &mapHud.y, mapHud.align, dx, dy);
}

void MapHudPlace(int sw, int sh, int width, int height, int& x, int& y) {
	HudFinalizePos(&mapHud.absolute, &mapHud.x, &mapHud.y, mapHud.align, sw, sh, width, height, &x, &y);
}

void MapHudApplyEdit(MapHudEdit edit, int direction) {
	switch (edit) {
	case MapHudEdit::Toggle:
		mapHud.enabled = !mapHud.enabled;
		break;
	case MapHudEdit::AdjustScale:
		mapHud.scale = AdjustHudScale(mapHud.scale, direction);
		return;
	case MapHudEdit::AdjustFont:
		mapHud.font = ClampAdd(mapHud.font, direction * kHudFontStep, kHudFontMin, kHudFontMax);
		MapHudInvalidateFont();
		break;
	case MapHudEdit::ResetPosition: {
		constexpr MapHudSettings defaults;
		mapHud.absolute = defaults.absolute;
		mapHud.align = defaults.align;
		mapHud.x = defaults.x;
		mapHud.y = defaults.y;
		break;
	}
	}
	ClampMapHud();
}

void AmmoMapHudSettingsLoadBegin() {
	g_ammoMapHadMapLayoutFont = false;
	g_ammoMapHadAmmoLayoutFont = false;
	g_ammoGfxLoad = {};
}

bool AmmoMapHudSettingsLoadEnd() {
	ClampMapHud();
	mapHud.scale = HudClampScale(mapHud.scale);
	if (!g_ammoMapHadMapLayoutFont) mapHud.layoutFont = mapHud.font;
	HudClampFont(&mapHud.layoutFont);
	ClampAmmoHud();
	HudClampFont(&ammoHud.font);
	ammoHud.scale = HudClampScale(ammoHud.scale);
	if (g_ammoMapHadAmmoLayoutFont) HudClampFont(&ammoHud.layoutFont);
	else ammoHud.layoutFont = ammoHud.font;
	const bool migrated = ApplyAmmoGfxMigration(ammoGauge, g_ammoGfxLoad);
	ApplyAmmoGauge(ammoGauge);
	ClampUpgradeAmmoHud();
	return migrated;
}

static int NormalizeAmmoGfxStyle(int v) { return v == 2 ? 0 : v; }

static const SkeetoSettingsField kAmmoMapHudFields[] = {
	SkeetoField("ammohud", ammoHud.enabled),
	SkeetoField("ammohud_clip_only", ammoHud.clipOnly),
	SkeetoField("ammohud_sec_clip", ammoHud.secondary),
	SkeetoField("ammohud_abs", ammoHud.absolute),
	SkeetoField("ammo_gfx_style", ammoGauge.style).Normalize(&NormalizeAmmoGfxStyle)
		.OnSet([] { g_ammoGfxLoad.explicitStyle = true; }),
	SkeetoField("ammo_gfx_pos", ammoGauge.position).OnSet([] { g_ammoGfxLoad.explicitPosition = true; }),
	SkeetoField("ammo_gfx_scale", ammoGauge.scale).OnSet([] { g_ammoGfxLoad.explicitScale = true; }),
	SkeetoField("ammo_seg_ox", ammoGauge.x).OnSet([] { ammoGauge.absolute = true; }),
	SkeetoField("ammo_seg_oy", ammoGauge.y).OnSet([] { ammoGauge.absolute = true; }),
	SkeetoField("ammo_seg_abs", ammoGauge.absolute),
	SkeetoField("ammohud_offset_x", ammoHud.x),
	SkeetoField("ammohud_offset_y", ammoHud.y),
	SkeetoField("ammohud_font", ammoHud.font),
	SkeetoField("maphud", mapHud.enabled),
	SkeetoField("maphud_abs", mapHud.absolute),
	SkeetoField("maphud_align", mapHud.align),
	SkeetoField("maphud_offset_x", mapHud.x),
	SkeetoField("maphud_offset_y", mapHud.y),
	SkeetoField("maphud_font", mapHud.font),
	SkeetoField("ammohud_scale", ammoHud.scale),
	SkeetoField("maphud_scale", mapHud.scale),
	SkeetoField("maphud_layout_font", mapHud.layoutFont).OnSet([] { g_ammoMapHadMapLayoutFont = true; }),
	SkeetoField("ammohud_layout_font", ammoHud.layoutFont).OnSet([] { g_ammoMapHadAmmoLayoutFont = true; }),
	SkeetoField("upgradeammo_hud", upgradeAmmoHud.enabled),
	SkeetoField("upgradeammo_hud_explosive", upgradeAmmoHud.explosive),
	SkeetoField("upgradeammo_hud_incendiary", upgradeAmmoHud.incendiary),
	SkeetoField("upgradeammo_hud_laser", upgradeAmmoHud.laser),
	SkeetoField("upgradeammo_hud_abs", upgradeAmmoHud.absolute),
	SkeetoField("upgradeammo_hud_align", upgradeAmmoHud.align),
	SkeetoField("upgradeammo_hud_offset_x", upgradeAmmoHud.x),
	SkeetoField("upgradeammo_hud_offset_y", upgradeAmmoHud.y),
	SkeetoField("upgradeammo_hud_scale", upgradeAmmoHud.scale),
};

// Inputs of the pre-unification gauge keys, applied once by LoadEnd.
static void AmmoMapHudSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	auto& pending = g_ammoGfxLoad;
	int* target = !strcmp(key, "ammo_arc_on") ? &pending.arcOn
		: !strcmp(key, "ammo_arc_pos") ? &pending.arcPosition
		: !strcmp(key, "ammo_arc_scale") ? &pending.arcScale
		: !strcmp(key, "ammo_seg_on") ? &pending.segmentsOn
		: !strcmp(key, "ammo_seg_scale") ? &pending.segmentsScale
		: !strcmp(key, "ammo_gfx_mode") ? &pending.legacyMode : nullptr;
	int v = 0;
	if (!target || sscanf(value, "%d", &v) != 1) return;
	*target = target == &pending.arcOn || target == &pending.segmentsOn ? v != 0 : v;
}

static void AmmoMapHudClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	static const char* const keys[] = {
		"ammo_arc_on", "ammo_arc_pos", "ammo_arc_scale", "ammo_seg_on", "ammo_seg_scale", "ammo_gfx_mode"
	};
	SkeetoSettingsVisitLiteral(ctx, visit, keys, 6);
}

struct AmmoMapHudSettingsReg {
	AmmoMapHudSettingsReg() {
		SkeetoSettingsRegisterFields("ammo_map_hud", kAmmoMapHudFields, &AmmoMapHudSettingsLoad, nullptr, true, &AmmoMapHudClaims);
	}
};
static AmmoMapHudSettingsReg g_ammoMapHudSettingsReg;
