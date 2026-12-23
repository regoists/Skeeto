#include "settings/skeeto_glow_settings.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

int g_survivorGlowColor[kTeamHudCharMax] = { -1, -1, -1, -1, -1, -1, -1, -1 };
bool g_optSurvivorGlowAlways = false;
int g_survivorGlowBrightnessPct = 100;
int g_survivorGlowBlurPct = 100;
int g_glowStateColor[kGlowStateCvarCount] = { -1, -1, -1, -1, -1 };

void GlowSettingsLoadBegin() {}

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
	SkeetoField("survivor_glow_brightness_pct", g_survivorGlowBrightnessPct),
	SkeetoField("survivor_glow_blur_pct", g_survivorGlowBlurPct),
	SkeetoField("glow_infected_vomit", g_glowStateColor[kGlowInfectedVomit]).Normalize(&GlowClampColorValue),
	SkeetoField("glow_item_near", g_glowStateColor[kGlowItemNear]).Normalize(&GlowClampColorValue),
	SkeetoField("glow_survivor_vomit", g_glowStateColor[kGlowSurvivorVomit]).Normalize(&GlowClampColorValue),
	SkeetoField("glow_item_far", g_glowStateColor[kGlowItemFar]).Normalize(&GlowClampColorValue),
	SkeetoField("glow_survivor_critical", g_glowStateColor[kGlowSurvivorCritical]).Normalize(&GlowClampColorValue),
};

static void GlowSettingsReset() {
	for (int i = 0; i < kTeamHudCharMax; ++i) g_survivorGlowColor[i] = -1;
	for (int i = 0; i < kGlowStateCvarCount; ++i) g_glowStateColor[i] = -1;
	g_survivorGlowSel = 0;
	g_glowStateSel = 0;
	g_survivorGlowRenderSel = 0;
}

struct GlowSettingsReg {
	GlowSettingsReg() {
		SkeetoSettingsRegisterFields("glow", kGlowFields, nullptr, &GlowSettingsReset);
	}
};
static GlowSettingsReg g_glowSettingsReg;
