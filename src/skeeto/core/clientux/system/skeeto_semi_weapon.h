#pragma once
#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include <cstring>

// Hold-to-fire and the rapid-fire macro share the corrected HUD kind. Only
// unclassified guns may fall back to a netclass or model-name match.
inline bool HoldSemiWeaponAllowed(int idx, int kind, const char* cn) {
	if (!cn || !cn[0]) return false;
	switch (kind) {
	case TW_Pistol: case TW_Magnum:
	case TW_Pump: case TW_Chrome: case TW_Auto: case TW_Spas:
	case TW_Hunt: case TW_Mil: case TW_Scout: case TW_Awp:
	case TW_GL:
		return true;
	case TW_None:
		break;
	default:
		return false;
	}
	const auto matches = [](const char* s) {
		if (!s || !s[0]) return false;
		char low[128];
		size_t n = 0;
		for (; s[n] && n + 1 < sizeof(low); ++n) {
			const char c = s[n];
			low[n] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
		}
		low[n] = 0;
		return strstr(low, "magnum") || strstr(low, "hunting") || strstr(low, "hunt_rifle")
			|| strstr(low, "military") || strstr(low, "pistol");
	};
	return matches(cn) || WeaponClassIsHuntRifle(cn) || matches(WeaponEntModelNameDirect(idx));
}
