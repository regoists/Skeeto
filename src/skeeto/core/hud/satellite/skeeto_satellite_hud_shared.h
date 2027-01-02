#pragma once
// Private to hud/satellite: layout and name helpers shared by the satellite HUD units.
#include "clientux/system/skeeto_bot_names.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_satellite_hud_entity.h"
#include <Windows.h>

inline void NewHudClampLayout(bool abs, int* align, int* offX, int* offY, int* font, int* scale) {
	if (*align < 0 || *align > 5) *align = 4;
	*scale = HudClampScale(*scale);
	HudClampFont(font);
	TankTargetHudClampOffsets(abs, offX, offY);
}

inline void NewHudPlayerName(int ent, wchar_t* out, int cap) {
	if (!out || cap <= 0) return;
	out[0] = 0;
	PlayerInfo pi{};
	if (ent > 0 && ent <= 64 && EngPlayerInfo(ent, &pi)
		&& !BotNameCopyDisplay(ent, pi, out, cap) && pi.name[0])
		MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, out, cap);
	out[cap - 1] = 0;
}
