#include "hud/signal/skeeto_signal_art.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <gdiplus.h>
#include <initializer_list>
#include <memory>

namespace signal_art {
namespace {
using namespace Gdiplus;

// Outline master for the counter face. All figures share a 56 x 96 body,
// a 1:6 rake and a fixed advance. Cut counters remain open at small sizes.
void Figures(Graphics& g) {
	SolidBrush ink(Color::White), hole(Color(0, 255, 255, 255));
	g.SetCompositingMode(CompositingModeSourceCopy);
	auto poly = [&](std::initializer_list<Point> p, bool cut = false) {
		g.FillPolygon(cut ? &hole : &ink, p.begin(), int(p.size()));
	};
	for (int i = 0; i < 10; ++i) {
		const Region r = Digit(i);
		Matrix m(1, 0, -1.f/6, 1, float(r.x + 16), float(r.y));
		g.SetTransform(&m);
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
	g.ResetTransform();
	g.TranslateTransform(float(Slash.x), 4);
	poly({{32,0},{42,0},{10,96},{0,96}});
	g.ResetTransform();
	g.FillRectangle(&ink, Colon.x + 12, 24, 18, 18);
	g.FillRectangle(&ink, Colon.x + 4, 64, 18, 18);
	g.FillRectangle(&ink, Dash.x + 6, 44, 46, 13);
}

void Symbols(Graphics& g) {
	SolidBrush ink(Color::White), hole(Color(0, 255, 255, 255));
	Pen line(Color::White, 7);
	auto at = [&](Region r) { g.ResetTransform(); g.TranslateTransform(float(r.x), float(r.y)); };
	auto path = [&](std::initializer_list<Point> p, bool cut = false) {
		g.FillPolygon(cut ? &hole : &ink, p.begin(), int(p.size()));
	};
	at(Pulse);
	const int heights[] = {12,26,16,44,32,68,96,52,26,38,20,12};
	for (int i = 0; i < 12; ++i) g.FillRectangle(&ink, i*12+4, 48-heights[i]/2, 8, heights[i]);
	at(Clock);
	g.DrawEllipse(&line, 6, 8, 84, 84);
	g.DrawLine(&line, 48, 18, 48, 51);
	g.DrawLine(&line, 46, 49, 68, 62);
	at(Cross);
	path({{38,4},{66,4},{61,34},{93,34},{88,62},{56,62},{51,92},{23,92},
		{28,62},{1,62},{6,34},{33,34}});
	at(Skull);
	path({{11,32},{21,15},{42,7},{65,10},{78,21},{99,1},{83,31},{86,49},{79,67},
		{66,69},{61,88},{53,91},{53,78},{48,93},{41,93},{40,78},{36,91},{28,87},
		{26,70},{13,65},{6,51}});
	path({{14,35},{40,46},{34,58},{21,56},{15,49}}, true);
	path({{52,46},{77,34},{73,52},{61,58},{53,55}}, true);
	path({{45,55},{38,69},{51,68}}, true);
	path({{66,11},{55,29},{70,23},{52,40},{57,28}}, true);
	at(Tank);
	path({{1,75},{5,44},{22,19},{43,10},{52,21},{71,21},{82,10},{102,18},{119,43},
		{123,77},{111,88},{96,86},{90,69},{95,55},{83,47},{78,73},{87,90},{68,89},
		{62,75},{56,89},{37,90},{46,73},{41,47},{29,56},{34,69},{26,87},{11,88}});
	path({{51,10},{57,4},{69,5},{73,11},{70,25},{62,29},{52,24}});
	path({{43,21},{63,33},{82,21},{72,33},{60,37}}, true);
	path({{18,36},{32,30},{20,44},{11,55}}, true);
	path({{94,30},{110,40},{114,59}}, true);
	at(Witch);
	path({{4,94},{14,59},{19,25},{30,9},{49,3},{65,10},{78,28},{81,56},{94,94},
		{77,71},{72,53},{75,90},{62,66},{49,76},{34,65},{23,91},{26,54},{15,83}});
	path({{32,31},{32,54},{47,69},{59,58},{65,37},{55,49},{58,22},{47,53},{45,29},
		{36,46}}, true);
	path({{37,47},{45,52},{38,52}});
	path({{53,52},{61,47},{58,53}});
	at(Diamond);
	Point diamond[] = {{48,7},{89,48},{48,89},{7,48}};
	g.DrawPolygon(&line, diamond, 4);
	at(Chevron);
	path({{7,37},{55,37},{55,16},{93,48},{55,80},{55,59},{7,59}});
	at(Pill);
	g.TranslateTransform(44, 48);
	g.RotateTransform(37);
	g.DrawArc(&line, -20, -42, 40, 40, 180, 180);
	g.DrawLine(&line, -20, -22, -20, 22);
	g.DrawLine(&line, 20, -22, 20, 22);
	g.FillRectangle(&ink, -22, 1, 44, 21);
	g.FillEllipse(&ink, -22, 4, 44, 42);
	at(Tile);
	path({{25,1},{155,1},{131,95},{1,95}});
	at(Rim);
	Pen rim(Color::White, 3);
	Point outline[] = {{26,2},{153,2},{130,94},{3,94}};
	g.DrawPolygon(&rim, outline, 4);
	at(Badge);
	path({{21,0},{124,0},{103,96},{0,96}});
	g.ResetTransform();
}

// Greyscale RGB permits tinting in Surface. Separate coverage from luminance
// so empty texels never produce a black fringe on a filtered sprite.
void Finishes(BYTE* data) {
	auto pixel = [&](Region r, int x, int y, int value, int alpha) {
		BYTE* p = data + 4 * ((y+r.y)*Width + x+r.x);
		p[0] = p[1] = p[2] = BYTE(value);
		p[3] = BYTE(alpha);
	};
	for (int y = 0; y < Bar.h; ++y) for (int x = 0; x < Bar.w; ++x) {
		const int u = x + y/2;
		const bool inside = u >= 13 && u < Bar.w;
		const int lum = y < 2 ? 255 : 216 + 39*x/Bar.w;
		pixel(Bar,x,y,lum,inside ? 255 : 0);
		pixel(Stripes,x,y,255,inside && u%12 < 6 ? 255 : 0);
		const bool edge = y < 2 || y >= Bar.h-2 || u < 16 || u >= Bar.w-3;
		pixel(Rail,x,y,255,inside ? (edge ? 108 : 31) : 0);
	}
	for (Region r : {Shade, Dots, Glow}) {
		for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x) {
			const float u = float(x)/r.w, v = float(y)/r.h;
			float a = 1.f - u*u*u*u;
			if (r.x == Dots.x) {
				const int dx = x%6 - 3, dy = y%6 - 3;
				a = dx*dx + dy*dy <= 2 ? (1-u)*(1-v) : 0;
			} else if (r.x == Glow.x) {
				a = 16*u*(1-u)*v*(1-v);
				a *= a;
			} else {
				a *= 1 - v*v*v*v*v;
			}
			pixel(r,x,y,255,int(a*255));
		}
	}
}

bool Bake(BYTE* data) {
	XhairGdiplusInit();
	XhairGdiBorrow borrow;
	if (!borrow.live) return false;
	Bitmap bitmap(Width, Height, 4*Width, PixelFormat32bppARGB, data);
	if (bitmap.GetLastStatus() != Ok) return false;
	Graphics g(&bitmap);
	if (g.GetLastStatus() != Ok || g.Clear(Color(0,255,255,255)) != Ok) return false;
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	Figures(g);
	Symbols(g);
	g.Flush(FlushIntentionSync);
	return g.GetLastStatus() == Ok;
}

bool Upload(int id, BYTE* data) {
	__try {
		SurfSetTextureRGBA(id, data, Width, Height, 1);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	int w, h;
	return SurfTryTextureSize(id, &w, &h) && w == Width && h == Height;
}
} // namespace

int Acquire() {
	static int id = -1, loaded = -1, epoch = -1;
	static void* surface = nullptr;
	const int current = SurfUiFontEpoch();
	if (surface == g_surf && epoch == current) return loaded;
	if (surface != g_surf) id = -1;
	surface = g_surf;
	epoch = current;
	loaded = -1;
	const auto factory = SurfFindRgbaTextureFactory();
	if (!factory.create) return -1;
	std::unique_ptr<BYTE[]> pixels(new (std::nothrow) BYTE[Width * Height * 4]);
	if (!pixels || !Bake(pixels.get())) return -1;
	Finishes(pixels.get());
	if (id < 0) id = factory.create(factory.surface, true);
	if (id >= 0 && Upload(id, pixels.get())) loaded = id;
	return loaded;
}
} // namespace signal_art
