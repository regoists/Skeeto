#include "settings/skeeto_glow_settings.h"
#include "settings/skeeto_settings_registry.h"

int g_survivorGlowColor[kTeamHudCharMax] = { -1, -1, -1, -1, -1, -1, -1, -1 };
bool g_optSurvivorGlowAlways = false;
int g_survivorGlowBrightnessPct = 100;
int g_survivorGlowBlurPct = 100;
int g_glowStateColor[kGlowStateCvarCount] = { -1, -1, -1, -1, -1 };
// Ephemeral selections share the settings reset, but are never serialized.
int g_survivorGlowSel = 0;
int g_survivorGlowRenderSel = 0; // brightness, blur, then the state-color rows

static int GlowClampColorValue(int v) {
	return (v >= -1 && v <= 0xFFFFFF) ? v : -1;
}

static const SkeetoSettingsField kGlowFields[] = {
	SkeetoField("survivor_glow_nick", g_survivorGlowColor[0]).Normalize(&GlowClampColorValue),
	SkeetoField("survivor_glow_rochelle", g_survivorGlowColor[1]).Normalize(&GlowClampColorValue),
	SkeetoField("survivor_glow_coach", g_survivorGlowColor[2]).Normalize(&GlowClampColorValue),
	SkeetoField("survivor_glow_ellis", g_survivorGlowColor[3]).Normalize(&GlowClampColorValue),
	SkeetoField("survivor_glow_bill", g_survivorGlowColor[4]).Normalize(&GlowClampColorValue),
	SkeetoField("survivor_glow_zoey", g_survivorGlowColor[5]).Normalize(&GlowClampColorValue),
	SkeetoField("survivor_glow_francis", g_survivorGlowColor[6]).Normalize(&GlowClampColorValue),
	SkeetoField("survivor_glow_louis", g_survivorGlowColor[7]).Normalize(&GlowClampColorValue),
	SkeetoField("survivor_glow_always", g_optSurvivorGlowAlways),
	SkeetoField("survivor_glow_brightness_pct", g_survivorGlowBrightnessPct).Clamp(50, 200),
	SkeetoField("survivor_glow_blur_pct", g_survivorGlowBlurPct).Clamp(50, 200),
	SkeetoField("glow_infected_vomit", g_glowStateColor[kGlowInfectedVomit]).Normalize(&GlowClampColorValue),
	SkeetoField("glow_item_near", g_glowStateColor[kGlowItemNear]).Normalize(&GlowClampColorValue),
	SkeetoField("glow_survivor_vomit", g_glowStateColor[kGlowSurvivorVomit]).Normalize(&GlowClampColorValue),
	SkeetoField("glow_item_far", g_glowStateColor[kGlowItemFar]).Normalize(&GlowClampColorValue),
	SkeetoField("glow_survivor_critical", g_glowStateColor[kGlowSurvivorCritical]).Normalize(&GlowClampColorValue),
};

static void GlowResetSelection() {
	g_survivorGlowSel = 0;
	g_survivorGlowRenderSel = 0;
}

struct GlowSettingsReg {
	GlowSettingsReg() {
		SkeetoSettingsRegisterFields("glow", kGlowFields, nullptr, &GlowResetSelection);
	}
};
static GlowSettingsReg g_glowSettingsReg;
