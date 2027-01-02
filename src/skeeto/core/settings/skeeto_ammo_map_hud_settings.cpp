#include "settings/skeeto_ammo_map_hud_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/world/skeeto_map_hud.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"

#include <cstdio>
#include <cstring>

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

void AmmoMapHudSettingsLoadBegin() {
	g_ammoMapHadMapLayoutFont = false;
	g_ammoMapHadAmmoLayoutFont = false;
	g_ammoGfxLoad = {};
}

bool AmmoMapHudSettingsLoadEnd() {
	if (!g_ammoMapHadMapLayoutFont) g_mapHudLayoutFont = g_mapHudFont;
	HudClampFont(&g_mapHudLayoutFont);
	auto gauge = g_ammoGauge;
	const bool migrated = ApplyAmmoGfxMigration(gauge, g_ammoGfxLoad);
	AmmoHudFinishLoad(gauge, g_ammoMapHadAmmoLayoutFont);
	return migrated;
}

static int NormalizeAmmoGfxStyle(int v) { return v == 2 ? 0 : v; }

static const SkeetoSettingsField kAmmoMapHudFields[] = {
	SkeetoField("ammohud", g_optAmmoHud),
	SkeetoField("ammohud_clip_only", g_optAmmoHudClipOnly),
	SkeetoField("ammohud_sec_clip", g_optAmmoHudSecClip),
	SkeetoField("ammohud_abs", g_ammoHudAbs),
	SkeetoField("ammo_gfx_style", g_ammoGauge.style).Normalize(&NormalizeAmmoGfxStyle)
		.OnSet([] { g_ammoGfxLoad.explicitStyle = true; }),
	SkeetoField("ammo_gfx_pos", g_ammoGauge.position).OnSet([] { g_ammoGfxLoad.explicitPosition = true; }),
	SkeetoField("ammo_gfx_scale", g_ammoGauge.scale).OnSet([] { g_ammoGfxLoad.explicitScale = true; }),
	SkeetoField("ammo_seg_ox", g_ammoSegOffX).OnSet([] { g_ammoSegAbs = true; }),
	SkeetoField("ammo_seg_oy", g_ammoSegOffY).OnSet([] { g_ammoSegAbs = true; }),
	SkeetoField("ammo_seg_abs", g_ammoSegAbs),
	SkeetoField("ammohud_offset_x", g_ammoHudOffX),
	SkeetoField("ammohud_offset_y", g_ammoHudOffY),
	SkeetoField("ammohud_font", g_ammoHudFont),
	SkeetoField("maphud", g_optMapHud),
	SkeetoField("maphud_abs", g_mapHudAbs),
	SkeetoField("maphud_align", g_mapHudAlign),
	SkeetoField("maphud_offset_x", g_mapHudOffX),
	SkeetoField("maphud_offset_y", g_mapHudOffY),
	SkeetoField("maphud_font", g_mapHudFont),
	SkeetoField("ammohud_scale", g_ammoHudScale),
	SkeetoField("maphud_scale", g_mapHudScale),
	SkeetoField("maphud_layout_font", g_mapHudLayoutFont).OnSet([] { g_ammoMapHadMapLayoutFont = true; }),
	SkeetoField("ammohud_layout_font", g_ammoHudLayoutFont).OnSet([] { g_ammoMapHadAmmoLayoutFont = true; }),
	SkeetoField("upgradeammo_hud", g_upgradeAmmoHud.enabled),
	SkeetoField("upgradeammo_hud_explosive", g_upgradeAmmoHud.explosive),
	SkeetoField("upgradeammo_hud_incendiary", g_upgradeAmmoHud.incendiary),
	SkeetoField("upgradeammo_hud_laser", g_upgradeAmmoHud.laser),
	SkeetoField("upgradeammo_hud_abs", g_upgradeAmmoHudAbs),
	SkeetoField("upgradeammo_hud_align", g_upgradeAmmoHudAlign),
	SkeetoField("upgradeammo_hud_offset_x", g_upgradeAmmoHudOffX),
	SkeetoField("upgradeammo_hud_offset_y", g_upgradeAmmoHudOffY),
	SkeetoField("upgradeammo_hud_scale", g_upgradeAmmoHudScale),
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
