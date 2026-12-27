#pragma once
bool HoldSemiMenuKey(int digit);
bool HoldSemiMenuAdjust(int dir);
// Hold-to-fire for semi-autos + shotgun auto-reload — true TU API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ClientUxHoldSemiPump();
bool ShotgunReloadActionReady(void* weapon);
void ClampHoldSemiRate();
void HoldSemiShutdownHookThread();
void HoldSemiRequestStop();
void HoldSemiReleaseOwnedInput();
DWORD HoldSemiCycleBaseMs();
DWORD HoldSemiReleaseMs();
DWORD HoldSemiCycleSpanMs();

bool HoldSemiMenuKey(int digit);
const wchar_t* HoldSemiStatusText();
unsigned HoldSemiClickCount();
unsigned HoldSemiClickFailCount();
