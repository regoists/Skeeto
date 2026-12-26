#include "hud/suites/common/skeeto_suite_glyphs.h"
#include <array>
#include <cstring>
#include <memory>
#include <optional>

namespace hud_suite {
using namespace Gdiplus;

void Fit(Graphics& g, Region r, int w, int h) {
	Matrix m(float(r.w)/w,0,0,float(r.h)/h,float(r.x),float(r.y));
	g.SetTransform(&m);
}

// Outline master for the counter face. All figures share a 56 x 96 body,
// a 1:6 rake and a fixed advance. Cut counters remain open at small sizes.
bool BakeDigits(const SuiteArt& art, BYTE* data, int width, const DigitRow* sizes, int count) {
	// One reusable supersampled tile. Resolve the alpha mask only, keeping
	// white RGB even at transparent counter edges for tinting by Surface.
	constexpr int ss = 4;
	const int pitch = ss*sizes[0].glyphs[0].w, rows = ss*sizes[0].glyphs[0].h;
	std::unique_ptr<BYTE[]> tile(new (std::nothrow) BYTE[pitch*rows*4]);
	if (!tile) return false;
	Bitmap bitmap(pitch,rows,pitch*4,PixelFormat32bppARGB,tile.get());
	Graphics g(&bitmap);
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	SolidBrush ink(Color::White), hole(Color(0, 255, 255, 255));
	g.SetCompositingMode(CompositingModeSourceCopy);
	Pen line(Color::White, 7);
	const GlyphPainter painter{g,ink,hole,line};
	// Build the ten upright masters once per bake, then resolve at each pixel size.
	std::optional<std::array<GraphicsPath,10>> uprightDigits;
	RectF bounds[10]{};
	if (art.digitFamily) {
		uprightDigits.emplace();
		const int style=art.digitBold ? FontStyleBold : FontStyleRegular;
		FontFamily family(art.digitFamily), arial(L"Arial");
		const bool installed = family.GetLastStatus()==Ok && family.IsStyleAvailable(style);
		for (int i=0;i<10;++i) {
			const wchar_t ch = wchar_t(L'0'+i);
			// Winding keeps self-overlapping glyph strokes (Bahnschrift "4") solid;
			// Alternate would punch a transparent hole at the cross.
			(*uprightDigits)[i].SetFillMode(FillModeWinding);
			if ((*uprightDigits)[i].AddString(&ch,1,installed ? &family : &arial,
				installed ? style : FontStyleBold,96.f,PointF(0,0),
				StringFormat::GenericTypographic()) != Ok ||
				(*uprightDigits)[i].GetBounds(&bounds[i]) != Ok ||
				bounds[i].Width<=0 || bounds[i].Height<=0) return false;
		}
	}
	for (int row=0; row<count; ++row) for (int i = 0; i < 10; ++i) {
		const auto r = sizes[row].glyphs[i];
		const float sx = ss*r.w/72.f, sy = ss*r.h/96.f;
		// The previous glyph was flushed synchronously. Only alpha is sampled,
		// so clear the used rows of the scratch bitmap in one pass.
		std::memset(tile.get(),0,4*pitch*ss*r.h);
		g.ResetTransform();
		g.SetClip(Rect(0,0,ss*r.w,ss*r.h));
		Matrix m(sx,0,-sx/6,sy,16*sx,0.f);
		g.SetTransform(&m);
		if (art.digitFamily) {
			const auto& b = bounds[i];
			const float body = i==1 ? 40.f : 56.f;
			const float dx = sx*body/b.Width, dy = sy*96/b.Height;
			Matrix upright(dx,0,0,dy,(32-body/2)*sx-b.X*dx,-b.Y*dy);
			g.SetTransform(&upright);
			if (g.FillPath(&ink,&(*uprightDigits)[i]) != Ok) return false;
		} else art.figure(painter,i);
		g.Flush(FlushIntentionSync);
		if (g.GetLastStatus() != Ok) return false;
		for (int y=0; y<r.h; ++y) for (int x=0; x<r.w; ++x) {
			int sum = 0;
			for (int j=0; j<ss; ++j) {
				const BYTE* p = tile.get()+4*((ss*y+j)*pitch+ss*x)+3;
				for (int k=0; k<ss; ++k) sum += p[4*k];
			}
			auto dst = data+4*((r.y+y)*width+r.x+x);
			dst[0] = dst[1] = dst[2] = 255;
			dst[3] = BYTE((sum+ss*ss/2)/(ss*ss));
			if (art.digitGrain && sizes[row].height >= 30) {
				const unsigned grain = unsigned(x+31*y+137*i)*2654435761u;
				if ((grain>>24) < 10) dst[3] /= 2;
			}
		}
	}
	return true;
}

bool Figures(Graphics& target, BYTE* data, const Atlas& a) {
	DigitRow rows[_countof(heights)]{};
	for (int i=0; i<_countof(heights); ++i) rows[i] = {a.numbers[heights[i]],heights[i]};
	if (!BakeDigits(*a.art,data,a.width,rows,_countof(rows))) return false;
	SolidBrush ink(Color::White);
	target.SetCompositingMode(CompositingModeSourceCopy);
	Fit(target,a.colon,34,96);
	// Raked figures lean the colon with them; upright figures share one column.
	target.FillRectangle(&ink,a.art->colonTop,20,20,20);
	target.FillRectangle(&ink,a.art->colonBottom,60,20,20);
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
		if (path.AddString(names[i],-1,&family,a.art->italicLegends ? FontStyleBoldItalic : FontStyleBold,64.f,PointF(0,0),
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

void Profile(const GlyphPainter& p, bool reverse) {
	auto& [g,ink,hole,line] = p;
	GraphicsPath face;
	face.AddBezier(29,63,5,32,26,9,48,10);
	face.AddBezier(48,10,68,10,78,22,77,39);
	face.AddLine(77,39,88,55);
	face.AddLine(88,55,77,57);
	face.AddLine(77,57,73,75);
	face.AddLine(73,75,56,75);
	face.AddLine(56,75,56,87);
	face.AddLine(56,87,23,87);
	face.CloseFigure();
	g.FillPath(reverse ? &hole : &ink,&face);
	g.FillEllipse(reverse ? &ink : &hole,46,22,23,23);
}

void Path(const GlyphPainter& p, std::initializer_list<Point> points, bool cut) {
	p.g.FillPolygon(cut ? &p.hole : &p.ink, points.begin(), int(points.size()));
}

void Symbols(Graphics& g, const Atlas& a) {
	SolidBrush ink(Color::White), hole(Color(0, 255, 255, 255));
	Pen line(Color::White, 7);
	const GlyphPainter painter{g,ink,hole,line};
	auto at = [&](int key, int w=96) { Fit(g,a.marks[key],w,96); };
	auto path = [&](std::initializer_list<Point> p, bool cut = false) { Path(painter,p,cut); };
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
	at(Toast,104);
	path({{11,32},{21,15},{42,7},{65,10},{78,21},{99,1},{83,31},{86,49},{79,67},
		{66,69},{61,88},{53,91},{53,78},{48,93},{41,93},{40,78},{36,91},{28,87},
		{26,70},{13,65},{6,51}});
	path({{14,35},{40,46},{34,58},{21,56},{15,49}}, true);
	path({{52,46},{77,34},{73,52},{61,58},{53,55}}, true);
	path({{45,55},{38,69},{51,68}}, true);
	path({{66,11},{55,29},{70,23},{52,40},{57,28}}, true);
	// Death marks stay a readable "out" sign. Orbit already rings the
	// portrait, so another ring reads as a spinner.
	at(Dead,104);
	g.SetCompositingMode(CompositingModeSourceCopy);
	a.art->deadMark(painter);
	g.SetCompositingMode(CompositingModeSourceOver);
	// A head in profile with a punched temple stays legible even when the
	// entire mark is only 16 pixels wide. Each suite has its own silhouette.
	at(Feed);
	a.art->feedHead(painter);

	// Native-size terminal artwork. Only the flat interior of a rail is
	// extended by the renderer, so the cut edges stay sharp.
	at(FeedWing,192);
	a.art->feedWing(painter);
	// All suites share the same threat silhouettes. Suite identity is color.
	at(Biohazard,100);
	Point hunter[]={{50,4},{52,8},{53,6},{54,7},{53,12},{49,22},{53,23},{56,25},
		{61,21},{64,23},{66,24},{65,29},{61,33},{63,36},{63,39},{71,41},{78,37},
		{76,39},{77,40},{79,40},{76,41},{77,44},{70,44},{64,45},{56,45},{54,46},
		{51,50},{49,55},{52,56},{55,63},{57,64},{56,71},{52,74},{39,74},{37,76},
		{35,81},{33,82},{32,79},{32,71},{42,69},{47,66},{39,60},{31,71},{23,74},
		{21,78},{19,79},{18,85},{16,88},{14,86},{13,84},{16,76},{21,71},{22,68},
		{28,64},{33,51},{33,48},{42,33},{47,28},{47,27},{44,25},{43,20},{51,12},{49,7}};
	g.FillPolygon(&ink,hunter,_countof(hunter));
	at(Tank,108);
	Point body[]={{49,24},{53,24},{59,33},{66,40},{57,52},{48,58},{45,62},{44,71},
		{47,77},{47,80},{53,85},{54,91},{52,91},{51,88},{43,80},{41,77},{37,77},
		{29,80},{25,86},{23,89},{19,91},{18,90},{20,88},{22,83},{27,76},{32,72},
		{32,71},{30,69},{29,66},{28,64},{28,61},{25,56},{22,53},{18,53},{11,50},
		{9,48},{7,46},{8,41},{16,34},{18,30},{23,26},{25,25},{28,28},{25,29},
		{25,31},{18,41},{22,46},{25,47},{29,45},{33,47},{36,45},{40,47},{42,46},
		{47,47},{50,42},{54,39},{54,35},{51,34},{46,29},{49,26},{46,24}};
	Point rock[]={{60,4},{97,10},{100,14},{96,23},{90,28},{81,28},{54,12},{56,6}};
	g.FillPolygon(&ink,body,_countof(body));
	g.FillPolygon(&ink,rock,_countof(rock));
	at(Claws,101);
	Point witch[]={{38,4},{43,6},{58,6},{71,14},{73,24},{70,18},{69,25},{67,22},
		{63,25},{63,28},{68,31},{74,26},{77,31},{78,39},{59,62},{64,68},
		{72,85},{73,91},{58,90},{67,85},{63,77},{63,85},{49,87},{58,81},
		{48,58},{60,39},{64,35},{63,25},{55,20},{53,24},{55,15},{56,18},
		{59,18},{62,16},{62,13},{58,9},{49,8},{52,11},{47,11},{49,24},
		{47,11},{42,11},{46,16},{38,11},{49,31},{44,25},{38,25},{34,21},
		{37,26},{42,28},{35,27},{35,29},{41,30},{36,29},{36,31},{41,32},
		{35,32},{32,29},{29,20},{31,17},{32,23},{33,17},{34,20},{35,19},
		{35,16},{29,14},{26,11},{28,17},{22,11},{26,11},{24,5},{28,8},
		{29,5},{35,8},{37,5},{32,5},{38,5}};
	g.FillPolygon(&ink,witch,_countof(witch));
	g.ResetTransform();
	g.SetCompositingMode(CompositingModeSourceCopy);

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
	for (int key : {Slash,Divider,Tick}) {
		at(key,42);
		path({{32,0},{42,0},{10,96},{0,96}});
	}
	g.ResetTransform();
}

float BrushCoverage(int x, int y, float u, float v) {
	const unsigned row = unsigned(y)*2246822519u;
	const unsigned grain = (row+unsigned(x)*3266489917u) ^ (row>>13);
	const float lip = .012f + .086f*((row>>24)/255.f);
	const float edge = (std::min)(u,1-u)-lip;
	const float bristle = (std::min)(v,1-v)-.045f*((grain>>24)/255.f);
	return std::clamp(48.f*(std::min)(edge,bristle)+.45f,0.f,1.f)
		* ((grain&255)<13 ? .52f : 1.f);
}

// Shared rails, shades and dot fields. A suite may reshape them with finish().
void Finishes(BYTE* data, const Atlas& a, float scale) {
	for (int key : {Shade,Glow,Speed,Accent,Badge,Bar,Stripes,Rail,Life,Buffer,Track,Dots,Rhythm}) {
		if (!a.marks[key].w) continue;
		const auto r = a.marks[key];
		const float skew = .34f;
		const float stroke = (std::max)(1.f,1.25f*scale);
		const float period = (key == Speed ? 7.f : 6.f)*scale;
		MaskPixels(data,a,r,skew,[&](const MaskTexel& t,float& alpha,float& luma) {
			const float px=t.px, py=t.py, u=t.u, v=t.v, along=t.along, side=t.side, edge=t.edge;
			switch (key) {
				case Dots: {
					const float dx = MarkPhase(px,period)-period*.5f;
					const float dy = MarkPhase(py,period)-period*.5f;
					alpha = coverage(scale*1.32f-sqrtf(dx*dx+dy*dy))*(1-u)*(1-v);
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
				case Rail: case Track:
					alpha = .34f*side - .22f*coverage(edge-.85f*stroke);
					break;
				case Bar: case Life:
					luma = 195+46*u+14*(1-v);
					break;
				case Speed: case Stripes: case Buffer: case Accent: case Rhythm: {
					const float offset = MarkPhase(along,period);
					const float half = period*(key == Speed ? .18f : .26f);
					alpha *= coverage(half-fabsf(offset-period*.5f));
					break;
				}
				default: break;
			}
			if (a.art->finish) a.art->finish(key,t.x,t.y,u,v,r.h,alpha,luma);
		});
	}
}

// Three aligned masks per gauge. Only the live mask is cropped at draw time.
void AmmoArt(BYTE* data, const Atlas& a) {
	const auto base=a.marks[ArcBase], fill=a.marks[ArcFill], detail=a.marks[ArcDetail];
	const Size size=a.art->gauge;
	const float scale=float(base.h)/size.h;
	auto mask=[&](Region r,int x,int y,float alpha) {
		BYTE* p=data+4*((r.y+y)*a.width+r.x+x);
		p[0]=p[1]=p[2]=255;
		p[3]=BYTE(255*std::clamp(alpha,0.f,1.f)+.5f);
	};
	for (int j=0;j<base.h;++j) {
		const float v=(j+.5f)/base.h, y=v*size.h;
		const float cursor=a.art->gaugePointerX(v);
		for (int i=0;i<base.w;++i) {
			const float u=(i+.5f)/base.w, x=u*size.w;
			float bed=0,live=0,trim=0;
			a.art->gaugeTexel({i,j,u,v,x,y,cursor,scale},bed,live,trim);
			mask(base,i,j,bed);
			mask(fill,i,j,live);
			mask(detail,i,j,trim);
		}
	}
}

void ColorMark(BYTE* data, const Atlas& a, int key, unsigned (*sample)(float x, float y)) {
	const Region r=a.marks[key];
	const Size size=MarkSize(*a.art,key);
	for (int j=0;j<r.h;++j) for (int i=0;i<r.w;++i) {
		int red=0,green=0,blue=0,count=0;
		for (int sy=0;sy<4;++sy) for (int sx=0;sx<4;++sx) {
			const float x=((i+.125f+.25f*sx)/r.w-.5f)*size.w;
			const float y=((j+.125f+.25f*sy)/r.h-.5f)*size.h;
			const unsigned c=sample(x,y);
			if (c) { red+=c>>16; green+=(c>>8)&255; blue+=c&255; ++count; }
		}
		BYTE* p=data+4*((r.y+j)*a.width+r.x+i);
		if (count) {
			p[0]=BYTE(red/count); p[1]=BYTE(green/count); p[2]=BYTE(blue/count);
		}
		p[3]=BYTE((255*count+8)/16);
	}
}
}
