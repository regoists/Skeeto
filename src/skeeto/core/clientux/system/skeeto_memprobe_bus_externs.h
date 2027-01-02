#pragma once
#include <Windows.h>
#include <cstdint>
extern bool g_optClientHideBackItems;
void ViewModelFormatProcessStats(char* out, int cap);
void ViewModelFormatMirrorStats(char* out, int cap);
void ViewModelFormatScaleStats(char* out, int cap);
