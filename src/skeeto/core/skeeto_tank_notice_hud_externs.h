#pragma once
#include <Windows.h>
#include <atomic>

extern bool g_optTankSpawnNotice;
extern bool g_optHordeNotice;
extern bool g_tankNoticeHudAbs;
extern int g_tankNoticeHudAlign;
extern int g_tankNoticeHudOffX;
extern int g_tankNoticeHudOffY;
extern int g_tankNoticeHudFont;
extern int g_tankNoticeHudScale;
extern unsigned long g_tankNoticeFontId;
extern int g_tankNoticeFontTall;
extern DWORD g_tankNoticeFlashT0;
extern DWORD g_tankNoticeFlashUntil;
extern DWORD g_hordeNoticeFlashT0;
extern DWORD g_hordeNoticeFlashUntil;
extern void* g_engine;
extern std::atomic_bool g_run;

bool SkeetoFeaturesOn();
int HudFontPx(int font);
