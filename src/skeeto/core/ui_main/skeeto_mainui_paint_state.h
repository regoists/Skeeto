#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <atomic>
#include <cstdint>

#include "ui_main/skeeto_mainui_layout_types.h"
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "ui_main/skeeto_mainui_sliders.h"

extern bool g_mainUiDraw;
extern std::atomic_bool g_mainUiInputReady;

extern int g_mainUiSw;
extern int g_mainUiSh;
extern unsigned long g_mainUiFonts[4];
extern int g_mainUiFontPx[4];
extern unsigned g_mainUiTextRevision;

extern int g_mainUiCustomPage;

extern bool g_mainUiShowHints;
extern bool g_mainUiShowVersion;
extern bool g_mainUiShowGameName;
extern bool g_mainUiShowLogo;
extern bool g_mainUiShowAccentLine;
extern bool g_mainUiTextAutoScale;

extern int g_mainUiPressed;
extern int g_mainUiFocus;
extern bool g_mainUiInputSeed;
extern bool g_mainUiHotkeySeed;

extern DWORD g_mainUiCareerReadAt;

extern unsigned int g_mainUiParent;
extern uint32_t g_mainUiIdentity;
extern DWORD g_mainUiSearchAt;
extern DWORD g_mainUiPopupAt;
extern bool g_mainUiServerHandoff;
extern bool g_mainUiMouseMode;
extern int g_mainUiVolumePage;
extern int g_mainUiSettingsPage;
extern int g_mainUiCareerPage;
extern wchar_t g_mainUiBgName[112];
extern DWORD g_mainUiBgReadAt;
extern bool g_mainUiF8;
extern bool g_mainUiF9;
extern bool g_mainUiEditorKeyDown;
extern int g_mainUiFontEpoch;
extern int g_mainUiButtonCount;
extern MainUiButton g_mainUiButtons[kMainUiHitMax];

bool MainUiActionAllowed(int action, bool keyboard);
const int* MainUiSliderValue(int action);

void MainUiMenuPaintEngine();
void MainUiMenuPollPaintKeys();
void MainUiMenuTick();
void MainUiPollInputBridge();
void MainUiMenuDiscoveryPump();
void MainUiShortcutsPumpBridge();

void MainUiSelectPanel(int panel);
