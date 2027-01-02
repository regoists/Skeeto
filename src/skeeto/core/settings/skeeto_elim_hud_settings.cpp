#include "settings/skeeto_elim_hud_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_ui_text.h"

#include <cstdio>
#include <cstring>

bool g_optElim = false;
bool g_optSpeed = false;
bool g_optTimer = false;

bool g_elimTexture = false;
int g_elimMode = 0;
int g_elimAlign = 0;
bool g_elimAbs = false;
int g_elimOffX = 16;
int g_elimOffY = 16;
int g_elimFont = 22;
int g_elimScale = 100;
int g_elimLayoutFont = 22;
int g_elimLang = 2;
int g_elimCompact = 0;
int g_elimShow = kElimShowAll;
int g_elimNumStyle = 0;
int g_elimTankMode = 0;

int g_speedAlign = 5;
bool g_speedAbs = false;
int g_speedOffX = 0;
int g_speedOffY = 48;
int g_speedFont = 36;
int g_speedScale = 100;
bool g_speedTexture = false;
int g_speedLayoutFont = 36;

int g_timerAlign = 4;
bool g_timerAbs = false;
int g_timerOffX = 0;
int g_timerOffY = 10;
int g_timerFont = 28;
int g_timerScale = 100;
bool g_timerTexture = false;
int g_timerLayoutFont = 28;

static bool g_elimHudHadKeys = false;
static bool g_elimHudHadShow = false;
static bool g_elimHudSawLayoutFont = false;
static bool g_speedHudSawLayoutFont = false;
static bool g_timerHudSawLayoutFont = false;

void ElimApplyPreset(bool compact) {
	g_elimCompact = compact ? 1 : 0;
	g_elimShow = g_elimCompact ? kElimShowCompact : kElimShowAll;
}

void ClampElimHud() {
	if (g_elimMode < 0) g_elimMode = 0;
	if (g_elimMode > 3) g_elimMode = 3;
	if (g_elimAlign < 0) g_elimAlign = 0;
	if (g_elimAlign > 3) g_elimAlign = 3;
	ClampHudAbsCoord(g_elimAbs, &g_elimOffX, &g_elimOffY, 0, 600);
	if (g_elimFont < kElimFontMin) g_elimFont = kElimFontMin;
	if (g_elimFont > kElimFontMax) g_elimFont = kElimFontMax;
	g_elimLang = UiNormalizeHudLanguage(g_elimLang);
	g_elimShow &= kElimShowAll;
	if (g_elimShow == kElimShowCompact) g_elimCompact = 1;
	else if (g_elimShow == kElimShowAll) g_elimCompact = 0;
	if (g_elimNumStyle < 0) g_elimNumStyle = 0;
	if (g_elimNumStyle > 2) g_elimNumStyle = 2;
	if (g_elimTankMode < 0) g_elimTankMode = 0;
	if (g_elimTankMode > 1) g_elimTankMode = 1;
}

void ClampSpeedHud() {
	ClampHud6(&g_speedAlign, &g_speedOffX, &g_speedOffY, &g_speedFont, g_speedAbs);
}

void ClampTimerHud() {
	ClampHud6(&g_timerAlign, &g_timerOffX, &g_timerOffY, &g_timerFont, g_timerAbs);
}

void ElimHudSettingsLoadBegin() {
	g_elimHudHadKeys = false;
	g_elimHudHadShow = false;
	g_elimHudSawLayoutFont = false;
	g_speedHudSawLayoutFont = false;
	g_timerHudSawLayoutFont = false;
}

bool ElimHudSettingsNeedsSaveRewrite() {
	return !g_elimHudHadKeys || !g_elimHudHadShow;
}

void ElimHudSettingsLoadEnd() {
	if (!g_elimHudHadShow) {
		ElimApplyPreset(g_elimCompact != 0);
		if (g_elimFont == 28) g_elimFont = 22;
	} else if (g_elimShow == kElimShowLegacyFull) {
		g_elimShow = kElimShowAll;
	}
	ClampElimHud();
	ClampSpeedHud();
	ClampTimerHud();
	g_elimScale = HudClampScale(g_elimScale);
	g_speedScale = HudClampScale(g_speedScale);
	g_timerScale = HudClampScale(g_timerScale);
	if (!g_elimHudSawLayoutFont) g_elimLayoutFont = g_elimFont;
	if (!g_speedHudSawLayoutFont) g_speedLayoutFont = g_speedFont;
	if (!g_timerHudSawLayoutFont) g_timerLayoutFont = g_timerFont;
	HudClampFont(&g_elimLayoutFont);
	HudClampFont(&g_speedLayoutFont);
	HudClampFont(&g_timerLayoutFont);
}

static const SkeetoSettingsField kElimHudFields[] = {
	SkeetoField("elim", g_optElim).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_mode", g_elimMode).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_align", g_elimAlign).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_abs", g_elimAbs),
	SkeetoField("elim_offset_x", g_elimOffX).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_offset_y", g_elimOffY).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_font", g_elimFont).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_lang", g_elimLang).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_compact", g_elimCompact).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_show", g_elimShow).OnSet([] { g_elimHudHadKeys = true; g_elimHudHadShow = true; }),
	SkeetoField("elim_num_style", g_elimNumStyle),
	SkeetoField("elim_tank_mode", g_elimTankMode),
	SkeetoField("elim_scale", g_elimScale),
	SkeetoField("elim_layout_font", g_elimLayoutFont).OnSet([] { g_elimHudSawLayoutFont = true; }),
	SkeetoField("elim_texture", g_elimTexture),
	SkeetoField("speed", g_optSpeed),
	SkeetoField("speed_align", g_speedAlign),
	SkeetoField("speed_abs", g_speedAbs),
	SkeetoField("speed_offset_x", g_speedOffX),
	SkeetoField("speed_offset_y", g_speedOffY),
	SkeetoField("speed_font", g_speedFont),
	SkeetoField("speed_scale", g_speedScale),
	SkeetoField("speed_layout_font", g_speedLayoutFont).OnSet([] { g_speedHudSawLayoutFont = true; }),
	SkeetoField("speed_texture", g_speedTexture),
	SkeetoField("timer", g_optTimer),
	SkeetoField("timer_align", g_timerAlign),
	SkeetoField("timer_abs", g_timerAbs),
	SkeetoField("timer_offset_x", g_timerOffX),
	SkeetoField("timer_offset_y", g_timerOffY),
	SkeetoField("timer_font", g_timerFont),
	SkeetoField("timer_scale", g_timerScale),
	SkeetoField("timer_layout_font", g_timerLayoutFont).OnSet([] { g_timerHudSawLayoutFont = true; }),
	SkeetoField("timer_texture", g_timerTexture),
};

struct ElimHudSettingsReg {
	ElimHudSettingsReg() {
		SkeetoSettingsRegisterFields("elim_speed_timer_hud", kElimHudFields);
	}
};
static ElimHudSettingsReg g_elimHudSettingsReg;
