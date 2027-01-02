#pragma once

struct TankRockNoticeHudSettings {
	bool enabled = false;
	int durationMs = 2200;
	int font = 18;
	int scale = 100;
	struct Position {
		bool absolute = false;
		int align = 4, x = 0, y = 56;
	} position;
};
extern const TankRockNoticeHudSettings& g_tankRockNoticeHud;

enum class TankRockNoticeEdit : unsigned char { Toggle, CycleDuration, AdjustScale, CycleFont, ResetPosition };
void TankRockNoticeApplyEdit(TankRockNoticeEdit edit, int direction);
void TankRockNoticeHudPlace(int sw, int sh, int w, int h, int* x, int* y);
void TankRockNoticeHudInvalidateFont();

void TankRockNoticePaint();
bool TankRockNoticeAnyLive();
void TankRockNoticeHudNudgeScreen(int dx, int dy);
void TankRockNoticeOnAbilityUse(void* ev);
void TankRockNoticeOnRockKilled();
void TankRockNoticeClearUser(int userId);
void TankRockNoticeClear();
