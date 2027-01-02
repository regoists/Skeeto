#pragma once

void MainUiConfigResetDefaults();
bool MainUiConfigCapture(char* body);
bool MainUiConfigApply(char* body, bool startup = false);
char* MainUiConfigBody();

void MainUiConfigRequestImmediateSave();
void MainUiConfigStartupLoad();
void MainUiConfigPersistPump();