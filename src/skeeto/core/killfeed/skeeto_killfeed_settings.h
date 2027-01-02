#pragma once

struct KillFeedSettings {
	bool enabled = false;
	int style = 0; // 0 classic, 1 CS2
	bool absolute = false;
	int align = 2;
	int x = 0, y = 0;
	int scale = 100;
	int language = 2; // 0 English, 1 Chinese, 2 follow the UI
	int side = 0; // 0 right, 1 left
	int iconMode = 2; // 0 silhouette, 1 game/mod, 2 mirrored game/mod
	bool cs2ModIcons = false;
};

extern const KillFeedSettings& g_killFeedSettings;
enum class KillFeedEdit : unsigned char {
	Toggle, AdjustScale, ResetPosition, CycleSiLang, CycleSide, CycleStyle, CycleIconStyle,
};
void KillFeedApplyEdit(KillFeedEdit edit, int direction);
void ClampKillFeed();
void ClampKillFeedPosition();
void KillFeedNudgeScreen(int dx, int dy);
void KillFeedPlace(int sw, int sh, int width, int height, int& x, int& y);
