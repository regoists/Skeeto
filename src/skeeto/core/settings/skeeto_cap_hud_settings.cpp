#include "settings/skeeto_cap_hud_settings.h"
#include "bus/skeeto_host.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_settings_registry.h"
#include "view/skeeto_xhair_palette.h"

#include <cstdio>

CapHudSettings g_capHudSettings;
static bool g_capHudLoadHadLayoutFont = false;

void CapHudResetPos() {
	const CapHudSettings defaults;
	auto& s = g_capHudSettings;
	s.align = defaults.align;
	s.absolute = defaults.absolute;
	s.offsetX = defaults.offsetX;
	s.offsetY = defaults.offsetY;
}

void CapHudSettingsLoadBegin() {
	g_capHudLoadHadLayoutFont = false;
}

void ClampCapHud() {
	auto& s = g_capHudSettings;
	ClampHud6(&s.align, &s.offsetX, &s.offsetY, &s.font, s.absolute);
}

void CapHudFinishSettings(bool hadLayoutFont) {
	auto& s = g_capHudSettings;
	ClampCapHud();
	for (int& color : s.colors)
		if (color < 0 || color > kXhairColorCount) color = 0;
	s.scale = HudClampScale(s.scale);
	if (!hadLayoutFont) s.layoutFont = s.font;
	HudClampFont(&s.layoutFont);
}

void CapHudSettingsLoadEnd() {
	CapHudFinishSettings(g_capHudLoadHadLayoutFont);
}

static const SkeetoSettingsField kCapHudFields[] = {
	SkeetoField("caphud", g_capHudSettings.enabled),
	SkeetoField("caphud_abs", g_capHudSettings.absolute),
	SkeetoField("caphud_align", g_capHudSettings.align),
	SkeetoField("caphud_offset_x", g_capHudSettings.offsetX),
	SkeetoField("caphud_offset_y", g_capHudSettings.offsetY),
	SkeetoField("caphud_font", g_capHudSettings.font),
	SkeetoField("caphud_color_hunter", g_capHudSettings.colors[0]),
	SkeetoField("caphud_color_jockey", g_capHudSettings.colors[1]),
	SkeetoField("caphud_color_smoker", g_capHudSettings.colors[2]),
	SkeetoField("caphud_color_charger", g_capHudSettings.colors[3]),
	SkeetoField("caphud_scale", g_capHudSettings.scale),
	SkeetoField("caphud_layout_font", g_capHudSettings.layoutFont).OnSet([] { g_capHudLoadHadLayoutFont = true; }),
};

struct CapHudSettingsReg {
	CapHudSettingsReg() {
		SkeetoSettingsRegisterFields("cap_hud", kCapHudFields, nullptr, nullptr, true);
	}
};
static CapHudSettingsReg g_capHudSettingsReg;
