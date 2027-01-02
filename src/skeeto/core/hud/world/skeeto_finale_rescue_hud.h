#pragma once
#include <Windows.h>

extern bool g_optFinaleRescueHud; // finale rescue countdown HUD
extern int g_finaleHudAlign;
extern bool g_finaleHudAbs;
extern int g_finaleHudOffX;
extern int g_finaleHudOffY;
extern int g_finaleHudFont;
extern int g_finaleHudScale;
extern int g_finaleHudLayoutFont;

void FinaleRescueHudReset();
void FinaleRescueHudToggle();
void FinaleHudAdjustSize(int direction, bool font);
void ClampFinaleHud();
void FinaleHudResetPos();
void FinaleHudInvalidateFont();
void FinaleHudNudgeScreen(int dx, int dy);

void FinaleRescueHudClear();
void FinaleRescueHudStart(const char* eventName);
void FinaleRescueHudOnTankSpawn();
void FinaleRescueHudOnVehicleReady();
bool FinaleRescueHudIsLive();
void FinaleRescueHudPaint();
