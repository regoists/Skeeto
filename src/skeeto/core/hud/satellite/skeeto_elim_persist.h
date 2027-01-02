#pragma once
#include <atomic>

// Paint and events credit kills. Only the persistence worker touches the file.
extern std::atomic<int> g_elimSi;
extern std::atomic<int> g_elimCi;
extern std::atomic<int> g_elimSiMelee;
extern std::atomic<int> g_elimSkeet;
extern std::atomic<int> g_elimMeleeSkeet;
extern std::atomic<int> g_elimHs;
extern std::atomic<int> g_elimHsPool;
extern std::atomic<int> g_elimTank;
extern std::atomic<int> g_elimWitch;

// Worker startup precedes live callbacks. The final pump drains loads before saves.
void ElimPersistStartup(bool enabled, int mode);
void ElimPersistWorker(bool shutdown);

// Menu and world lifecycle edges run on the game/Paint thread.
void ElimPersistApplyLoaded();
void ElimPersistOnModeChange(int previous, int mode, bool enabled);
void ElimPersistOnHudToggle(bool enabled, int mode);
// True when disconnect cleared the counters and their map must be forgotten.
bool ElimPersistOnWorldBoundary(bool disconnected);
void ElimPersistMarkChanged();
void ElimResetCounts();
enum class ElimTankSource { PlayerDeath, TankKilled };
bool ElimTankEventIsDup(int uid, ElimTankSource event);
