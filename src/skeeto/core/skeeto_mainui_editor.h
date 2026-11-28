#pragma once
// API only — implementation in skeeto_mainui_editor.cpp (included once from client_runtime).
#include <Windows.h>
void MainUiDrawEditor(bool registration);
void MainUiDrawLayout(bool registration);
void MainUiDrawCustomFlyout(bool registration);
void MainUiEditorPoll();
void MainUiEditorBegin();
void MainUiEditorAbort();
void MainUiEditorAction(int action);
bool MainUiCustomDispatch(int action);
bool MainUiLayoutDispatch(int id);
void MainUiGameExecute(int action,const char* parameter);
