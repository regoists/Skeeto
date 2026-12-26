#include "ui_esc/art/skeeto_esc_art.h"
#include <initializer_list>

namespace skesc::art {
namespace {
using namespace Gdiplus;

void Cut(Graphics& g, const Brush& ink, std::initializer_list<Point> points) {
	g.FillPolygon(&ink, points.begin(), static_cast<int>(points.size()));
}

// The rail is stretched farther vertically than horizontally. Draw the sun
// and sunset skyline foreshortened so they read at the final aspect ratio.
void Skyline(Graphics& g) {
	LinearGradientBrush dusk(Point(0,0), Point(384,0), Color::Black, Color::Black);
	Color sky[] = {Color(223,16,17,19), Color(186,21,21,21), Color(135,31,28,25),
		Color(47,33,27,20), Color(0,30,25,19)};
	REAL stops[] = {0.f, .54f, .74f, .87f, 1.f};
	dusk.SetInterpolationColors(sky, stops, 5);
	g.FillRectangle(&dusk, 0,0,384,512);

	SolidBrush sun(Color(61,255,160,55)), haze(Color(23,255,174,82));
	g.FillEllipse(&haze, 226,393,126,76);
	g.FillEllipse(&sun, 242,403,94,57);
	Cut(g, haze, {{79,430},{206,419},{186,423},{265,421},{217,428},{245,428},{80,439}});
	LinearGradientBrush city(Point(0,0), Point(384,0), Color::Black, Color::Black);
	Color blocks[] = {Color(120,8,8,9), Color(212,17,16,16), Color(166,20,18,16), Color(0,17,16,15)};
	REAL fades[] = {0.f,.63f,.81f,1.f};
	city.SetInterpolationColors(blocks, fades, 4);
	Cut(g, city, {{0,457},{82,452},{82,431},{112,431},{112,437},{137,437},{137,413},
		{157,413},{157,415},{168,415},{168,450},{196,450},{196,425},{221,425},{221,441},
		{244,441},{244,437},{263,437},{263,444},{288,444},{288,455},{307,455},{307,465},
		{323,465},{323,460},{348,460},{348,481},{384,481},{384,512},{0,512}});
	// Rooftop water tower, cross-bracing and a sagging transmission line.
	Cut(g, city, {{245,416},{261,409},{278,416},{274,416},{274,428},{249,428},{249,416}});
	Pen wire(&city,1.3f);
	g.DrawLine(&wire,252,427,250,442);
	g.DrawLine(&wire,271,427,273,444);
	g.DrawLine(&wire,252,428,272,439);
	g.DrawLine(&wire,271,428,251,440);
	g.DrawLine(&wire,319,397,311,500);
	g.DrawLine(&wire,307,402,330,402);
	g.DrawBezier(&wire,30,354,152,396,237,417,316,402);
	g.DrawBezier(&wire,26,368,165,410,228,421,316,403);
	g.DrawBezier(&wire,318,402,345,414,361,420,384,421);
	for (int x : {204,210,216,250,256,268,274,280})
		g.FillRectangle(&sun,x, x<220 ? 432 : 448,3,2);
	Cut(g, city, {{269,383},{279,386},{285,384},{279,389}});
	Cut(g, city, {{289,378},{295,379},{300,376},{296,381}});
	Cut(g, city, {{278,367},{283,369},{287,368},{283,371}});
}

void Crow(Graphics& g) {
	LinearGradientBrush disk(Point(0,0), Point(0,44), Color(255,255,217,108), Color(255,238,119,30));
	SolidBrush soot(Color(255,26,23,20)), glint(Color(255,255,239,172));
	g.FillEllipse(&disk, 2,2,40,40);
	// A single clipped woodcut silhouette. Keep the beak and the eye distinct at 24px.
	Cut(g, soot, {{1,35},{8,29},{12,22},{21,16},{23,12},{27,10},{31,10},{34,13},
		{41,15},{44,19},{35,17},{40,20},{33,19},{31,22},{32,25},{29,23},{28,27},
		{27,25},{23,30},{15,32},{6,40},{8,35},{3,38},{5,34}});
	Cut(g, disk, {{9,31},{15,24},{22,21},{18,25}});
	Cut(g, glint, {{26,14},{32,13},{30,16},{28,16}});
	Cut(g, soot, {{16,31},{20,30},{19,34},{25,34},{24,29},{26,29},{27,34},{37,35},{35,37},{10,35}});
	Cut(g, soot, {{0,16},{10,15},{7,17}});
	Cut(g, soot, {{4,20},{13,18},{10,20}});
}

// Coarse dry pigment along the tape's two torn edges. The seed is fixed
// so the same fibers stay put across UI resets and texture rebuilds.
void Scuff(Graphics& g, int w, int h, bool bright) {
	SolidBrush scratch(bright ? Color(78,62,38,17) : Color(38,217,197,159));
	unsigned grain = 347;
	auto pick = [&grain](int range) {
		grain = grain*1664525u + 1013904223u;
		return int((grain >> 16) % range);
	};
	for (int n=0; n<66; ++n) {
		const int x = 13 + pick(w-42);
		const int inset = 3 + pick(7);
		const int y = n%2 ? inset : h-inset;
		const int length = n%5 ? 2+pick(4) : 7+pick(11);
		Cut(g, scratch, {{x,y},{x+length,y-1},{x+1,y+1}});
	}
}

void ActiveTape(Graphics& g) {
	LinearGradientBrush amber(Point(0,0),Point(340,52),Color(255,255,218,98),Color(255,253,169,34));
	SolidBrush ink(Color(221,40,28,13)), dry(Color(210,255,196,50)), cream(Color(88,255,242,183));
	Cut(g, amber, {{3,4},{61,3},{54,5},{149,2},{171,4},{277,2},{271,4},{337,3},
		{333,9},{339,9},{334,13},{337,16},{334,27},{340,27},{333,31},{334,41},
		{329,43},{336,44},{331,52},{259,53},{271,51},{209,53},{141,52},
		{82,55},{86,52},{5,54},{8,50},{1,51},{5,42},{0,42},{4,36},
		{3,24},{8,21},{2,21},{5,10},{1,10}});
	Cut(g, dry, {{1,18},{16,9},{3,27}});
	Cut(g, dry, {{40,1},{132,1},{92,3},{34,3}});
	Cut(g, dry, {{136,55},{318,53},{269,56}});
	Cut(g, cream, {{11,10},{189,5},{130,9},{148,9},{14,14}});
	Cut(g, cream, {{10,49},{63,45},{56,48},{98,47}});
	for (int y : {9,21,33,45})
		Cut(g, ink, {{327,y},{335,y-5},{334,y+1},{327,y+6}});
	Cut(g, ink, {{5,37},{32,35},{12,37}});
	Cut(g, ink, {{284,51},{329,49},{327,51}});
	Scuff(g,340,56,true);
}

void Paper(Graphics& g, Part part) {
	const bool danger = part == Part::Danger;
	const bool mission = part == Part::Mission;
	const bool info = part == Part::Info;
	const bool slider = part == Part::Slider;
	const int w = mission ? 480 : 340, h = slider ? 72 : 56;
	const Color base = danger ? Color(179,72,24,19) : Color(info ? 58 : mission ? 195 : slider ? 148 : 102,15,15,14);
	const Color fade = danger ? Color(80,55,18,13) : Color(info ? 7 : slider ? 99 : 23,21,18,16);
	LinearGradientBrush soot(Point(0,0),Point(w,0),base,fade);
	Cut(g, soot, {{2,3},{38,2},{28,4},{w-15,2},{w,4},{w-6,13},{w,13},{w-7,25},{w-3,26},
		{w-5,h-9},{w,h-8},{w-10,h-3},{129,h-2},{90,h-3},{4,h-1},{6,h-10},{1,h-9},{4,15},{0,16}});
	if (info) return;
	SolidBrush rim(danger ? Color(226,248,92,68) : Color(204,254,194,63));
	if (mission || danger) {
		Cut(g,rim,{{3,6},{7,4},{5,h-8},{11,h-7},{3,h-3}});
		Cut(g,rim,{{8,h-4},{95,h-5},{61,h-3},{67,h-2},{7,h-2}});
		for (int x : {w-30,w-21,w-12})
			Cut(g,rim,{{x,12},{x+6,4},{x+11,4},{x+5,12}});
	} else {
		SolidBrush crease(Color(70,209,198,173));
		Cut(g,crease,{{5,5},{8,5},{5,18}});
		Cut(g,crease,{{5,h-4},{w-14,h-5},{w-22,h-4},{26,h-3}});
	}
	Scuff(g,w,h,false);
}

void Rule(Graphics& g, bool filled) {
	SolidBrush base(filled ? Color(255,255,193,56) : Color(170,8,8,8));
	SolidBrush marks(filled ? Color(200,61,39,14) : Color(165,230,216,186));
	g.FillRectangle(&base,0,3,304,8);
	for (int x=2; x<304; x+=10)
		g.FillRectangle(&marks,x,3,1,(x-2)%50 ? 3 : 7);
}

void Handle(Graphics& g) {
	SolidBrush dark(Color(255,24,21,17)), bone(Color(255,255,240,193));
	Cut(g,dark,{{2,2},{17,0},{18,15},{11,22},{2,18}});
	Cut(g,bone,{{4,3},{15,2},{15,15},{10,19},{4,16}});
	g.FillRectangle(&dark,9,5,2,10);
}
} // namespace

void Aftermath(Gdiplus::Graphics& g, Part part) {
	switch (part) {
	case Part::Shade: Skyline(g); break;
	case Part::Emblem: Crow(g); break;
	case Part::Hover: ActiveTape(g); break;
	case Part::Glint: {
		Gdiplus::SolidBrush chalk(Gdiplus::Color(132,255,248,186));
		Cut(g,chalk,{{5,6},{95,2},{65,4},{121,4},{91,9},{119,9},{84,14},{32,11},{60,9}});
		Cut(g,chalk,{{17,23},{78,17},{58,22},{116,19},{83,26},{10,30},{33,25}});
		break;
	}
	case Part::Row: case Part::Danger: case Part::Info:
	case Part::Mission: case Part::Slider: Paper(g,part); break;
	case Part::Track: case Part::Fill: Rule(g,part == Part::Fill); break;
	case Part::Thumb: Handle(g); break;
	default: break;
	}
}
} // namespace skesc::art
