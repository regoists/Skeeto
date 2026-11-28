#pragma once
// API only — implementation in skeeto_escui_editor.cpp (included once from client_runtime).
#include <Windows.h>
void EscUiAfterPaint(int mode);
void EscUiEditorAction(EscUiEditAction action);
bool EscUiEnsureFonts(const skesc::Layout& l,float scale,float uiScale);
void EscUiNavigate(const skesc::Layout& l,bool home);
void EscUiTakeEditorText();
