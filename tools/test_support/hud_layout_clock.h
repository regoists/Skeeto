#pragma once
// Force-included only for the clocked HUD and input fixtures. Keep the real
// platform declaration intact and use the same tick in each translation unit.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
DWORD TestTick();
#define GetTickCount TestTick
