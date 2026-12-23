#include "settings/skeeto_overlay_hud_settings.h"

#include "settings/skeeto_settings_registry.h"

#include <algorithm>
#include <cstdio>

OverlayHudSettings g_overlayHudSettings;
static OverlayHudLoadState g_overlayHudLoadPending{};

void AmmoArcOverlaySettings::ResetPlacement() {
	const AmmoArcOverlaySettings defaults;
	offsetX = defaults.offsetX;
	offsetY = defaults.offsetY;
	scale = defaults.scale;
	side = defaults.side;
}

void ReloadRingOverlaySettings::ResetPlacement() {
	const ReloadRingOverlaySettings defaults;
	offsetX = defaults.offsetX;
	offsetY = defaults.offsetY;
	size = defaults.size;
}

void FireGateOverlaySettings::ResetPlacement() {
	const FireGateOverlaySettings defaults;
	offsetX = defaults.offsetX;
	offsetY = defaults.offsetY;
	size = defaults.size;
	side = defaults.side;
}

void OverlayHudSettingsLoadBegin() {
	g_overlayHudLoadPending = {};
}

static bool OverlayHudMigrateAmmoAnchor(const OverlayHudLoadState& pending) {
	// Before four-way positioning, X stored the circle's absolute crosshair offset.
	// The new layout adds its 76px side anchor, so remove that anchor once for
	// released configs that have the old X key but no side key.
	if (pending.sawAmmoOffsetX && !pending.sawAmmoSide) {
		g_overlayHudSettings.ammo.offsetX = std::clamp(g_overlayHudSettings.ammo.offsetX, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
		g_overlayHudSettings.ammo.offsetX = std::clamp(g_overlayHudSettings.ammo.offsetX - 76, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
		g_overlayHudSettings.ammo.side = AmmoArcOverlaySettings{}.side;
		return true;
	}
	return false;
}

void OverlayHudClampSettings() {
	auto& ammo = g_overlayHudSettings.ammo;
	auto& reload = g_overlayHudSettings.reload;
	auto& fire = g_overlayHudSettings.fire;
	ammo.offsetX = std::clamp(ammo.offsetX, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	ammo.offsetY = std::clamp(ammo.offsetY, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	ammo.scale = std::clamp(ammo.scale, kOverlayHudAmmoSize.minimum, kOverlayHudAmmoSize.maximum);
	ammo.side = std::clamp(ammo.side, 0, kOverlayHudSideCount - 1);
	reload.offsetX = std::clamp(reload.offsetX, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	reload.offsetY = std::clamp(reload.offsetY, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	reload.size = std::clamp(reload.size, kOverlayHudRingSize.minimum, kOverlayHudRingSize.maximum);
	fire.offsetX = std::clamp(fire.offsetX, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	fire.offsetY = std::clamp(fire.offsetY, -kOverlayHudOffsetLimit, kOverlayHudOffsetLimit);
	fire.size = std::clamp(fire.size, kOverlayHudRingSize.minimum, kOverlayHudRingSize.maximum);
	fire.side = std::clamp(fire.side, 0, kOverlayHudSideCount - 1);
	ammo.cursorColor = std::clamp(ammo.cursorColor, 0, kOverlayHudColorCount - 1);
	reload.color = std::clamp(reload.color, 0, kOverlayHudColorCount - 1);
}

bool OverlayHudSettingsLoadEnd() {
	return OverlayHudMigrateAmmoAnchor(g_overlayHudLoadPending);
}

#define AMMO g_overlayHudSettings.ammo
#define RELOAD g_overlayHudSettings.reload
#define FIRE g_overlayHudSettings.fire
static const SkeetoSettingsField kOverlayHudFields[] = {
	SkeetoField("ammo_arc_overlay", AMMO.enabled),
	SkeetoField("ammo_arc_overlay_ox", AMMO.offsetX).OnSet([] { g_overlayHudLoadPending.sawAmmoOffsetX = true; }),
	SkeetoField("ammo_arc_overlay_oy", AMMO.offsetY),
	SkeetoField("ammo_arc_overlay_scale", AMMO.scale),
	SkeetoField("reload_ring_overlay", RELOAD.enabled),
	SkeetoField("reload_ring_overlay_ox", RELOAD.offsetX),
	SkeetoField("reload_ring_overlay_oy", RELOAD.offsetY),
	SkeetoField("reload_ring_overlay_size", RELOAD.size),
	SkeetoField("ammo_arc_overlay_text", AMMO.showText),
	SkeetoField("ammo_arc_overlay_side", AMMO.side).OnSet([] { g_overlayHudLoadPending.sawAmmoSide = true; }),
	SkeetoField("reload_ring_overlay_hide_xhair", RELOAD.hideCrosshair),
	SkeetoField("ammo_arc_overlay_cursor_color", AMMO.cursorColor),
	SkeetoField("reload_ring_overlay_color", RELOAD.color),
	SkeetoField("fire_gate_overlay", FIRE.enabled),
	SkeetoField("fire_gate_overlay_ox", FIRE.offsetX),
	SkeetoField("fire_gate_overlay_oy", FIRE.offsetY),
	SkeetoField("fire_gate_overlay_size", FIRE.size),
	SkeetoField("fire_gate_overlay_side", FIRE.side),
	SkeetoField("fire_gate_overlay_reload", FIRE.showReload),
	SkeetoField("fire_gate_overlay_fire", FIRE.showFire),
};
#undef AMMO
#undef RELOAD
#undef FIRE

struct OverlayHudSettingsReg {
	OverlayHudSettingsReg() {
		SkeetoSettingsRegisterFields("overlay_hud", kOverlayHudFields, nullptr, nullptr, true);
	}
};
static OverlayHudSettingsReg g_overlayHudSettingsReg;
