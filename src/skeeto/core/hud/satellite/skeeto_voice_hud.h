#pragma once

struct VoiceHudSettings {
	bool enabled = false;
	bool absolute = false;
	int align = 4;
	int x = 0, y = 0;
	int font = 16, scale = 100;
};

extern const VoiceHudSettings& g_voiceHud;
enum class VoiceHudEdit : unsigned char { Toggle, AdjustScale, AdjustFont, ResetPosition };
void VoiceHudApplyEdit(VoiceHudEdit edit, int direction);
void ClampVoiceHud();
void VoiceHudPaint();
void VoiceHudClear();
void VoiceHudNudgeScreen(int dx, int dy);
