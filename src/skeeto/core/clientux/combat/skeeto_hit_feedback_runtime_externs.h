#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <atomic>
#include <optional>

// Hit feedback, damage queues and health sampling share this state.
extern int g_hitDetectLogLeft;
extern std::atomic_bool g_hitDetectArmed;

extern float g_lastImpactPos[3];
extern bool g_haveImpactPos;

bool HitModeSiAllowed();
bool HitModeCiAllowed();

// A real playback can occur at tick zero. Keep the idle state distinct.
extern std::optional<DWORD> g_lastHitFeedbackAt;
__forceinline bool HitFeedbackThrottled(DWORD now) {
	return g_lastHitFeedbackAt && now - *g_lastHitFeedbackAt < 70u;
}

// Prewarmed before recv, game events, and full Paint begin.
// Paint samples HP readiness directly. Each queue retires its own records
// under the same lock as the generation change.
extern CRITICAL_SECTION g_fxHpCs;
extern std::atomic_bool g_hpDropsPending;
void DiscardHpDropsLocked();
void DiscardDamageEventsLocked();
void HitFeedbackResetCommonHits();
