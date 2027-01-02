#include "settings/skeeto_elim_hud_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include "hud/shared/skeeto_status_fonts.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "shared/skeeto_bounded_step.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_ui_text.h"

#include <algorithm>

static ElimHudSettings elimHud{};
const ElimHudSettings& g_elimHud = elimHud;

bool g_optSpeed = false;
bool g_optTimer = false;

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

static void ElimApplyPreset(bool compact) {
	elimHud.compact = compact ? 1 : 0;
	elimHud.show = elimHud.compact ? kElimShowCompact : kElimShowAll;
}

void ClampElimHudPosition() {
	ClampHudAbsCoord(elimHud.absolute, &elimHud.x, &elimHud.y, 0, 600);
}

static void ClampElimHud() {
	elimHud.mode = std::clamp(elimHud.mode, 0, 3);
	elimHud.align = std::clamp(elimHud.align, 0, 3);
	ClampElimHudPosition();
	HudClampFont(&elimHud.font);
	elimHud.language = UiNormalizeHudLanguage(elimHud.language);
	elimHud.show &= kElimShowAll;
	if (elimHud.show == kElimShowCompact) elimHud.compact = 1;
	else if (elimHud.show == kElimShowAll) elimHud.compact = 0;
	elimHud.numberStyle = std::clamp(elimHud.numberStyle, 0, 2);
	elimHud.tankMode = std::clamp(elimHud.tankMode, 0, 1);
}

void ElimNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&elimHud.absolute, &elimHud.x, &elimHud.y, elimHud.align, dx, dy);
}

void ElimHudPlace(int sw, int sh, int width, int height, int& x, int& y) {
	HudFinalizePos(&elimHud.absolute, &elimHud.x, &elimHud.y, elimHud.align, sw, sh, width, height, &x, &y);
}

void ElimHudToggleLine(int line) {
	if (line < 0 || line >= kElimLineCount) return;
	elimHud.show ^= 1 << line;
	ClampElimHud();
}

static void ElimHudMarkFontDirty() {
	HudStatusInvalidateFont();
	ClientDmgNumInvalidateFonts();
}

static int NextChoice(int value, int last, int direction) {
	const int next = value + direction;
	return next > last ? 0 : next < 0 ? last : next;
}

void ElimHudApplyEdit(ElimHudEdit edit, int direction) {
	switch (edit) {
	case ElimHudEdit::Toggle:
		elimHud.enabled = !elimHud.enabled;
		ElimPersistOnHudToggle(elimHud.enabled, elimHud.mode);
		AttackClearUnusedTrackers();
		break;
	case ElimHudEdit::Mode: {
		// UI order differs from the values persisted in the settings file.
		constexpr int modes[] = {0, 2, 1, 3};
		constexpr int last = static_cast<int>(_countof(modes)) - 1;
		int index = 0;
		const int previous = elimHud.mode;
		while (index < last && modes[index] != previous) ++index;
		elimHud.mode = modes[NextChoice(index, last, direction)];
		ElimPersistOnModeChange(previous, elimHud.mode, elimHud.enabled);
		break;
	}
	case ElimHudEdit::Language:
		elimHud.language = NextChoice(elimHud.language, 2, direction);
		ElimHudMarkFontDirty();
		break;
	case ElimHudEdit::Preset:
		ElimApplyPreset(elimHud.show == kElimShowAll);
		break;
	case ElimHudEdit::Texture:
		elimHud.texture = !elimHud.texture;
		break;
	case ElimHudEdit::TankMode:
		elimHud.tankMode = elimHud.tankMode == 0 ? 1 : 0;
		break;
	case ElimHudEdit::NumberStyle:
		elimHud.numberStyle = NextChoice(elimHud.numberStyle, 2, direction);
		break;
	case ElimHudEdit::Font:
		elimHud.font = ClampAdd(elimHud.font, direction * kHudFontStep, kHudFontMin, kHudFontMax);
		ClampElimHud();
		ElimHudMarkFontDirty();
		return;
	case ElimHudEdit::Scale:
		elimHud.scale = HudClampScale(ClampAdd(elimHud.scale, direction * kHudScaleStep, kHudScaleMin, kHudScaleMax));
		return;
	}
	ClampElimHud();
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
	constexpr int kElimShowLegacyFull = 31;
	if (!g_elimHudHadShow) {
		ElimApplyPreset(elimHud.compact != 0);
		if (elimHud.font == 28) elimHud.font = 22;
	} else if (elimHud.show == kElimShowLegacyFull) {
		elimHud.show = kElimShowAll;
	}
	ClampElimHud();
	ClampSpeedHud();
	ClampTimerHud();
	elimHud.scale = HudClampScale(elimHud.scale);
	g_speedScale = HudClampScale(g_speedScale);
	g_timerScale = HudClampScale(g_timerScale);
	if (!g_elimHudSawLayoutFont) elimHud.layoutFont = elimHud.font;
	if (!g_speedHudSawLayoutFont) g_speedLayoutFont = g_speedFont;
	if (!g_timerHudSawLayoutFont) g_timerLayoutFont = g_timerFont;
	HudClampFont(&elimHud.layoutFont);
	HudClampFont(&g_speedLayoutFont);
	HudClampFont(&g_timerLayoutFont);
}

static const SkeetoSettingsField kElimHudFields[] = {
	SkeetoField("elim", elimHud.enabled).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_mode", elimHud.mode).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_align", elimHud.align).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_abs", elimHud.absolute),
	SkeetoField("elim_offset_x", elimHud.x).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_offset_y", elimHud.y).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_font", elimHud.font).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_lang", elimHud.language).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_compact", elimHud.compact).OnSet([] { g_elimHudHadKeys = true; }),
	SkeetoField("elim_show", elimHud.show).OnSet([] { g_elimHudHadKeys = true; g_elimHudHadShow = true; }),
	SkeetoField("elim_num_style", elimHud.numberStyle),
	SkeetoField("elim_tank_mode", elimHud.tankMode),
	SkeetoField("elim_scale", elimHud.scale),
	SkeetoField("elim_layout_font", elimHud.layoutFont).OnSet([] { g_elimHudSawLayoutFont = true; }),
	SkeetoField("elim_texture", elimHud.texture),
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
