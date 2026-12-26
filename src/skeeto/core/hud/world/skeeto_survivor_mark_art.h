#pragma once
#include "bus/helpers/skeeto_surf_helpers.h"
#include <Windows.h>

namespace survivor_mark_art {
enum Mark { Downed, Corpse, Count };

struct Region { int x, y, w, h; };

// One atlas per resolution. Round to a baked size instead of stretching an
// already rasterized label every time a survivor moves.
constexpr int Native = 4, Levels = 9;
struct Atlas {
	int width, height, id, markH;
	Region marks[Levels][Count];

	Region Select(Mark key, float factor) const {
		const int index = int(factor * 16.f + .5f) - 12;
		return marks[index < 0 ? 0 : (index >= Levels ? Levels - 1 : index)][key];
	}
};

const Atlas* Acquire(int markH);
int StackClearance();

struct Placed { int l, t, r, b; };

inline int StackTop(const Placed* placed, int n, int x, int y, int w, int h, int screenH) {
	const int anchor = y < 2 ? 2 : y;
	// Try above the marker first. At the top edge a clamp would stack all names on row 2.
	for (int down = 0; down <= 1; ++down) {
		y = anchor;
		for (int step = 0; step <= n && y >= 2 && y + h <= screenH - 2; ++step) {
			const int last = y;
			for (int i = 0; i < n; ++i) {
				const auto& p = placed[i];
				if (x < p.r + 3 && x + w + 3 > p.l && y < p.b + 2 && y + h + 2 > p.t)
					y = down ? p.b + 3 : p.t - h - 3;
			}
			if (y == last) return y;
		}
	}
	return anchor;
}

inline bool Blit(const Atlas& a, Region r, int x, int y, COLORREF c, int alpha) {
	if (alpha <= 0 || r.w <= 0 || r.h <= 0 || a.id < 0) return false;
	// DrawTexturedSubRect remaps [0,1] to the first and last texel centres.
	// Undo that inset for our padded atlas so one pixel samples one texel.
	const float u0 = (r.x - .5f) / (a.width - 1), u1 = (r.x + r.w - .5f) / (a.width - 1);
	const float v0 = (r.y - .5f) / (a.height - 1), v1 = (r.y + r.h - .5f) / (a.height - 1);
	SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), alpha);
	return SurfDrawTexturedUv(x, y, x + r.w, y + r.h, a.id, u0, v0, u1, v1);
}
}
