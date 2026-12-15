#include "hud/signal/skeeto_signal_art.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <memory>

namespace signal_art {
namespace {
using namespace Gdiplus;

// The Source procedural material uses point sampling. Pack raster sizes
// independently instead of resampling a single large glyph in the game.
bool Pack(Atlas& a, float scale) {
	struct Shelf { int y, h, used; };
	Shelf rows[48]{};
	int count = 0, nextY = 2;
	auto place = [&](Region& r, int w, int h) {
		for (int i=0; i<count; ++i) {
			auto& row = rows[i];
			if (h > row.h || row.used+w+2 > a.width) continue;
			r = {row.used,row.y,w,h};
			row.used += w+2;
			return true;
		}
		if (count == _countof(rows) || nextY+h+2 > a.height || w+4 > a.width) return false;
		rows[count++] = {nextY,h,w+4};
		r = {2,nextY,w,h};
		nextY += h+2;
		return true;
	};
	auto px = [scale](int v) { return int(v*scale+.5f); };
	for (int i=0; i<Count; ++i) {
		const auto size = sizes[i];
		const bool fixed = i == Shade || i == Glow;
		if (!place(a.marks[i],fixed ? size.w : px(size.w),fixed ? size.h : px(size.h))) return false;
	}
	for (int h : heights) {
		for (auto& d : a.numbers[h])
			if (!place(d,px((h*3+2)/4),px(h))) return false;
	}
	return place(a.colon,px(7),px(20)) && place(a.dash,px(13),px(22));
}

void Fit(Graphics& g, Region r, int w, int h) {
	Matrix m(float(r.w)/w,0,0,float(r.h)/h,float(r.x),float(r.y));
	g.SetTransform(&m);
}

// Outline master for the counter face. All figures share a 56 x 96 body,
// a 1:6 rake and a fixed advance. Cut counters remain open at small sizes.
bool Figures(Graphics& target, BYTE* data, const Atlas& a) {
	// One reusable supersampled tile. Resolve the alpha mask only, keeping
	// white RGB even at transparent counter edges for tinting by Surface.
	constexpr int ss = 4;
	const int pitch = ss*a.numbers[70][0].w, rows = ss*a.numbers[70][0].h;
	std::unique_ptr<BYTE[]> tile(new (std::nothrow) BYTE[pitch*rows*4]);
	if (!tile) return false;
	Bitmap bitmap(pitch,rows,pitch*4,PixelFormat32bppARGB,tile.get());
	Graphics g(&bitmap);
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	SolidBrush ink(Color::White), hole(Color(0, 255, 255, 255));
	g.SetCompositingMode(CompositingModeSourceCopy);
	auto poly = [&](std::initializer_list<Point> p, bool cut = false) {
		g.FillPolygon(cut ? &hole : &ink, p.begin(), int(p.size()));
	};
	for (int h : heights) for (int i = 0; i < 10; ++i) {
		const auto r = a.numbers[h][i];
		const float sx = ss*r.w/72.f, sy = ss*r.h/96.f;
		g.ResetTransform();
		g.SetClip(Rect(0,0,ss*r.w,ss*r.h));
		g.FillRectangle(&hole,0,0,ss*r.w,ss*r.h);
		Matrix m(sx,0,-sx/6,sy,16*sx,0.f);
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
		g.Flush(FlushIntentionSync);
		if (g.GetLastStatus() != Ok) return false;
		for (int y=0; y<r.h; ++y) for (int x=0; x<r.w; ++x) {
			int sum = 0;
			for (int j=0; j<ss; ++j) {
				const BYTE* p = tile.get()+4*((ss*y+j)*pitch+ss*x)+3;
				for (int k=0; k<ss; ++k) sum += p[4*k];
			}
			auto dst = data+4*((r.y+y)*a.width+r.x+x);
			dst[0] = dst[1] = dst[2] = 255;
			dst[3] = BYTE((sum+ss*ss/2)/(ss*ss));
		}
	}
	target.SetCompositingMode(CompositingModeSourceCopy);
	Fit(target,a.colon,34,96);
	target.FillRectangle(&ink,12,20,20,20);
	target.FillRectangle(&ink,2,60,20,20);
	target.ResetTransform();
	target.FillRectangle(&ink,a.dash.x,a.dash.y+a.dash.h*2/5,a.dash.w,a.dash.h/5);
	return true;
}

// Fixed Latin legends are part of the artwork. A game font override can still
// style campaign and player names without changing the size of these labels.
bool Legends(Graphics& g, const Atlas& a) {
	FontFamily family(L"Arial");
	SolidBrush ink(Color::White);
	const wchar_t* names[] = {L"U/S",L"SI",L"TANK",L"WITCH",
		L"ELIMS",L"DIRECTOR",L"BUILD UP",L"SUSTAIN PEAK",L"PEAK FADE",L"RELAX"};
	static_assert(_countof(names) == Relax-Unit+1);
	for (int i=0; i<_countof(names); ++i) {
		GraphicsPath path;
		if (path.AddString(names[i],-1,&family,FontStyleBoldItalic,64.f,PointF(0,0),
			StringFormat::GenericTypographic()) != Ok) return false;
		RectF bounds{};
		if (path.GetBounds(&bounds) != Ok || bounds.Width <= 0 || bounds.Height <= 0) return false;
		const auto r = a.marks[Unit+i];
		const float sx = r.w/bounds.Width, sy = r.h/bounds.Height;
		Matrix m(sx,0,0,sy,r.x-bounds.X*sx,r.y-bounds.Y*sy);
		g.SetTransform(&m);
		if (g.FillPath(&ink,&path) != Ok) return false;
	}
	g.ResetTransform();
	return true;
}

void Symbols(Graphics& g, const Atlas& a) {
	SolidBrush ink(Color::White), hole(Color(0, 255, 255, 255));
	Pen line(Color::White, 7);
	auto at = [&](Mark key, int w=96) { Fit(g,a.marks[key],w,96); };
	auto path = [&](std::initializer_list<Point> p, bool cut = false) {
		g.FillPolygon(cut ? &hole : &ink, p.begin(), int(p.size()));
	};
	at(Pulse,148);
	const int heights[] = {12,26,16,44,32,68,96,52,26,38,20,12};
	for (int i = 0; i < 12; ++i) g.FillRectangle(&ink, i*12+4, 48-heights[i]/2, 8, heights[i]);
	at(Clock);
	g.DrawEllipse(&line, 6, 8, 84, 84);
	g.DrawLine(&line, 48, 18, 48, 51);
	g.DrawLine(&line, 46, 49, 68, 62);
	at(Cross);
	path({{38,4},{66,4},{61,34},{93,34},{88,62},{56,62},{51,92},{23,92},
		{28,62},{1,62},{6,34},{33,34}});
	for (Mark key : {Skull,Toast,Feed,Dead}) {
		at(key,104);
		path({{11,32},{21,15},{42,7},{65,10},{78,21},{99,1},{83,31},{86,49},{79,67},
			{66,69},{61,88},{53,91},{53,78},{48,93},{41,93},{40,78},{36,91},{28,87},
			{26,70},{13,65},{6,51}});
		path({{14,35},{40,46},{34,58},{21,56},{15,49}}, true);
		path({{52,46},{77,34},{73,52},{61,58},{53,55}}, true);
		path({{45,55},{38,69},{51,68}}, true);
		path({{66,11},{55,29},{70,23},{52,40},{57,28}}, true);
	}
	at(Tank,124);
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
	at(Chevron);
	path({{7,37},{55,37},{55,16},{93,48},{55,80},{55,59},{7,59}});
	at(Pill,88);
	g.TranslateTransform(44, 48);
	g.RotateTransform(37);
	g.DrawArc(&line, -20, -42, 40, 40, 180, 180);
	g.DrawLine(&line, -20, -22, -20, 22);
	g.DrawLine(&line, 20, -22, 20, 22);
	g.FillRectangle(&ink, -22, 1, 44, 21);
	g.FillEllipse(&ink, -22, 4, 44, 42);
	for (Mark key : {Slash,Divider,Tick}) {
		at(key,42);
		path({{32,0},{42,0},{10,96},{0,96}});
	}
	g.ResetTransform();
}

// Distance across a single pixel approximates area coverage at each sloped
// edge. Keep a constant rake and stroke across all five inventory slots.
float coverage(float d) { return std::clamp(d+.5f,0.f,1.f); }

void Finishes(BYTE* data, const Atlas& a, float scale) {
	for (Mark key : {Shade,Glow,Plate,Edge,Secondary,SecondaryEdge,Item,ItemEdge,
		Speed,Accent,Badge,Bar,Stripes,Rail,Life,Buffer,Track,Dots,ArcBase,ArcFill,Rhythm}) {
		const auto r = a.marks[key];
		const float skew = key >= Speed || key == Badge ? .34f : .245f;
		const float stroke = (std::max)(1.f,1.25f*scale);
		const float period = (key == Speed ? 7.f : 6.f)*scale;
		for (int y=0; y<r.h; ++y) {
			const float py = y+.5f, v = py/r.h;
			BYTE* p = data + 4*((r.y+y)*a.width+r.x);
			for (int x=0; x<r.w; ++x, p+=4) {
				const float px = x+.5f, u = px/r.w;
				const float along = px+skew*py;
				const float d = (std::min)(along-skew*r.h,r.w-along);
				const float side = coverage(d);
				const float edge = (std::min)(d,(std::min)(py,r.h-py));
				float alpha = side, luma = 255;
				switch (key) {
				case Dots: {
					const float dx = fmodf(px,period)-period*.5f;
					const float dy = fmodf(py,period)-period*.5f;
					alpha = coverage(scale*1.32f-sqrtf(dx*dx+dy*dy))*(1-u)*(1-v);
					break;
				}
				case ArcBase: case ArcFill: {
					// Radius 68, centered on the reticle. Cut three narrow
					// registration marks in the outer edge at quarter intervals.
					const float dx = px+50*scale, dy = py-r.h*.5f;
					const float radial = sqrtf(dx*dx+dy*dy)-68*scale;
					const float end = r.h*.5f-fabsf(dy);
					if (key == ArcBase) {
						alpha = coverage(3.65f*scale-fabsf(radial));
					} else {
						const float notch = fabsf(fmodf(py+r.h/8.f,r.h/4.f)-r.h/8.f);
						alpha = coverage(2.3f*scale-fabsf(radial))*coverage(end-scale);
						alpha *= 1-coverage(scale-notch)*coverage(radial+.35f*scale);
						luma = 255-34*v;
					}
					break;
				}
				case Shade: {
					const float m = (std::max)(0.f,(u-.58f)/.42f);
					const float n = (std::max)(0.f,(v-.56f)/.44f);
					alpha = (1-m*m*(3-2*m))*(1-n*n*(3-2*n));
					break;
				}
				case Glow:
					alpha = 16*u*(1-u)*v*(1-v);
					alpha *= alpha;
					break;
				case Edge: case SecondaryEdge: case ItemEdge:
					alpha = side-coverage(edge-stroke);
					break;
				case Plate: case Secondary: case Item:
					alpha *= .72f+.28f*v;
					break;
				case Rail: case Track:
					alpha = .34f*side - .22f*coverage(edge-.85f*stroke);
					break;
				case Bar: case Life:
					luma = 195+46*u+14*(1-v);
					break;
				case Speed: case Stripes: case Buffer: case Accent: case Rhythm: {
					const float offset = fmodf(along,period);
					const float half = period*(key == Speed ? .18f : .26f);
					alpha *= coverage(half-fabsf(offset-period*.5f));
					break;
				}
				default: break;
				}
				p[0] = p[1] = p[2] = BYTE(luma);
				p[3] = BYTE(255*alpha+.5f);
			}
		}
	}
}

bool Bake(BYTE* data, const Atlas& a) {
	XhairGdiplusInit();
	XhairGdiBorrow borrow;
	if (!borrow.live) return false;
	Bitmap bitmap(a.width,a.height,4*a.width,PixelFormat32bppARGB,data);
	if (bitmap.GetLastStatus() != Ok) return false;
	Graphics g(&bitmap);
	if (g.GetLastStatus() != Ok || g.Clear(Color(0,255,255,255)) != Ok) return false;
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	g.Flush(FlushIntentionSync);
	if (!Figures(g,data,a)) return false;
	Symbols(g,a);
	if (!Legends(g,a)) return false;
	g.Flush(FlushIntentionSync);
	return g.GetLastStatus() == Ok;
}

bool Upload(const Atlas& a, BYTE* data) {
	__try {
		SurfSetTextureRGBA(a.id,data,a.width,a.height,1);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	int w, h;
	return SurfTryTextureSize(a.id,&w,&h) && w == a.width && h == a.height;
}
} // namespace

const Atlas* Acquire(float requested) {
	static Atlas a{};
	static int ids[] = {-1,-1};
	static float lastScale = 0;
	static int epoch = -1;
	static void* surface = nullptr;
	static bool ready = false;
	const float scale = std::clamp(requested,.5f,2.25f);
	const int current = SurfUiFontEpoch();
	if (surface == g_surf && epoch == current && scale == lastScale) return ready ? &a : nullptr;
	if (surface != g_surf) ids[0] = ids[1] = -1;
	surface = g_surf;
	epoch = current;
	lastScale = scale;
	ready = false;
	const auto factory = SurfFindRgbaTextureFactory();
	if (!factory.create) return nullptr;
	// Source procedural texture IDs cannot grow after their first upload.
	// Keep one per supported POT size across mode and UI resets.
	const int large = scale > 1.6f;
	a.width = large ? 2048 : 1024;
	a.height = 1024;
	if (!Pack(a,scale)) return nullptr;
	std::unique_ptr<BYTE[]> pixels(new (std::nothrow) BYTE[a.width*a.height*4]);
	if (!pixels || !Bake(pixels.get(),a)) return nullptr;
	Finishes(pixels.get(),a,scale);
	if (ids[large] < 0) ids[large] = factory.create(factory.surface,true);
	a.id = ids[large];
	ready = a.id >= 0 && Upload(a,pixels.get());
	return ready ? &a : nullptr;
}
} // namespace signal_art
