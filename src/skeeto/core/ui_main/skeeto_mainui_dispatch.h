#pragma once

#include <Windows.h>

void MainUiConsumeExpertPending();
void MainUiQuickTestLoadoutLevelInit(const char* mapName);
void MainUiQuickTestLoadoutPump();
bool MainUiOpenNative(const char* command);
bool MainUiOpenLobbyPreset(const char* parameter);

enum class MainUiInputPause { HomeOnly, WithEditor, ModeChange, LeaveMenu };
void MainUiInterruptInput(MainUiInputPause reason);
bool MainUiImportHomeProfile(const char* body);
void MainUiPollHomeInput();
// Last registration is also reported by Paint diagnostics on suspended frames.
extern const int& g_mainUiButtonCount;
void MainUiSelectPanel(int panel);
