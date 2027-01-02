#pragma once

// Numeric order also indexes HUD and kill-feed artwork.
enum WeaponKind : int {
	TW_None = 0,
	TW_Pistol, TW_Magnum, TW_Melee, TW_Saw,
	TW_Smg, TW_SmgS, TW_Mp5,
	TW_Pump, TW_Chrome, TW_Auto, TW_Spas,
	TW_M16, TW_Ak, TW_Scar, TW_Sg, TW_M60,
	TW_Hunt, TW_Mil, TW_Scout, TW_Awp, TW_GL,
	TW_Molly, TW_Pipe, TW_Bile,
	TW_Kit, TW_Defib, TW_Exp, TW_Inc,
	TW_Pills, TW_Adren,
	TW_Carry,
	TW_Count
};

bool WeaponClassIsHuntRifle(const char* cn);
bool WeaponModelIsHuntRifle(const char* model);
int WeaponKindFromClass(const char* cn);
// player_death and witch_killed use short weapon tokens rather than network class names.
int WeaponKindFromEvent(const char* weapon);

constexpr bool WeaponUsesPrimaryOrSideSlot(int k) {
	return k >= TW_Pistol && k <= TW_GL;
}

constexpr bool WeaponIsSidearm(int k) {
	return k == TW_Pistol || k == TW_Magnum || k == TW_Melee || k == TW_Saw;
}

constexpr bool WeaponIsPrimary(int k) {
	return k >= TW_Smg && k <= TW_GL;
}

constexpr bool WeaponIsThrowable(int k) { return k == TW_Molly || k == TW_Pipe || k == TW_Bile; }

constexpr bool WeaponIsKit(int k) { return k == TW_Kit || k == TW_Defib || k == TW_Exp || k == TW_Inc; }

constexpr bool WeaponIsPills(int k) { return k == TW_Pills || k == TW_Adren; }
