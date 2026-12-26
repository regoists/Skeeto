#include "hud/suites/signal/skeeto_signal_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_glyphs.h"

namespace hud_suite::signal_suite {
using namespace Gdiplus;
namespace {
void figure(const GlyphPainter& p, int i) {
	auto& g = p.g;
	auto poly = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	switch (i) {
	case 0: case 8:
		poly({{10,0},{46,0},{56,10},{56,86},{46,96},{10,96},{0,86},{0,10}});
		if (i == 0) {
			poly({{22,17},{37,17},{37,76},{34,79},{19,79},{19,20}}, true);
		} else {
			poly({{19,16},{37,16},{37,38},{19,38}}, true);
			poly({{19,55},{37,55},{37,80},{19,80}}, true);
			poly({{-1,39},{7,46},{-1,54}}, true);
			poly({{57,39},{49,46},{57,54}}, true);
		}
		break;
	case 1:
		poly({{4,16},{25,0},{42,0},{42,96},{21,96},{21,25},{4,35}});
		break;
	case 2:
		poly({{0,10},{10,0},{46,0},{56,10},{56,42},{19,69},{19,78},{56,78},
			{56,96},{0,96},{0,60},{37,33},{37,17},{19,17},{19,30},{0,30}});
		break;
	case 3:
		poly({{0,10},{10,0},{46,0},{56,10},{56,39},{48,47},{56,55},{56,86},{46,96},
			{10,96},{0,86},{0,67},{19,67},{19,79},{37,79},{37,56},{15,56},{15,39},
			{37,39},{37,17},{19,17},{19,28},{0,28}});
		break;
	case 4:
		poly({{24,0},{43,0},{18,56},{34,56},{34,32},{52,32},{52,56},{56,56},
			{56,73},{52,73},{52,96},{33,96},{33,73},{0,73},{0,55}});
		break;
	case 5:
		poly({{0,0},{56,0},{56,18},{19,18},{19,36},{46,36},{56,46},{56,86},{46,96},
			{10,96},{0,86},{0,66},{19,66},{19,79},{37,79},{37,53},{0,53}});
		break;
	case 9:
		g.RotateTransform(180);
		g.TranslateTransform(-56,-96);
		[[fallthrough]];
	case 6:
		poly({{0,10},{10,0},{46,0},{56,10},{56,27},{37,27},{37,17},{19,17},
			{19,37},{46,37},{56,47},{56,86},{46,96},{10,96},{0,86}});
		poly({{19,54},{37,54},{37,79},{19,79}}, true);
		break;
	case 7:
		poly({{0,0},{56,0},{56,18},{27,96},{6,96},{36,18},{0,18}});
		break;
	}
}

void deadMark(const GlyphPainter& p) {
	auto& g = p.g;
	auto& ink = p.ink;
	auto path = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	g.FillRectangle(&ink,14,16,76,13);
	g.FillRectangle(&ink,14,41,56,13);
	g.FillRectangle(&ink,14,66,36,13);
	path({{60,12},{80,12},{44,86},{24,86}}, true);
	path({{74,14},{92,14},{56,84},{38,84}});
}

void feedHead(const GlyphPainter& p) {
	auto path = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	Profile(p,false);
	// Supersonic cut across the temple.
	path({{14,29},{59,29},{57,37},{12,43}},true);
	path({{0,33},{40,30},{35,37},{2,39}});
	path({{75,18},{93,4},{85,21}});
	path({{81,28},{95,25},{88,34}});
}

void feedWing(const GlyphPainter& p) {
	auto path = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	path({{1,90},{29,6},{37,6},{9,90}});
	path({{18,90},{46,6},{61,6},{33,90}});
	path({{44,90},{72,6},{190,6},{162,90}});
}

void gaugeTexel(const GaugeTexel& t, float& bed, float& live, float& trim) {
	const float x=t.x, y=t.y, cursor=t.cursor, scale=t.scale;
	auto ink=[scale](float d){ return coverage(d*scale); };
	// Ten slanted cells on a dogleg spine. The long datum marks half.
	const float d=x-cursor-9;
	const float phase=fmodf(y+.32f*d+8.4f,8.4f);
	const float cell=(std::min)(phase,8.4f-phase);
	const float rail=fabsf(d-7);
	const float half=ink(1.2f-fabsf(y-42))*ink(3.5f-fabsf(x-26));
	bed=ink(6-fabsf(d))+.8f*ink(1.8f-rail)+half;
	live=ink(4.3f-fabsf(d))*ink(cell-.95f);
	trim=ink(.72f-rail)*ink(cell-.32f)+half;
}

float pointerX(float v) {
	return 3+(std::max)(0.f,13-fabsf(v*84-42))*.38f;
}

unsigned pointer(float x, float y) {
	return KeylineShade((std::max)(-3-x,x+1.4f*fabsf(y)-3));
}

unsigned sight(float x, float y) {
	constexpr unsigned ink=0x0b141b, bone=0xfff6da, gold=0xffba36;
	const float u=fabsf(x), v=fabsf(y);
	// Open top, cut-away jaws and a two-stage front post.
	const float dot=(std::max)(u,v);
	const float jaw=(std::max)({v-1.12f,5.6f-u-.55f*y,u+.55f*y-13.f});
	const float stop=(std::max)(fabsf(u-15.7f)-.7f,v-2.7f);
	const float post=(std::max)(u-1.1f,fabsf(y-9.2f)-3.4f);
	if (dot<1.32f) return bone;
	if (jaw<0 || post<0) return 0x61ffcd;
	if (stop<0 || (u<1.1f && fabsf(y-15)<.9f)) return gold;
	return dot<2.2f || (std::min)({jaw,stop,post})<1 || (u<2 && fabsf(y-15)<1.8f) ? ink : 0;
}

// SIGNAL's cut slot plates keep a shallower rake than the shared rails.
void slotPlates(BYTE* data, const Atlas& a, float scale) {
	for (int key : {Plate,Edge,Secondary,SecondaryEdge,Item,ItemEdge}) {
		if (!a.marks[key].w) continue;
		const float stroke = (std::max)(1.f,1.25f*scale);
		MaskPixels(data,a,a.marks[key],.245f,[&](const MaskTexel& t,float& alpha,float&) {
			if (key==Edge || key==SecondaryEdge || key==ItemEdge) alpha = t.side-coverage(t.edge-stroke);
			else alpha *= .72f+.28f*t.v;
		});
	}
}

constexpr Size kSizes[] = {{153,68},{153,68},{123,68},{123,68},{98,68},{98,68}};
static_assert(_countof(kSizes) == ItemEdge-Plate+1);

// Signal packs shelves in this order; its slot plates sit between the legends and rails.
void marks(MarkList& list) {
	list.add(Shade,Relax);
	list.add(Plate,ItemEdge);
	list.add(Speed,FeedWing);
}
} // namespace

static void voice(Graphics& g, int phase) {
	// Raked mint broadcast tab and a pair of advancing slashes.
	radio::facet(g,0x061619,{{4,1},{24,1},{20,21},{0,21}});
	radio::facet(g,0x6bf9cc,{{5,2},{22,2},{19,20},{1,20}});
	radio::mic(g,12,0x071f25);
	radio::facet(g,0xffba27,{{24,4},{27,4},{24,18},{21,18}});
	if (phase) radio::facet(g,0xfff5da,{{28,7},{30,7},{28,15},{26,15}});
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,kSizes,_countof(kSizes),marks,true,-1,{30,84},0,0,
		nullptr,false,figure,12,2,false,true,deadMark,feedHead,feedWing,nullptr,nullptr,
		gaugeTexel,pointerX,pointer,sight,slotPlates};
	return art;
}
}
