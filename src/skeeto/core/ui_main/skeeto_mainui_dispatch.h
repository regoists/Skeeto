#pragma once

#include <Windows.h>

void MainUiConsumeExpertPending();
void MainUiQuickTestLoadoutLevelInit(const char* mapName);
void MainUiQuickTestLoadoutPump();
bool MainUiOpenNative(const char* command);
bool MainUiOpenLobbyPreset(const char* parameter);
void MainUiPollHomeInput();
void MainUiSelectPanel(int panel);
