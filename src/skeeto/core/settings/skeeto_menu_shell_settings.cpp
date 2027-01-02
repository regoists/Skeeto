#include "settings/skeeto_menu_shell_settings.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "menu/shell/art/skeeto_menu_themes.h"
#include "settings/skeeto_settings_registry.h"
#include "shared/skeeto_ui_text.h"

#include <cstdio>
#include <cstring>

int g_uiLang = 0;
bool g_optSound = false;
int g_optDebugLog = 0; // 1 preserves legacy full logs, 2 is light.
bool g_optIcon = false;

int g_uiSizePct = 100;
int g_uiAlignX = 0;
int g_uiAlignY = 1;
int g_uiMenuTheme = 5; // RUSH
int g_uiMenuPosX = -1;
int g_uiMenuPosY = -1;
int g_uiBgAlpha = 90;
int g_uiBg = 0;
int g_uiText = 0;
int g_uiTitle = 0;
int g_uiFont = 20;
int g_uiOutline = 1;

bool g_menuDefaultBindDone = false;
bool g_optForceMenuBind = true;
bool g_optKbListSection = true;
bool g_optPluginPlatform = false;

void MenuShellClampStyle() {
	if (g_uiSizePct < 50) g_uiSizePct = 50;
	if (g_uiSizePct > 100) g_uiSizePct = 100;
	if (g_uiAlignX < 0) g_uiAlignX = 0;
	if (g_uiAlignX > 2) g_uiAlignX = 2;
	if (g_uiAlignY < 0) g_uiAlignY = 0;
	if (g_uiAlignY > 2) g_uiAlignY = 2;
	if (g_uiBgAlpha < 30) g_uiBgAlpha = 30;
	if (g_uiBgAlpha > 100) g_uiBgAlpha = 100;
	if (g_uiBg < 0) g_uiBg = 0;
	if (g_uiBg >= kUiBgCount) g_uiBg = kUiBgCount - 1;
	if (g_uiText < 0) g_uiText = 0;
	if (g_uiText >= kUiTextCount) g_uiText = kUiTextCount - 1;
	if (g_uiTitle < 0) g_uiTitle = 0;
	if (g_uiTitle >= kUiTitleCount) g_uiTitle = kUiTitleCount - 1;
	if (g_uiFont < 14) g_uiFont = 14;
	if (g_uiFont > 28) g_uiFont = 28;
	g_uiOutline = g_uiOutline ? 1 : 0;
}

void MenuShellClampSfxVol() {
	if (g_optSfxVol < 0) g_optSfxVol = 0;
	if (g_optSfxVol > 100) g_optSfxVol = 100;
}

static void ValidateLogMode() {
	if (g_optDebugLog < 0 || g_optDebugLog > 2) g_optDebugLog = 0;
}

static void MenuShellLanguageSave(SkeetoSettingsSnapshot& out) {
	out.Print("ui_lang=%s\n", UiSettingName(g_uiLang));
}

static void MenuShellLanguageLoad(const char* key, const char* value) {
	char language[16]{};
	if (!_stricmp(key, "ui_lang") && sscanf(value, "%15s", language) == 1) g_uiLang = UiParseSetting(language);
}

static void MenuShellSettingsReset() {
	g_uiLang = 0;
}

static const SkeetoSettingsField kMenuShellFields[] = {
	SkeetoCustomLines(&MenuShellLanguageSave),
	SkeetoField("sound", g_optSound),
	SkeetoField("debug_log", g_optDebugLog).OnSet(&ValidateLogMode),
	SkeetoField("sfx_volume", g_optSfxVol).OnSet(&MenuShellClampSfxVol),
	SkeetoField("icon", g_optIcon),
	SkeetoField("menu_default_bind", g_menuDefaultBindDone).KeepOnReset(),
	SkeetoField("menu_force_bind", g_optForceMenuBind).KeepOnReset(),
	SkeetoField("menu_size", g_uiSizePct).KeepOnReset(),
	SkeetoField("menu_align_x", g_uiAlignX).KeepOnReset(),
	SkeetoField("menu_align_y", g_uiAlignY).KeepOnReset(),
	SkeetoField("ui_menu_theme", g_uiMenuTheme).Clamp(0, skmenuart::lastTheme).KeepOnReset(),
	SkeetoField("menu_pos_x", g_uiMenuPosX).Clamp(-1, kMenuPositionUnit).KeepOnReset(),
	SkeetoField("menu_pos_y", g_uiMenuPosY).Clamp(-1, kMenuPositionUnit).KeepOnReset(),
	SkeetoField("menu_bg_alpha", g_uiBgAlpha).KeepOnReset(),
	SkeetoField("menu_bg", g_uiBg).KeepOnReset(),
	SkeetoField("menu_text", g_uiText).KeepOnReset(),
	SkeetoField("menu_title", g_uiTitle).KeepOnReset(),
	SkeetoField("menu_font", g_uiFont).KeepOnReset(),
	SkeetoField("menu_outline", g_uiOutline).Flag().KeepOnReset(),
	SkeetoField("kb_list_section", g_optKbListSection),
	SkeetoField("plugin_platform", g_optPluginPlatform),
};

static void MenuShellClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "ui_lang"); }

struct MenuShellSettingsReg {
	MenuShellSettingsReg() {
		SkeetoSettingsRegisterFields("menu_shell", kMenuShellFields, &MenuShellLanguageLoad, &MenuShellSettingsReset, false, &MenuShellClaims);
	}
};
static MenuShellSettingsReg g_menuShellSettingsReg;
