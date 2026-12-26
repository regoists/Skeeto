#pragma once
// Voice HUD — true TU API (defs in skeeto_voice_hud.cpp).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cstdint>

// Paint-only snapshot. The local talk indicator is separate from remote slots.
struct VoiceSpeakers {
	uint32_t remote;
	bool local;
};
VoiceSpeakers VoiceHudSpeakers();

void ClampVoiceHud();
void VoiceHudPaint();
void VoiceHudClear();
void VoiceHudNudgeScreen(int dx, int dy);
void VoiceHudInvalidateFont();
void VoiceHudResetPos();

void VoiceHudResetForSettingsLoad();
