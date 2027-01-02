#pragma once

struct MapHudSettings {
	bool enabled = false;
	bool absolute = false;
	int align = 4;
	int x = 0, y = 8;
	int font = 22, scale = 100, layoutFont = 22;
};

extern const MapHudSettings& g_mapHud;
enum class MapHudEdit : unsigned char { Toggle, AdjustScale, AdjustFont, ResetPosition };
void MapHudApplyEdit(MapHudEdit edit, int direction);
void ClampMapHud();
void MapHudPlace(int sw, int sh, int width, int height, int& x, int& y);

void AmmoMapHudSettingsLoadBegin();
bool AmmoMapHudSettingsLoadEnd();