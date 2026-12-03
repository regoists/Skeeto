#pragma once

#include <Windows.h>
#include <atomic>

extern std::atomic<bool> g_ready;
extern std::atomic_bool g_run;
extern volatile LONG g_fireCalls;
extern int g_evtLogLeft;
extern int g_localUserId;
extern std::atomic_int g_campaignMapEpoch;
extern std::atomic_bool g_campaignRoundReset;
extern std::atomic<int> g_eclipseVanilla;
extern std::atomic_bool g_policyDirty;
extern std::atomic_bool g_fastLoadLocalTransitionEnabled;
extern std::atomic_bool g_fastLoadLocalLevel;
extern std::atomic_bool g_fastLoadLocalTransitionPending;
extern bool g_optMainMenuUi;
extern bool g_optMainUiBattleArchive;
extern bool g_mainUiBattlePending;
extern bool g_mainUiBattleCaptured;
extern DWORD g_mainUiBattleStart;

void RefreshLocalUserId();
void Log(const char* fmt, ...);
void HazHudOnSpitterDeath(void* ev);
void SilentSiOnPlayerSpawn(void* ev);
void FinaleRescueHudStart(const char* eventName);
void FinaleRescueHudClear();
void FinaleRescueHudOnTankSpawn();
void FinaleRescueHudOnVehicleReady();
void TankRockNoticeOnAbilityUse(void* ev);
void TankRockNoticeOnRockKilled();
void TankRockNoticeClearUser(int userId);
void TankRockNoticeClear();
void AdrenHudOnLocalUsed();
