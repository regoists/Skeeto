#pragma once
#include <Windows.h>

void DspLockPump();
void DspLockApplyOff(bool on);
bool DspLockShowVolume(float* out);
bool DspLockShowOff(float* out);
