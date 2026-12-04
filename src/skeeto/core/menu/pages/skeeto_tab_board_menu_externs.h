#pragma once
#include <Windows.h>

extern int g_tbCmdDone;
extern DWORD g_tbCmdDoneUntil;

void MenuBumpHudScaleBridge(int* scale, int delta);
int CycleStepBridge(int v, int lo, int hi, int step);
bool PanelStyleMenuDigitBridge(struct PanelStyle* st, const struct PanelStyle& def, int digit);