#include "ui_main/skeeto_mainui_config.h"
#include "ui_main/skeeto_mainui_preferences.h"

#include "ui_main/skeeto_mainui_paint_state.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "ui_main/skeeto_mainui_layout.h"
#include "ui_main/skeeto_mainui_services.h"
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "shared/skeeto_runtime.h"

#include <cstring>

static char g_mainUiConfigBody[kMainUiProfileBytes]{};
static bool g_mainUiConfigDirty = false;
static DWORD g_mainUiConfigSaveAt = 0;

bool g_optMainMenuUi = false;
bool g_optMainUiRememberServers = false;
bool g_optMainUiServerQuery = false;
bool g_optMainUiBattleArchive = false;
int g_mainUiAccent = 0;
int g_mainUiBackdrop = 0; // 0 is text-only, 100 is the original panel opacity.
int g_mainUiBackdropRgb = 0;
bool g_mainUiBackdropFollow = false;
int g_mainUiButtonLimit = 256;
bool g_mainUiShowHints = MainUiConfigValues{}.hints != 0;
bool g_mainUiShowVersion = MainUiConfigValues{}.version != 0;
bool g_mainUiShowGameName = MainUiConfigValues{}.gameName != 0;
bool g_mainUiTextAutoScale = MainUiConfigValues{}.textAutoScale != 0;
bool g_mainUiShowLogo = MainUiConfigValues{}.logo != 0;
bool g_mainUiShowAccentLine = MainUiConfigValues{}.accentLine != 0;

// Retained in shared profiles even when no quick-start action uses them.
static int g_mainUiQuickMode = 0;
static int g_mainUiQuickDifficulty = 1;
static int s_mainUiTheme = kMainUiDefaultTheme;
static bool s_mainUiMotion = true;

// One binding per display option for clicks, startup defaults, import and export.
// Painting only reads the live flags. No lookup is needed while drawing a slot.
struct MainUiDisplayOption {
	MainUiDisplayAction action;
	bool* live;
	int MainUiConfigValues::*profile;
};
static constexpr MainUiDisplayOption kDisplayOptions[] = {
	{kMainUiHintsAction, &g_mainUiShowHints, &MainUiConfigValues::hints},
	{kMainUiVersionAction, &g_mainUiShowVersion, &MainUiConfigValues::version},
	{kMainUiGameNameAction, &g_mainUiShowGameName, &MainUiConfigValues::gameName},
	{kMainUiTextScaleAction, &g_mainUiTextAutoScale, &MainUiConfigValues::textAutoScale},
	{kMainUiLogoAction, &g_mainUiShowLogo, &MainUiConfigValues::logo},
	{kMainUiAccentLineAction, &g_mainUiShowAccentLine, &MainUiConfigValues::accentLine},
};

bool MainUiToggleDisplayOption(int action) {
	for (const auto& option : kDisplayOptions) {
		if (option.action != action) continue;
		*option.live = !*option.live;
		MainUiSettingsChanged();
		return true;
	}
	return false;
}

static void MainUiApplyPreferences(const MainUiConfigValues& v) {
	g_mainUiBackdropFollow = v.backdropFollow != 0;
	g_mainUiBackdropRgb = v.backdropRgb;
	g_mainUiAccent = v.accent;
	s_mainUiTheme = v.theme;
	s_mainUiMotion = v.motion != 0;
	g_mainUiBackdrop = v.backdrop;
	g_mainUiQuickMode = v.mode;
	g_mainUiQuickDifficulty = v.difficulty;
	g_optMainUiRememberServers = v.recent != 0;
	g_optMainUiServerQuery = v.query != 0;
	g_optMainUiBattleArchive = v.battles != 0;
	g_mainUiButtonLimit = v.limit;
	for (const auto& option : kDisplayOptions)
		*option.live = v.*option.profile != 0;
}

void MainUiConfigResetDefaults() {
	MainUiConfigValues defaults{};
	defaults.difficulty = 1;
	g_optMainMenuUi = false;
	MainUiApplyPreferences(defaults);
	MainUiLayoutReset();
}

void MainUiRememberHomePreference(bool enabled) {
	g_optMainMenuUi = enabled;
	RuntimeEvent("MainUI", enabled ? "setting=enabled" : "setting=disabled");
}

void MainUiSelectAccent(int accent) {
	g_mainUiAccent = accent;
	MainUiSettingsChanged();
}

void MainUiSelectBackdropColor(int rgb) {
	if (g_mainUiBackdropRgb != rgb) {
		g_mainUiBackdropRgb = rgb;
		// The fitted caption is cached by address and reuses its buffer.
		++g_mainUiTextRevision;
	}
	MainUiSettingsChanged();
}

void MainUiAdjustBackdropOpacity(int percent) {
	if (g_mainUiBackdrop == percent) return;
	g_mainUiBackdrop = percent;
	MainUiSettingsChanged();
}

void MainUiToggleBackdropFollow() {
	g_mainUiBackdropFollow = !g_mainUiBackdropFollow;
	MainUiSettingsChanged();
}

void MainUiApplyEditorAppearance(int theme, bool resetBackdrop) {
	// The editor schedules one save after committing its layout and exiting.
	if (theme >= 0) s_mainUiTheme = theme;
	if (resetBackdrop) g_mainUiBackdrop = 0;
}

int MainUiNextButtonLimit() {
	const int next = g_mainUiButtonLimit == 256 ? 512 : 256;
	return g_mainUiAppliedLayout.count <= next ? next : 0;
}

void MainUiToggleButtonLimit() {
	const int next = MainUiNextButtonLimit();
	if (!next) return;
	g_mainUiButtonLimit = next;
	MainUiSettingsChanged();
}

void MainUiToggleServerHistory() {
	g_optMainUiRememberServers = !g_optMainUiRememberServers;
	MainUiSettingsChanged();
}

void MainUiToggleBattleArchive() {
	g_optMainUiBattleArchive = !g_optMainUiBattleArchive;
	MainUiSettingsChanged();
}

void MainUiToggleServerQuery() {
	g_optMainUiServerQuery = !g_optMainUiServerQuery;
	MainUiSettingsChanged();
}

int MainUiTheme() { return s_mainUiTheme; }
bool MainUiMotionEnabled() { return s_mainUiMotion; }

void MainUiSelectTheme(int theme) {
	s_mainUiTheme = theme;
	MainUiSettingsChanged();
}

void MainUiToggleMotion() {
	s_mainUiMotion = !s_mainUiMotion;
	MainUiSettingsChanged();
}

char* MainUiConfigBody() { return g_mainUiConfigBody; }

bool MainUiConfigCapture(char* body) {
	MainUiConfigValues v{};
	v.enabled = g_optMainMenuUi;
	v.accent = g_mainUiAccent;
	v.backdrop = g_mainUiBackdrop;
	v.mode = g_mainUiQuickMode;
	v.difficulty = g_mainUiQuickDifficulty;
	v.recent = g_optMainUiRememberServers;
	v.query = g_optMainUiServerQuery;
	v.battles = g_optMainUiBattleArchive;
	v.backdropFollow = g_mainUiBackdropFollow;
	v.backdropRgb = g_mainUiBackdropRgb;
	v.limit = g_mainUiButtonLimit;
	for (const auto& option : kDisplayOptions)
		v.*option.profile = *option.live;
	v.fixedShortcuts = g_mainUiShortcuts.fixed;
	v.theme = s_mainUiTheme;
	v.motion = s_mainUiMotion;
	return MainUiConfigWriteProfile(body, v);
}

bool MainUiConfigApply(char* body, bool startup) {
	MainUiConfigValues v{};
	if (!MainUiConfigReadProfile(body, v))
		return false;
	MainUiApplyPreferences(v);
	g_mainUiShortcuts.capture = -1;
	g_mainUiShortcuts.seedHotkeys = true;
	if (startup) {
		g_optMainMenuUi = v.enabled != 0;
		g_mainUiShortcuts.fixed = v.fixedShortcuts != 0;
	} else {
		g_mainUiFlyout = -1;
		g_mainUiPanel = 0;
		g_mainUiPressed = -1;
		g_mainUiFocus = 208;
		g_mainUiInputSeed = true;
		MainUiSettingsChanged();
	}
	++g_mainUiTextRevision;
	return true;
}

void MainUiSettingsChanged() {
	g_mainUiConfigDirty = true;
	g_mainUiConfigSaveAt = GetTickCount() + 400u;
}

void MainUiConfigRequestImmediateSave() {
	if (!g_mainUiConfigDirty)
		return;
	g_mainUiConfigSaveAt = GetTickCount();
	MainUiConfigPersistPump();
}

void MainUiConfigStartupLoad() {
	char* body = g_mainUiConfigBody;
	const int status = MainUiServicesReadCurrent(body, kMainUiProfileBytes);
	if (status < 0 || (status > 0 && !MainUiConfigApply(body, true))) {
		g_mainUiNotice = 5;
		MainUiServicesMarkCurrentInvalid();
	}
}

void MainUiConfigPersistPump() {
	if (!g_mainUiConfigDirty || (LONG)(GetTickCount() - g_mainUiConfigSaveAt) < 0)
		return;
	char* body = g_mainUiConfigBody;
	if (MainUiConfigCapture(body) && MainUiServicesSaveCurrent(body))
		g_mainUiConfigDirty = false;
	else
		g_mainUiConfigSaveAt = GetTickCount() + 200u;
}