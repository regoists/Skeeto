#pragma once
#include <cstdint>

namespace killstreak_hud {
inline constexpr int kDefaultStyle = 1;
}

struct KillStreakHudSettings {
	bool enabled = false;
	int windowSec = 8;
	int style = killstreak_hud::kDefaultStyle;
	bool sound = false;
	char soundFile[128]{};
	bool absolute = false;
	int align = 4;
	int x = 0, y = 210;
	int scale = 100, titleFont = 16, countFont = 34;
};

extern const KillStreakHudSettings& g_killStreakHud;
enum class KillStreakAdjustment : unsigned char { Window, Style, Scale, TitleFont, CountFont };
void KillStreakHudAdjust(KillStreakAdjustment adjustment, int direction);
void KillStreakHudToggle();
bool KillStreakToggleSound();
bool KillStreakCycleSound();
void KillStreakHudResetPos();
void KillStreakHudNudgeScreen(int dx, int dy);

bool KillStreakHudWanted();
bool KillStreakHudActiveAt(std::uint32_t now);
void KillStreakHudPaint();
void KillStreakHudClear();
void KillStreakHudOnSpecialDeath(const char* victimName);
void KillStreakHudInvalidateFont();
