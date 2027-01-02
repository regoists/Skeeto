#pragma once
#include <Windows.h>
#include <cstdint>
#include "clientux/system/skeeto_spotlight.h"

void MenuReturnReset();
bool PluginMenuRefresh();

extern int g_teamWorldNamesColor;
extern int g_teamWorldNamesSize;
#include "menu/shell/skeeto_menu_navigate.h"

void SurvivorGlowConfigChanged();
void SpotlightVisionSetEnabled(bool on, bool user);
