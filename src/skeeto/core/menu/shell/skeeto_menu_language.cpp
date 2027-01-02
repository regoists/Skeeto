#include "menu/shell/skeeto_menu_language.h"
#include "platform/skeeto_launch_options.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "shared/skeeto_ui_text.h"
#include "shared/skeeto_runtime.h"
#include "clientux/system/skeeto_bot_names.h"
#include "hud/world/skeeto_map_hud.h"
#include "bus/helpers/skeeto_cvar.h"

#include <Windows.h>

// The startup worker sets the initial preference before hooks. Paint owns
// discovery and subsequent changes. Other threads read only g_uiEnglish.
static bool g_uiAutoEnglish = false;
static bool g_uiLanguageReady = false;

void MenuShellLanguagePublish() {
	const bool english = g_uiLang == 2 || (g_uiLang == 0 && g_uiAutoEnglish);
	if (g_uiEnglish.exchange(english, std::memory_order_relaxed) != english) {
		MapHudInvalidateText();
		g_botNameMenuStatus[0] = 0;
	}
}

void UiLanguageInit(LaunchLanguage language) {
	g_uiLanguageReady = language != LaunchLanguage::Detect;
	g_uiAutoEnglish = language == LaunchLanguage::English;
	MenuShellLanguagePublish();
}

void UiLanguagePump() {
	if (g_uiLanguageReady || !g_run.load(std::memory_order_relaxed)) return;
	static DWORD nextAttempt = 0;
	static unsigned attempts = 0;
	const DWORD now = GetTickCount();
	if (attempts && (LONG)(now - nextAttempt) < 0) return;
	nextAttempt = now + 500;
	char language[32]{};
	const bool found = g_cvar && CvarReadNativeText(CvarFind("cl_language"), language, sizeof(language))
		&& language[0];
	if (found || ++attempts >= 20) {
		g_uiAutoEnglish = found && UiResolveEnglish(0, language);
		g_uiLanguageReady = true;
		MenuShellLanguagePublish();
	}
}
