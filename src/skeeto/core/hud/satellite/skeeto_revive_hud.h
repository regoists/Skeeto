#pragma once

extern bool g_optReviveHud;
extern int g_revHudAlign, g_revHudOffX, g_revHudOffY, g_revHudFont, g_revHudScale;
extern bool g_revHudAbs;
extern int g_revHudLayoutFont;

void ClampReviveHud();
void ReviveHudResetPos();
void ReviveHudNudgeScreen(int dx, int dy);
void ReviveHudInvalidateFont();
void ReviveHudPaint();
