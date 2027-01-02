#pragma once
#include <Windows.h>
#include <atomic>

// The pre-entity hook, game_newmap and disconnect each invalidate entity caches.
// Only a ready client level publishes a chapter name or resets the two counters.
void ClientWorldInvalidateMap();
void ClientWorldEnterChapter(const char* mapName);
void ClientWorldMissionLost();
void HudPostMissionQuietBegin(const char* why);

enum class WorldEntry { LevelInit, RoundStart };
void HudMapEnterStableArm(WorldEntry entry);
extern std::atomic<DWORD> g_levelInitResetRequestedAt;

// Paint in this order. Map reset and cvar reapply have different readiness gates.
void PumpClientWorldTransition(bool connected, bool playable, bool loading);
void PumpGameThreadMapEnterReset();

// Only when Paint sees a playable world and a pending request. Frozen previews defer it.
void ClientUxApplyMapStableCvars();
