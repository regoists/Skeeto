#pragma once

struct MainUiHitList;

// Paint and input entry points for the homepage editor.
bool MainUiEditorActive();
bool MainUiEditorTextActive();
bool MainUiEditorHitAllowed(int action);
void MainUiEditorBegin();
void MainUiEditorAbort();
void MainUiEditorBack();
void MainUiEditorSuspendInput();
void MainUiEditorAction(int action);
void MainUiEditorAddServer(int parent);
void MainUiEditorPoll();
void MainUiDrawEditor(MainUiHitList* registration);

bool MainUiActionKnown(int action);
const wchar_t* MainUiActionTitle(int action);
