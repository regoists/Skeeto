#pragma once

struct ClockHudSettings {
	bool enabled = false;
	int align = 1;
	bool absolute = false;
	int x = 16, y = 16;
	int font = 26, scale = 100, layoutFont = 26;
	bool texture = false;
};

extern const ClockHudSettings& g_clockHud;
enum class ClockHudEdit : unsigned char { Toggle, AdjustScale, AdjustFont, ResetPosition, ToggleTexture };
void ClockHudApplyEdit(ClockHudEdit edit, int direction);
void ClockPaintHud();
void ClockNudgeScreen(int dx, int dy);
void ClockInvalidateFont();
void ClockSettingsLoadEnd();
