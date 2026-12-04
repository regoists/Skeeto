#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <atomic>
#include <cstdint>

#include "ui_main/skeeto_mainui_shortcuts.h"

extern bool g_mainUiDraw;
extern std::atomic_bool g_mainUiInputReady;

extern bool g_optMainUiRememberServers;
extern bool g_optMainUiServerQuery;
extern bool g_optMainUiBattleArchive;

extern int g_mainUiAccent;

extern int g_mainUiSw;
extern int g_mainUiSh;
extern unsigned long g_mainUiFonts[4];
extern int g_mainUiFontPx[4];
extern unsigned g_mainUiTextRevision;

extern int g_mainUiCustomPage;

extern int g_mainUiButtonLimit;
extern int g_mainUiQuickMode;
extern int g_mainUiQuickDifficulty;
extern bool g_mainUiBackdropFollow;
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

void MainUiSelectPanel(int panel);