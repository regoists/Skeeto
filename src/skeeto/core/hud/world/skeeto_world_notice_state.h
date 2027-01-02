#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include "hud/world/skeeto_world_notice_players.h"

// The marker's lifetime starts on the animation clock, independently of the
// event processor's debounce or settlement deadlines. Zero duration means idle.
struct WorldNoticeTime {
	DWORD born = 0;
	DWORD duration = 0;

	bool Live(DWORD now) const { return now - born < duration; }
};

struct WorldNoticeState {
	WorldNoticePlayer player;
	WorldNoticeTime time;
};

template<class Marker>
bool WorldNoticeRefresh(Marker& notice, DWORD now) {
	if (!notice.time.duration) return false;
	if (notice.time.Live(now)) return true;
	notice = {};
	return false;
}
