#pragma once
#include <Windows.h>

bool LocalListenMenuTeleportBug();
void LocalListenMenuPickCharacter(int digit);
void LocalListenMenuSetCharChange(bool enabled);

bool MenuShiftHeldBridge();
void MenuBumpHudScaleBridge(int* scale, int delta);
int CycleWrapBridge(int v, int lo, int hi);
int CycleStepBridge(int v, int lo, int hi, int step);
void LocalListenMenuResetDirectorFontId();