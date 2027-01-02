#pragma once
#include <Windows.h>

bool LocalBugTeleport();

bool MenuShiftHeldBridge();
bool MenuCtrlHeldBridge();
void MenuBumpHudScaleBridge(int* scale, int delta);
int CycleWrapBridge(int v, int lo, int hi);
void LocalListenMenuResetDirectorFontId();