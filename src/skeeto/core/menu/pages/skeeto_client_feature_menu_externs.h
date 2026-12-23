#pragma once
#include <Windows.h>
#include <atomic>

int ThrowLandParentSubpageForMenu();

extern int g_botNameMenuRole;
extern bool g_optClientThrowLand;
extern int g_throwLandStyle;
extern int g_throwLandHz;
extern bool g_throwLandOnAttack;
extern std::atomic_bool g_throwLandReset;

const wchar_t* ThrowLandStyleName();
const wchar_t* ThrowLandStyleHint();

void MenuSubSync();
void SilentSiMenuInvalidatePrepared();
void SilentSiMenuArmProximitySlots();
void SilentSiMenuScheduleTestIfInGame();
int ThrowLandCycleRefreshHz(int currentHz);
void LocalPlayResetHpLives();