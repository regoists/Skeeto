#pragma once
#include <Windows.h>
#include <atomic>
#include "ui_main/skeeto_mainui_background.h"

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);
void SaveSettings();
bool SkeetoFeaturesOn();

bool SkeetoBackgroundReload();
bool SkeetoBackgroundNext();
int SkeetoBackgroundCount();
const char* SkeetoBackgroundCurrentId();
const char* SkeetoBackgroundCurrentName();

extern bool g_optBackgroundEngine;
extern char g_backgroundId[64];
