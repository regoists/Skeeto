#pragma once
// Tongue-cut trainer HUD — true TU API (defs in skeeto_tongue_cut.cpp).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void TongueCutSettingsResetDefaults();
void TongueCutHudClear();
void TongueCutHudDropResult();
void TongueCutHudPaint();
void TongueCutHudOnPullStopped(void* ev);
void TongueCutHudOnGrab(void* ev);
void ClampTongueCutHud();
void TongueCutHudResetPos();

extern bool g_optClientTongueCutHud;
extern int g_tongueCutStyle; // 0 文字 1 透明图标（同特感预警）
extern bool g_tongueCutAbs;
extern int g_tongueCutAlign;
extern int g_tongueCutOffX;
extern int g_tongueCutOffY;
extern int g_tongueCutScale;
extern bool g_tongueCutReady;
extern bool g_tongueCutResult;
extern bool g_tongueCutNetComp;
extern int g_tongueCutOffsetMs; // 正数 = 提前
extern int g_tongueCutFlashMs;
extern int g_tongueCutAdjSel; // 菜单 -/+ 目标：0 偏移 1 时长 2 大小（不存 ini）
