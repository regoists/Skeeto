#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <atomic>

// Live hit/kill feedback runtime (Paint pump, overlays, CI trace, DLC FX).
// Settings/menu persistence stay in skeeto_hit_feedback_settings*.cpp.

struct PlayerInfo;

void HitFeedbackPaintPump();
void HitFeedbackClearOnMapBoundary();
void HitFeedbackClearDeferredCiImpacts();
void HitFeedbackPauseSamplingEdgePump();
void HitFeedbackOnBulletImpact(void* ev);
void HitFeedbackOnKill(void* ev, bool specialInfected);
void HitFeedbackBloodSplatPaint();
void HitFeedbackBloodSplatReset();
// Level/round callbacks only post a request. Paint consumes it before new feedback.
void HitFeedbackRequestOverlayClear();
void HitFeedbackPumpBoundaryOverlayClear();
void HitFeedbackToggleIcon();
void HitFeedbackToggleBloodSplat();
void HitFeedbackResetStyleStreaks();
// Reset only one channel's streak (used by the feedback picker on selection).
void HitFeedbackResetChannelStreak(const char* channel, bool voiceOnly);
// One-shot preview of a channel's kill fx; soundOnly strips the visual media.
void HitFeedbackPreviewFx(const char* channel, bool soundOnly);

// Still called from bus SI HP / checkpoint / FF paint paths until combat TU split.
void HitFeedbackSetHeadHitEnabled(bool enabled);
void HitFeedbackListenHit(bool witch, int hitgroup, const float* point);
void HitFeedbackSiHit(float wx, float wy, float wz, int gunVictim = 0, int serverHitgroup = -1);
void HitFeedbackCi(const char* kind, bool throttle, bool meleeKill, bool ignoreHitModeGate = false,
	float wx = 0.f, float wy = 0.f, float wz = 0.f);
void HitFeedbackFf(int dmg, float wx, float wy, float wz);
extern DWORD g_lastHitFeedbackAt;

// Only hit feedback updates the deadline. CF playback and diagnostics sample it.
extern DWORD g_overlayClearAt;
extern std::atomic<unsigned> g_feedbackQueueEpoch;
int HitFeedbackDiagSiStreak();

void FireFX(const char* name, float x, float y, float z);
void PlayHitSound(const char* relativePath);
