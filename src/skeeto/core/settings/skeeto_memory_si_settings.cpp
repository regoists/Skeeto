#include "settings/skeeto_memory_si_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/shared/skeeto_hud_layout.h"
#include <cstdio>
#include <cstring>

BossPresenceSettings g_bossPresence;
bool g_optSiPresenceTotal = false;
bool g_optSiPresenceSmoker = false;
bool g_optSiPresenceCommon = false;
bool g_siPresenceHudAbs = false;
int g_siPresenceHudAlign = 4;
int g_siPresenceHudOffX = 0;
int g_siPresenceHudOffY = 86;
int g_siPresenceHudFont = 18;
int g_siPresenceHudScale = 100;
int g_siPresenceHudLayoutFont = 18;

void ClampSiPresenceHud() {
	auto& boss = g_bossPresence;
	ClampHudAbsCoord(boss.absolute, &boss.x, &boss.y, -400, 600);
	HudClampFont(&boss.font);
	boss.scale = HudClampScale(boss.scale);
	if (g_siPresenceHudAlign < 0) g_siPresenceHudAlign = 0;
	if (g_siPresenceHudAlign > 5) g_siPresenceHudAlign = 5;
	ClampHudAbsCoord(g_siPresenceHudAbs, &g_siPresenceHudOffX, &g_siPresenceHudOffY, -400, 600);
	HudClampFont(&g_siPresenceHudFont);
	g_siPresenceHudScale = HudClampScale(g_siPresenceHudScale);
}

static void SiPresenceSettingsReset() {
	g_siPresenceHudLayoutFont = 18; // derived from the font after load
}

static const SkeetoSettingsField kSiPresenceFields[] = {
	SkeetoField("si_presence_hud_boss_tank", g_bossPresence.tank),
	SkeetoField("si_presence_hud_boss_witch", g_bossPresence.witch),
	SkeetoField("si_presence_hud_boss_absolute", g_bossPresence.absolute),
	SkeetoField("si_presence_hud_boss_x", g_bossPresence.x),
	SkeetoField("si_presence_hud_boss_y", g_bossPresence.y),
	SkeetoField("si_presence_hud_boss_font", g_bossPresence.font),
	SkeetoField("si_presence_hud_boss_scale", g_bossPresence.scale),
	SkeetoField("si_presence_hud_total", g_optSiPresenceTotal),
	SkeetoField("si_presence_hud_smoker", g_optSiPresenceSmoker),
	SkeetoField("si_presence_hud_common", g_optSiPresenceCommon),
	SkeetoField("si_presence_hud_abs", g_siPresenceHudAbs),
	SkeetoField("si_presence_hud_align", g_siPresenceHudAlign),
	SkeetoField("si_presence_hud_offset_x", g_siPresenceHudOffX),
	SkeetoField("si_presence_hud_offset_y", g_siPresenceHudOffY),
	SkeetoField("si_presence_hud_font", g_siPresenceHudFont),
	SkeetoField("si_presence_hud_scale", g_siPresenceHudScale),
};

struct SiPresenceSettingsReg {
	SiPresenceSettingsReg() {
		SkeetoSettingsRegisterFields("si_presence_hud", kSiPresenceFields, nullptr, &SiPresenceSettingsReset, true);
	}
};
static SiPresenceSettingsReg g_siPresenceSettingsReg;
