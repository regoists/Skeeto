#include "settings/skeeto_menu_shell_settings.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "menu/shell/skeeto_menu_binding.h"
#include "menu/shell/skeeto_menu_style.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "menu/shell/art/skeeto_menu_themes.h"
#include "settings/skeeto_settings_registry.h"
#include "shared/skeeto_ui_text.h"

#include <cstdio>
#include <cstring>

int g_uiLang = 0;
int g_optDebugLog = 0; // 1 preserves legacy full logs, 2 is light.

MenuStyle g_menuStyle{};

bool g_optKbListSection = true;
bool g_optPluginPlatform = false;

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
	SkeetoField("debug_log", g_optDebugLog).Normalize([](int mode) { return mode >= 0 && mode <= 2 ? mode : 0; }),
	SkeetoField("sfx_volume", g_optSfxVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("icon", g_optIcon),
	SkeetoField("menu_default_bind", g_menuBinding.defaultDone).KeepOnReset(),
	SkeetoField("menu_force_bind", g_menuBinding.force).KeepOnReset(),
	SkeetoField("menu_size", g_menuStyle.sizePct).Clamp(kMenuMinSizePct, 100).KeepOnReset(),
	SkeetoField("menu_align_x", g_menuStyle.alignX).Clamp(0, 2).KeepOnReset(),
	SkeetoField("menu_align_y", g_menuStyle.alignY).Clamp(0, 2).KeepOnReset(),
	SkeetoField("ui_menu_theme", g_menuStyle.theme).Clamp(0, skmenuart::lastTheme).KeepOnReset(),
	SkeetoField("menu_pos_x", g_menuStyle.posX).Clamp(-1, kMenuPositionUnit).KeepOnReset(),
	SkeetoField("menu_pos_y", g_menuStyle.posY).Clamp(-1, kMenuPositionUnit).KeepOnReset(),
	SkeetoField("menu_bg_alpha", g_menuStyle.bgAlpha).Clamp(kMenuMinAlphaPct, 100).KeepOnReset(),
	SkeetoField("menu_bg", g_menuStyle.background).Clamp(0, kUiBgCount - 1).KeepOnReset(),
	SkeetoField("menu_text", g_menuStyle.text).Clamp(0, kUiTextCount - 1).KeepOnReset(),
	SkeetoField("menu_title", g_menuStyle.title).Clamp(0, kUiTitleCount - 1).KeepOnReset(),
	SkeetoField("menu_font", g_menuStyle.font).Clamp(kMenuMinFont, kMenuMaxFont).KeepOnReset(),
	SkeetoField("menu_outline", g_menuStyle.outline).Flag().KeepOnReset(),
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
