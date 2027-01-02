#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

// The marker's lifetime starts on the animation clock, independently of the
// event processor's debounce or settlement deadlines. Zero duration means idle.
struct WorldNoticeTime {
	DWORD born = 0;
	DWORD duration = 0;

	bool Live(DWORD now) const { return now - born < duration; }
};

// An entity index can be reassigned before the marker expires. The sampled
// pointer is an identity token only. Project the newly resolved pawn.
struct WorldNoticePlayer {
	int ent = 0;
	const void* sampledPawn = nullptr;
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
