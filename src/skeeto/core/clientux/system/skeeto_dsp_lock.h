#pragma once
#include <Windows.h>

extern bool g_optClientDspOff;

void DspLockPump();
void DspLockToggleOff();
bool DspLockShowVolume(float* out);
bool DspLockShowOff(float* out);
