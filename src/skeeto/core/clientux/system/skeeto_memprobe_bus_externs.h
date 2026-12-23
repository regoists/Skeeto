#pragma once
#include <Windows.h>
#include <cstdint>
extern HMODULE g_self;
extern bool g_optClientHideBackItems;
void ConEcho(const char* s);
void Log(const char* fmt, ...);
void ViewModelFormatProcessStats(char* out, int cap);
void ViewModelFormatMirrorStats(char* out, int cap);
void ViewModelFormatScaleStats(char* out, int cap);
