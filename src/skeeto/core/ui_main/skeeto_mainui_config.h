#pragma once

void MainUiConfigResetDefaults();
bool MainUiConfigCapture(char* body);
bool MainUiConfigApply(const char* body, bool startup);
char* MainUiConfigBody();

void MainUiConfigRequestImmediateSave();
void MainUiConfigStartupLoad();
void MainUiConfigPersistPump();