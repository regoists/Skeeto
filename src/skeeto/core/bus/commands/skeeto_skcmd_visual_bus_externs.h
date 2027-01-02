#pragma once
#include <Windows.h>
#include <cstdint>
#include "clientux/system/skeeto_spotlight.h"

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void Log(const char* fmt, ...);
void MenuReturnReset();
bool PluginMenuRefresh();

extern int g_teamWorldNamesColor;
extern int g_teamWorldNamesSize;
#include "menu/shell/skeeto_menu_navigate.h"

void SurvivorGlowConfigChanged();
void SpotlightVisionSetEnabled(bool on, bool user);
