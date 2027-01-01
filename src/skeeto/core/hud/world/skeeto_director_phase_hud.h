#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ClampDirectorPhaseHud();
void DirectorPhaseHudResetPos();
void DirectorPhaseHudNudgeScreen(int dx, int dy);
void DirectorPhaseHudPaint(RECT& bounds);
constexpr int kDirectorWaveSamples = 9;
void DirectorTempoWave(int x, int cy, int step, int height, int tempo, int alpha);
void DirectorPhaseHudReset();
void DirectorPhaseSettingsResetDefaults();
void DirectorPhaseHudInvalidateFont();
bool DirectorPhaseHudFlashActive();
bool DirectorTempoRead(int* outTempo);

extern bool g_optDirectorPhaseHud;
extern int g_dirPhaseHudAlign;
extern bool g_dirPhaseHudAbs;
extern int g_dirPhaseHudOffX;
extern int g_dirPhaseHudOffY;
extern int g_dirPhaseHudFont;
extern int g_dirPhaseHudScale;
extern int g_dirPhaseHudMode; // 1 = flash 5s on change, 2 = always on
extern unsigned long g_dirPhaseFontId;
extern int g_dirPhaseFontTall;
