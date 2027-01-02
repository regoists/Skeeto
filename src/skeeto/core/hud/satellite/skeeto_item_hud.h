#pragma once

struct ItemHudSettings {
	bool enabled = false;
	bool absolute = false;
	int align = 4;
	int offsetX = 150;
	int offsetY = 90;
	int scale = 100;
};

extern ItemHudSettings g_itemHudSettings;
void ClampItemHud();
void ItemHudToggle();
void ItemHudResetPos();
void ItemHudNudgeScreen(int dx, int dy);
void ItemHudClearSample();
void ItemHudPaint();
