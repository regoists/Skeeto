#pragma once
#include <algorithm>

namespace sksupport {
// Limit the actual panel, never stretch a smaller raster to fill it. Both menu
// hosts use its bottom edge to place their respective back controls.
inline constexpr int kMaxWidth = 4096;
struct Bounds { int x, y, w, h; };
inline Bounds Layout(int sw, int sh) {
	const int w = (std::min)({sw * 80 / 100, sh * 78 / 54, kMaxWidth});
	const int h = w * 54 / 100;
	return {(sw - w) / 2, (sh - h) / 2, w, h};
}
void Paint(int x, int y, int w, int h);
}
