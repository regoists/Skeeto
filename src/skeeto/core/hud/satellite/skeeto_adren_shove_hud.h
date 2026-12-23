#pragma once
void AdrenHudOnLocalUsed();
void AdrenHudPaint();
void ShoveHudPaint();

extern bool g_optAdrenHud;
extern int g_adrenHudAlign;
extern bool g_adrenHudAbs;
extern int g_adrenHudOffX;
extern int g_adrenHudOffY;
extern int g_adrenHudFont;
extern int g_adrenHudScale;
extern int g_adrenHudLayoutFont;
extern bool g_optShoveHud;
extern int g_shoveHudAlign;
extern bool g_shoveHudAbs;
extern int g_shoveHudOffX;
extern int g_shoveHudOffY;
extern int g_shoveHudFont;
extern int g_shoveHudScale;
extern int g_shoveHudLayoutFont;
void AdrenHudResetPos();
void ShoveHudResetPos();
void ClampAdrenHud();
void ClampShoveHud();
void AdrenHudNudgeScreen(int dx, int dy);
void ShoveHudNudgeScreen(int dx, int dy);
