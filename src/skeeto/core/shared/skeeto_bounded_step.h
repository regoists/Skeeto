#pragma once

inline int ClampAdd(int v, int d, int lo, int hi) {
	v += d;
	if (v < lo) v = lo;
	if (v > hi) v = hi;
	return v;
}
