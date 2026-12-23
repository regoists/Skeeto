#pragma once
#include <Windows.h>
#include <cstdint>
#include "clientux/system/skeeto_spotlight.h"

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void Log(const char* fmt, ...);
void SaveSettings();
void MenuMarkDirty();
void MenuToggle();
void MenuReturnReset();
void MenuMarkDirty();
bool PluginMenuRefresh();

extern bool g_optPluginPlatform;
extern bool g_optClientBotNames;
extern int g_teamWorldNamesColor;
extern int g_teamWorldNamesSize;
extern bool g_menuVisible;
#include "menu/shell/skeeto_menu_navigate.h"
extern int g_menuPage;
extern int g_menuSub;

void SurvivorGlowConfigChanged();
void SpotlightVisionSetEnabled(bool on, bool user);
