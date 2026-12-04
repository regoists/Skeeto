#pragma once
// Skeetoscript spit acid range outline — true TU
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
constexpr int kAcidOutlineColorCount = 12;
void AcidSettingsResetDefaults();
bool AcidOutlineWanted();
void ClientUxAcidOutlineClear();
void ClientUxAcidOutlineScanTick();
void ClientUxAcidOutlinePaint();
int AcidOutlineNormRadius(int r);
int AcidOutlineNormColor(int color);
COLORREF AcidOutlineColorRgb(int color);
const wchar_t* AcidOutlineColorName(int color);
void MenuCycleAcidOutlineRadius(int dir);
void MenuCycleAcidOutlineWidth();
void MenuCycleAcidOutlineColor();
struct ClientClass;
ClientClass* EntClientClass(int i);
