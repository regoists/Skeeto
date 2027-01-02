#pragma once
struct StaggerHudSettings {
	bool enabled = false;
	int style = 0; // 0: side strip, 1: overhead hourglass
};
extern const StaggerHudSettings& g_staggerHud;
void StaggerHudToggle();
void StaggerHudCycleStyle();

void StaggerHudClear();
void StaggerHudPaint();
void StaggerHudOnPlayerShoved(void* ev);
void StaggerHudOnPlayerSpawn(int slot);
void StaggerHudOnPlayerDeath(void* ev);
bool StaggerHudHasTarget();
void StaggerHudInvalidateFont();
