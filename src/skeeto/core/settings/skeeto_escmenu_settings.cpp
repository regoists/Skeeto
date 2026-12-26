#include "settings/skeeto_escmenu_settings.h"
#include "ui_esc/skeeto_escui_editor.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

bool g_optSktCvarRemember = true;
static int s_theme = 3; // FROST
static bool s_motion = true;

int EscUiTheme() { return s_theme; }
bool EscUiMotionEnabled() { return s_motion; }
void EscUiSetTheme(int theme) { s_theme = theme; }
void EscUiToggleMotion() { s_motion = !s_motion; }

static const SkeetoSettingsField kEscMenuFields[] = {
	SkeetoAccessorField<&EscUiEnabled, &EscUiLoadEnabled>("escmenu_ui"),
	SkeetoField("escmenu_cvar_remember", g_optSktCvarRemember),
	SkeetoField("escmenu_theme", s_theme).Clamp(0, kEscUiThemeCount - 1),
	SkeetoField("escmenu_motion", s_motion),
};

struct EscMenuSettingsReg {
	EscMenuSettingsReg() {
		SkeetoSettingsRegisterFields("escmenu", kEscMenuFields);
	}
};
static EscMenuSettingsReg g_escMenuSettingsReg;
