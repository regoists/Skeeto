#pragma once

// Homepage preferences belong to current.hud. Startup applies local policy
// before hooks run. Imported layouts never override the local enable flag.
extern bool g_optMainMenuUi;
extern bool g_optMainUiRememberServers;
extern bool g_optMainUiServerQuery;
extern bool g_optMainUiBattleArchive;
extern int g_mainUiAccent;
extern int g_mainUiBackdrop;
extern int g_mainUiBackdropRgb;
extern bool g_mainUiBackdropFollow;
extern int g_mainUiButtonLimit;

// Display flags are read by Paint and changed by profile loads or display actions.
extern bool g_mainUiShowHints;
extern bool g_mainUiShowVersion;
extern bool g_mainUiShowGameName;
extern bool g_mainUiShowLogo;
extern bool g_mainUiShowAccentLine;
extern bool g_mainUiTextAutoScale;

enum MainUiDisplayAction : int {
	kMainUiHintsAction = 530,
	kMainUiVersionAction = 531,
	kMainUiGameNameAction = 532,
	kMainUiTextScaleAction = 580,
	kMainUiLogoAction = 581,
	kMainUiAccentLineAction = 582,
};
bool MainUiToggleDisplayOption(int action);

void MainUiRememberHomePreference(bool enabled);
void MainUiSelectAccent(int accent);
void MainUiSelectBackdropColor(int rgb);
void MainUiAdjustBackdropOpacity(int percent);
void MainUiToggleBackdropFollow();
void MainUiApplyEditorAppearance(int theme, bool resetBackdrop);
int MainUiNextButtonLimit(); // Zero if shrinking would discard existing slots.
void MainUiToggleButtonLimit();
void MainUiToggleServerHistory();
void MainUiToggleServerQuery();
void MainUiToggleBattleArchive();
void MainUiSettingsChanged();

int MainUiTheme();
bool MainUiMotionEnabled();
void MainUiSelectTheme(int theme);
void MainUiToggleMotion();
