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
void MainUiSetTheme(int theme);
void MainUiToggleMotion();
