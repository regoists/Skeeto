#pragma once

constexpr int kHudMatNameSize = 72;

// Lives only inside the outer custom HUD block. Budget misses defer to the next Paint.
struct HudMatPaintScope {
	HudMatPaintScope();
	~HudMatPaintScope();
	HudMatPaintScope(const HudMatPaintScope&) = delete;
	HudMatPaintScope& operator=(const HudMatPaintScope&) = delete;
};

void HudMatOnLevelInit();
void HudMatOnUiReload();
