#pragma once
#include <Windows.h>
#include <atomic>

const char* ParrySoundMenuDisplayName();
int ThrowLandParentSubpageForMenu();

extern int g_botNameMenuRole;
extern bool g_optClientThrowLand;
extern int g_throwLandStyle;
extern int g_throwLandHz;
extern bool g_throwLandOnAttack;
extern std::atomic_bool g_throwLandReset;

bool BotNameApplyClipboard(int role);
void BotNameResetValue(int role);
void ParrySoundCycle();
void MenuSubSync();
void SilentSiMenuInvalidatePrepared();
void SilentSiMenuArmProximitySlots();
void SilentSiMenuScheduleTestIfInGame();
int ThrowLandCycleRefreshHz(int currentHz);
void LocalPlayResetHpLives();