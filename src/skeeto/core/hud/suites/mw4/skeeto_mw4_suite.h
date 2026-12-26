#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"

namespace hud_suite::mw4_suite {
inline constexpr DWORD white=0xffedf8fc, muted=0xffbacdd5;
enum { Shutter = kCommonMarkCount, RowStart, RowEnd = RowStart + 4*3 - 1,
	RosterShade, CellStart, Details = CellStart + 5 };
static_assert(Details < kMaxMarks);
// Only the ninth survivor needs a tighter row pitch. Bake both sizes once
// so a join, leave or change of spectator does not invalidate the atlas.
inline constexpr float compact = 224.f/(43.f+25.5f*8);
inline constexpr float rowSizes[] = {1.f,.57f,compact,.57f*compact};
struct RowArt {
	Region health, accent, frame;
	float pixels;
	int lift, margin, frameLift;
};
const RowArt& Row(int index);

// Offsets are relative to the primary weapon's left edge. The order also
// controls which highlight covers the gap between two adjacent cells.
struct Cell {
	int slot;
	float offset, y, w, h;
	bool quantity;
};
inline constexpr Cell cells[] = {
	{0,0,416,60,29,false}, {3,0,446,60,16,true}, {1,61,418,60,16,false},
	{2,61,435,29.5f,27,true}, {4,91.5f,435,29.5f,27,true}
};
struct Detail {
	Region region;
	float offset, y, w, h;
	void draw(float gun) const;
};
struct Equipment {
	Region shade, corner;
	Detail beds[5][2], quantity[5], keys, corners[2], ticks, fire[2];
	void background(const Cell& cell,float gun,float weight) const;
};
const Equipment& Kit();
const SuiteArt& Art();
}
