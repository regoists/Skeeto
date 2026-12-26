#pragma once

#include <Windows.h>

int MainUiTheme();
bool MainUiMotionEnabled();
void MainUiSetTheme(int theme);
void MainUiToggleMotion();

bool MainUiConfigCapture(char* body);
bool MainUiConfigApply(char* body, bool startup = false);
char* MainUiConfigBody();

void MainUiConfigMarkDirty(DWORD saveAt);
void MainUiConfigRequestImmediateSave();
void MainUiConfigStartupLoad();
void MainUiConfigPersistPump();