#pragma once
#include <Windows.h>

extern int g_tbCmdDone;
extern DWORD g_tbCmdDoneUntil;

void MenuBumpHudScaleBridge(int* scale, int delta);
