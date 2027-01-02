#pragma once
#include <Windows.h>
#include <cstdint>

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);

extern bool g_optSupplyScan;
extern bool g_supplyScanArm;
extern bool g_sktUiReloadRequest;
extern bool g_sktUiVideoRequest;
