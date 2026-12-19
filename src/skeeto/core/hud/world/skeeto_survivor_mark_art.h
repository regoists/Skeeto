#pragma once
#include "bus/helpers/skeeto_surf_helpers.h"
#include <Windows.h>

namespace survivor_mark_art {
enum Mark { Downed, Corpse, Count };

struct Region { int x, y, w, h; };

struct Atlas {
	int width, height, id, markH;
	Region marks[Count];
};

const Atlas* Acquire(int markH);
int StackClearance();

inline bool Blit(const Atlas& a, Region r, int x, int y, int w, int h, COLORREF c, int alpha) {
	if (w <= 0 || h <= 0 || alpha <= 0 || r.w <= 0 || r.h <= 0 || a.id < 0) return false;
	const float u0 = (r.x + .5f) / float(a.width), u1 = (r.x + r.w - .5f) / float(a.width);
	const float v0 = (r.y + .5f) / float(a.height), v1 = (r.y + r.h - .5f) / float(a.height);
	SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), alpha);
	return SurfDrawTexturedUv(x, y, x + w, y + h, a.id, u0, v0, u1, v1);
}

inline bool Stamp(const Atlas& a, Mark key, int x, int y, COLORREF c, int alpha = 255) {
	const Region r = a.marks[key];
	return Blit(a, r, x, y, r.w, r.h, c, alpha);
}
}
