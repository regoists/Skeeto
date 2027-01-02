#pragma once

#include <Windows.h>

enum : int { kHazMolotov = 1, kHazBileGround = 2, kHazSpitGround = 3 };

void HazHudPaint();
void HazHudResetPos();
void HazHudClearZones();
void HazHudClearKind(int kind);
void HazHudInvalidateFont();
void HazHudOnThrow(int kind, const float* land, float flightSec);
bool HazHudThrowNotifyWanted();
void ClampHazHud();
void HazHudNudgeScreen(int dx, int dy);

extern bool g_optHazMolotov;
extern bool g_optHazBileJar;
extern bool g_optHazSpitter;
extern int g_hazHudAlign;
extern bool g_hazHudAbs;
extern int g_hazHudOffX;
extern int g_hazHudOffY;
extern int g_hazHudFont;
extern int g_hazHudScale;
extern int g_hazHudLayoutFont;
