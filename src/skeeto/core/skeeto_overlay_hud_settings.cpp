#include "skeeto_overlay_hud_settings.h"

#include <algorithm>

OverlayHudSettings g_overlayHudSettings;

void OverlayHudResetSettings() {
	g_overlayHudSettings = {};
}

bool OverlayHudLoadSetting(const char* line, OverlayHudLoadState& pending) {
	auto& ammo = g_overlayHudSettings.ammo;
	auto& reload = g_overlayHudSettings.reload;
	auto& fire = g_overlayHudSettings.fire;
	int v;
	if (sscanf(line, "ammo_arc_overlay=%d", &v) == 1) { ammo.enabled = v != 0; return true; }
	if (sscanf(line, "ammo_arc_overlay_ox=%d", &v) == 1) { ammo.offsetX = v; pending.sawAmmoOffsetX = true; return true; }
	if (sscanf(line, "ammo_arc_overlay_oy=%d", &v) == 1) { ammo.offsetY = v; return true; }
	if (sscanf(line, "ammo_arc_overlay_scale=%d", &v) == 1) { ammo.scale = v; return true; }
	if (sscanf(line, "ammo_arc_overlay_side=%d", &v) == 1) { ammo.side = v; pending.sawAmmoSide = true; return true; }
	if (sscanf(line, "ammo_arc_overlay_text=%d", &v) == 1) { ammo.showText = v != 0; return true; }
	if (sscanf(line, "ammo_arc_overlay_cursor_color=%d", &v) == 1) { ammo.cursorColor = v; return true; }

	if (sscanf(line, "reload_ring_overlay_color=%d", &v) == 1) { reload.color = v; return true; }
	if (sscanf(line, "reload_ring_overlay_hide_xhair=%d", &v) == 1) { reload.hideCrosshair = v != 0; return true; }
	if (sscanf(line, "reload_ring_overlay=%d", &v) == 1) { reload.enabled = v != 0; return true; }
	if (sscanf(line, "reload_ring_overlay_ox=%d", &v) == 1) { reload.offsetX = v; return true; }
	if (sscanf(line, "reload_ring_overlay_oy=%d", &v) == 1) { reload.offsetY = v; return true; }
	if (sscanf(line, "reload_ring_overlay_size=%d", &v) == 1) { reload.size = v; return true; }

	if (sscanf(line, "fire_gate_overlay_reload=%d", &v) == 1) { fire.showReload = v != 0; return true; }
	if (sscanf(line, "fire_gate_overlay_fire=%d", &v) == 1) { fire.showFire = v != 0; return true; }
	if (sscanf(line, "fire_gate_overlay=%d", &v) == 1) { fire.enabled = v != 0; return true; }
	if (sscanf(line, "fire_gate_overlay_ox=%d", &v) == 1) { fire.offsetX = v; return true; }
	if (sscanf(line, "fire_gate_overlay_oy=%d", &v) == 1) { fire.offsetY = v; return true; }
	if (sscanf(line, "fire_gate_overlay_size=%d", &v) == 1) { fire.size = v; return true; }
	if (sscanf(line, "fire_gate_overlay_side=%d", &v) == 1) { fire.side = v; return true; }

	return false;
}

bool OverlayHudMigrateAmmoAnchor(const OverlayHudLoadState& pending) {
	// Before four-way positioning, X stored the circle's absolute crosshair offset.
	// The new layout adds its 76px side anchor, so remove that anchor once for
	// released configs that have the old X key but no side key.
	if (pending.sawAmmoOffsetX && !pending.sawAmmoSide) {
		g_overlayHudSettings.ammo.offsetX = std::clamp(g_overlayHudSettings.ammo.offsetX, -4096, 4096);
		g_overlayHudSettings.ammo.offsetX = std::clamp(g_overlayHudSettings.ammo.offsetX - 76, -4096, 4096);
		g_overlayHudSettings.ammo.side = 3;
		return true;
	}
	return false;
}

void OverlayHudClampSettings() {
	auto& ammo = g_overlayHudSettings.ammo;
	auto& reload = g_overlayHudSettings.reload;
	auto& fire = g_overlayHudSettings.fire;
	ammo.offsetX = std::clamp(ammo.offsetX, -4096, 4096);
	ammo.offsetY = std::clamp(ammo.offsetY, -4096, 4096);
	ammo.scale = std::clamp(ammo.scale, 50, 200);
	ammo.side = std::clamp(ammo.side, 0, 3);
	reload.offsetX = std::clamp(reload.offsetX, -4096, 4096);
	reload.offsetY = std::clamp(reload.offsetY, -4096, 4096);
	reload.size = std::clamp(reload.size, 28, 180);
	fire.offsetX = std::clamp(fire.offsetX, -4096, 4096);
	fire.offsetY = std::clamp(fire.offsetY, -4096, 4096);
	fire.size = std::clamp(fire.size, 28, 180);
	fire.side = std::clamp(fire.side, 0, 3);
	ammo.cursorColor = std::clamp(ammo.cursorColor, 0, 5);
	reload.color = std::clamp(reload.color, 0, 5);
}

void OverlayHudSaveSettings(FILE* f) {
	const auto& ammo = g_overlayHudSettings.ammo;
	const auto& reload = g_overlayHudSettings.reload;
	const auto& fire = g_overlayHudSettings.fire;
	fprintf(f,
		"ammo_arc_overlay=%d\nammo_arc_overlay_ox=%d\nammo_arc_overlay_oy=%d\nammo_arc_overlay_scale=%d\n"
		"reload_ring_overlay=%d\nreload_ring_overlay_ox=%d\nreload_ring_overlay_oy=%d\nreload_ring_overlay_size=%d\n",
		ammo.enabled ? 1 : 0, ammo.offsetX, ammo.offsetY, ammo.scale,
		reload.enabled ? 1 : 0, reload.offsetX, reload.offsetY, reload.size);
	fprintf(f, "ammo_arc_overlay_text=%d\nammo_arc_overlay_side=%d\n", ammo.showText ? 1 : 0, ammo.side);
	fprintf(f, "reload_ring_overlay_hide_xhair=%d\n", reload.hideCrosshair ? 1 : 0);
	fprintf(f, "ammo_arc_overlay_cursor_color=%d\nreload_ring_overlay_color=%d\n", ammo.cursorColor, reload.color);
	fprintf(f, "fire_gate_overlay=%d\nfire_gate_overlay_ox=%d\nfire_gate_overlay_oy=%d\nfire_gate_overlay_size=%d\nfire_gate_overlay_side=%d\n",
		fire.enabled ? 1 : 0, fire.offsetX, fire.offsetY, fire.size, fire.side);
	fprintf(f, "fire_gate_overlay_reload=%d\nfire_gate_overlay_fire=%d\n",
		fire.showReload, fire.showFire);
}
