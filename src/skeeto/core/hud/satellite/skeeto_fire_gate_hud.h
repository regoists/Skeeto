#pragma once
void FireGateHudPaint();

extern bool g_optFireGateHud;
extern bool g_fireGateHudReload,g_fireGateHudFire;
extern bool g_fireGateHudAbs;
extern int g_fireGateHudOffX; // from screen center
extern int g_fireGateHudOffY;
extern int g_fireGateHudSize; // radius px at 1080p-ish; clamped
extern int g_fireGateHudSide; // 0下 1上 2左 3右 — arc opens away from crosshair
void FireGateHudResetPos();
void ClampFireGateHud();
void FireGateHudNudgeScreen(int dx, int dy);
