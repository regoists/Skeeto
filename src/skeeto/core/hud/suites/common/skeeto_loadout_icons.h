#pragma once

struct SurvivorGear;

namespace hud_suite {
void registerLoadoutIconsCommand();
// Game thread, after mounts and the pure policy are known. No Surface handles
// are retained across map changes, material rebinding or UI reloads.
void loadoutIconsLevelInit();
bool loadoutDual(const SurvivorGear& gear);
const char* loadoutId(int kind, const char* melee, bool dual);
bool drawLoadoutIcon(int x, int y, int w, int h, int kind, const char* melee, bool dual, bool center);
}
