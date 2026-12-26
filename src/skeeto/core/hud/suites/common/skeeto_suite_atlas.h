#pragma once
#include "hud/suites/skeeto_hud_suite_ids.h"
#include <Windows.h>

namespace Gdiplus { class Graphics; class SolidBrush; class Pen; }

namespace hud_suite {
// Bake one copy of each outline at the size the player will actually see.
// Only soft gradients are stretched. All dimensions below are design units.
// These marks exist in every suite; suite-private ids start at kCommonMarkCount.
enum Mark {
	Shade, Glow, Pulse, Clock, Cross, Biohazard, Tank, Claws, Witch, Toast, Feed, Dead,
	Chevron, Pill, Slash, Divider, Tick, Badge, Unit, SpecialText, TankText, WitchText,
	KillsText, DirectorText, BuildUp, SustainPeak, PeakFade, Relax,
	Speed, Accent,
	Bar, Stripes, Rail, Life, Buffer, Track, Dots,
	ArcBase, ArcFill, ArcDetail, ArcTip, Rhythm, Reticle, FeedWing,
	kCommonMarkCount
};
struct Size { int w, h; };
inline constexpr Size kCommonSizes[] = {
	{256,128},{128,72},{54,32},{19,19},{41,41},{35,33},{34,30},{34,33},{32,32},
	{52,48},{32,30},{32,30},{29,28},{25,28},{18,43},{13,34},{10,22},{32,19},
	{27,13},{18,16},{47,16},{56,16},
	{48,13},{80,13},{76,14},{114,14},{93,14},{51,14},
	{133,10},{43,7},
	{239,11},{239,11},{239,11},{280,19},{280,19},{280,19},{172,106},
	{30,84},{30,84},{30,84},{18,26},{36,7},{40,40},{80,40}
};
static_assert(sizeof(kCommonSizes)/sizeof(Size) == kCommonMarkCount);
inline constexpr int kMaxMarks = 64;

inline constexpr int heights[] = {70,55,42,38,35,30,22,20,16,13};
struct Region { int x, y, w, h; };

struct SuiteArt;
struct Atlas {
	int width, height, id;
	const SuiteArt* art;
	Region marks[kMaxMarks];
	Region numbers[71][10];
	Region colon, dash;
	Region voice[2];
};

// Pack order decides atlas placement, so each suite lists its own.
struct MarkList {
	int ids[kMaxMarks];
	int count = 0;
	void add(int first, int last) { for (int i=first; i<=last; ++i) ids[count++]=i; }
};

// GDI+ surface the symbol hooks draw into, with the shared inks.
struct GlyphPainter {
	Gdiplus::Graphics& g;
	Gdiplus::SolidBrush& ink;
	Gdiplus::SolidBrush& hole;
	Gdiplus::Pen& line;
};

struct GaugeTexel {
	int i, j;
	float u, v, x, y, cursor, scale;
};

struct SuiteArt {
	void (*voice)(Gdiplus::Graphics&, int phase);  // 30 x 22, baked at screen resolution
	const Size* sizes;         // suite-private marks, from kCommonMarkCount
	int sizeCount;
	void (*marks)(MarkList&);
	bool packInOrder;          // false: height-sorted shelves
	int unscaledMark;          // extra soft gradient kept at design size, or -1
	Size gauge;
	int barWidth, trackWidth;  // 0 keeps the shared design width
	const wchar_t* digitFamily;  // null: the suite paints its own figures
	bool digitBold;
	void (*figure)(const GlyphPainter&, int digit);
	int colonTop, colonBottom;
	bool digitGrain;
	bool italicLegends;
	void (*deadMark)(const GlyphPainter&);
	void (*feedHead)(const GlyphPainter&);
	void (*feedWing)(const GlyphPainter&);
	void (*vectorPlates)(Gdiplus::Graphics&, const Atlas&);  // may be null
	// Shared masks reshaped by the suite (e.g. dry brush); may be null.
	void (*finish)(int mark, int x, int y, float u, float v, int height, float& alpha, float& luma);
	void (*gaugeTexel)(const GaugeTexel&, float& bed, float& live, float& trim);
	float (*gaugePointerX)(float v);  // design x inside the gauge mask
	unsigned (*pointer)(float x, float y);
	unsigned (*sight)(float x, float y);
	void (*pixels)(BYTE* data, const Atlas&, float scale);  // suite-private marks
};

inline Size MarkSize(const SuiteArt& art, int mark) {
	return mark<kCommonMarkCount ? kCommonSizes[mark] : art.sizes[mark-kCommonMarkCount];
}
inline int MarkWidth(const SuiteArt& art, int mark) {
	if (art.barWidth && mark>=Bar && mark<=Rail) return art.barWidth;
	if (art.trackWidth && mark>=Life && mark<=Track) return art.trackWidth;
	return MarkSize(art,mark).w;
}

bool UploadSheet(int id, const BYTE* data, int width, int height);
// One cached texture per POT width; reused across suite switches and resets.
const Atlas* Acquire(float scale, const SuiteArt& art, bool reticle, Size canvas);
}
