#include "settings/skeeto_escmenu_settings.h"
#include "ui_esc/skeeto_escui_editor.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

bool g_optSktCvarRemember = true;

static const SkeetoSettingsField kEscMenuFields[] = {
	SkeetoAccessorField<&EscUiEnabled, &EscUiLoadEnabled>("escmenu_ui"),
	SkeetoField("escmenu_cvar_remember", g_optSktCvarRemember),
};

struct EscMenuSettingsReg {
	EscMenuSettingsReg() {
		SkeetoSettingsRegisterFields("escmenu", kEscMenuFields);
	}
};
static EscMenuSettingsReg g_escMenuSettingsReg;
