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

// Retained in shared profiles even when no quick-start action uses them.
static int g_mainUiQuickMode = 0;
static int g_mainUiQuickDifficulty = 1;
static int s_mainUiTheme = kMainUiDefaultTheme;
static bool s_mainUiMotion = true;

void MainUiConfigResetDefaults() {
	g_optMainMenuUi = false;
	g_optMainUiRememberServers = g_optMainUiServerQuery = g_optMainUiBattleArchive = false;
	g_mainUiQuickMode = 0;
	g_mainUiQuickDifficulty = 1;
	g_mainUiAccent = 0;
	g_mainUiBackdrop = 0;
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
	if (theme >= 0) MainUiSetTheme(theme);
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
void MainUiSetTheme(int theme) { s_mainUiTheme = theme; }
void MainUiToggleMotion() { s_mainUiMotion = !s_mainUiMotion; }

char* MainUiConfigBody() { return g_mainUiConfigBody; }

static MainUiConfigValues MainUiConfigValuesRead() {
	return {g_optMainMenuUi ? 1 : 0,
	        g_mainUiAccent,
	        g_mainUiBackdrop,
	        g_mainUiQuickMode,
	        g_mainUiQuickDifficulty,
	        g_optMainUiRememberServers ? 1 : 0,
	        g_optMainUiServerQuery ? 1 : 0,
	        g_optMainUiBattleArchive ? 1 : 0,
	        g_mainUiBackdropFollow ? 1 : 0,
	        g_mainUiBackdropRgb,
	        g_mainUiButtonLimit,
	        g_mainUiShowHints ? 1 : 0,
	        g_mainUiShowVersion ? 1 : 0,
	        g_mainUiShowGameName ? 1 : 0,
	        g_mainUiTextAutoScale ? 1 : 0,
	        g_mainUiShowLogo ? 1 : 0,
	        g_mainUiShowAccentLine ? 1 : 0,
	        g_mainUiShortcuts.fixed ? 1 : 0,
	        s_mainUiTheme,
	        s_mainUiMotion ? 1 : 0};
}

bool MainUiConfigCapture(char* body) { return MainUiConfigWriteProfile(body, MainUiConfigValuesRead()); }

bool MainUiConfigApply(char* body, bool startup) {
	MainUiConfigValues v{};
	if (!MainUiConfigReadProfile(body, v))
		return false;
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
	g_mainUiShowHints = v.hints != 0;
	g_mainUiShowVersion = v.version != 0;
	g_mainUiShowGameName = v.gameName != 0;
	g_mainUiShowLogo = v.logo != 0;
	g_mainUiShowAccentLine = v.accentLine != 0;
	g_mainUiTextAutoScale = v.textAutoScale != 0;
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