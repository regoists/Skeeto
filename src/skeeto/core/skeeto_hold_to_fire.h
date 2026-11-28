#pragma once
// Hold-to-fire for semi-autos + shotgun auto-reload — true TU API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ClientUxHoldSemiPump();
void ClampHoldSemiRate();
void HoldSemiShutdownHookThread();
void HoldSemiRequestStop();
void HoldSemiReleaseOwnedInput();
DWORD HoldSemiCycleBaseMs();
DWORD HoldSemiReleaseMs();
WORD HoldSemiReloadVirtualKey(const char* key);
DWORD HoldSemiCycleSpanMs();
const wchar_t* HoldSemiStatusText();
unsigned HoldSemiClickCount();
unsigned HoldSemiClickFailCount();
