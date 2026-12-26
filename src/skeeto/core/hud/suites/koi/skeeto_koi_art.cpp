#include "hud/suites/koi/skeeto_koi_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_glyphs.h"

namespace hud_suite::koi_suite {
using namespace Gdiplus;
namespace {
void deadMark(const GlyphPainter& p) {
	auto path = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	path({{18,14},{32,10},{86,72},{74,86},{62,78},{16,24}});
	path({{74,10},{88,16},{86,28},{32,86},{18,80},{16,68}});
}

void feedHead(const GlyphPainter& p) {
	auto& g = p.g;
	auto path = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	// Reverse-cut vermilion chop with a chipped corner.
	path({{4,12},{15,5},{83,2},{93,10},{91,59},{85,64},{92,66},{90,88},
		{69,92},{11,94},{3,83}});
	g.TranslateTransform(6,5);
	g.ScaleTransform(.87f,.87f);
	Profile(p,true);
}

void feedWing(const GlyphPainter& p) {
	auto& g = p.g;
	auto& ink = p.ink;
	auto path = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	Pen silk(Color::White,4),hair(Color::White,2);
	g.DrawBezier(&silk,3,65,63,76,94,13,145,33);
	g.DrawBezier(&hair,17,75,84,69,109,13,178,52);
	g.DrawBezier(&hair,1,56,42,68,94,19,112,20);
	path({{66,42},{52,42},{38,23},{57,28}});
	path({{93,58},{104,75},{124,79},{110,63}});
	g.FillEllipse(&ink,151,23,9,9);
}

// Original curved koi. All paths are in the same 160 x 156 design space.
// Paint back to front once on atlas creation, including fin rays and scale details.
void vectorPlates(Graphics& g, const Atlas& a) {
	const auto r=a.marks[KoiFish];
	Fit(g,r,160,156);
	g.SetClip(Rect(0,0,160,156));
	g.SetCompositingMode(CompositingModeSourceOver);
	const Color black(255,29,23,24), gold(255,255,205,110), red(255,226,45,22),
		orange(255,255,102,28), silk(255,255,245,215), grey(255,187,181,161);
	using Curve=std::initializer_list<Point>;
	auto wash=[&](Color color, Curve points) {
		GraphicsPath path;
		path.AddBeziers(points.begin(),int(points.size()));
		SolidBrush brush(color);
		g.FillPath(&brush,&path);
	};
	auto stroke=[&](Color color,float width,Curve points) {
		Pen pen(color,width);
		g.DrawBeziers(&pen,points.begin(),int(points.size()));
	};
	auto spot=[&](Color color,int x,int y,int d) {
		SolidBrush brush(color);
		g.FillEllipse(&brush,x-d/2,y-d/2,d,d);
	};
	// Breaking wave, spray and two ribbons of tail.
	stroke(gold,1.6f,{{18,113},{-5,58},{32,15},{71,22}});
	stroke(silk,3,{{14,90},{12,45},{54,20},{79,28}});
	stroke(gold,1,{{16,99},{19,134},{57,148},{88,144}});
	for (auto p : {Point(9,106),Point(19,120),Point(22,39),Point(52,13),Point(112,55),Point(139,84)}) {
		spot(gold,p.X,p.Y,5);
		spot(silk,p.X+5,p.Y-6,2);
	}
	wash(silk,{{71,40},{91,23},{83,3},{143,8},{119,12},{123,29},{102,32},
		{126,33},{125,43},{151,32},{134,65},{103,36},{77,50}});
	wash(orange,{{82,40},{104,19},{94,13},{129,10},{106,17},{126,24},{82,40}});
	wash(red,{{81,41},{113,30},{125,51},{145,37},{127,56},{101,35},{81,46}});
	for (int i=0;i<4;++i) {
		stroke(black,.9f,{{81,42},{102,27},{96+i*6,19+i*3},{126+i*2,10}});
		stroke(gold,1,{{84,43},{108,29+i*3},{121,54+i*2},{141,39}});
	}
	// Pectoral fins.
	wash(silk,{{67,98},{65,70},{94,73},{101,53},{117,78},{84,93},{93,100}});
	wash(silk,{{93,120},{95,142},{62,155},{32,149},{50,126},{64,124},{65,110}});
	for (int i=0;i<6;++i) {
		stroke(i%2 ? grey : orange,1.4f,{{80,102},{76+i*3,80},{92+i*3,80},{100,60}});
		stroke(i%2 ? grey : orange,1.4f,{{82,126},{74,126+i*4},{55,126+i*4},{40,147}});
	}
	// The dark outer contour is visible on snow as well as against a dark map.
	Curve body={{142,103},{140,121},{104,139},{75,130},{15,113},{5,47},{70,39},
		{82,38},{88,32},{94,33},{87,45},{64,47},{62,65},
		{60,86},{91,91},{108,91},{125,90},{141,95},{142,103}};
	stroke(black,4,body);
	wash(silk,body);
	wash(grey,{{138,111},{93,146},{27,107},{35,70},{17,111},{101,161},{138,111}});
	wash(orange,{{81,41},{56,48},{47,53},{45,68},{36,74},{46,84},{39,88},
		{28,74},{28,48},{81,41}});
	wash(red,{{55,61},{44,80},{72,83},{64,95},{86,86},{105,98},{89,109},
		{102,130},{72,126},{65,117},{39,105},{41,74},{55,61}});
	wash(black,{{29,85},{52,82},{40,103},{65,100},{73,112},{59,108},{70,122},
		{44,114},{34,99},{29,85}});
	wash(black,{{40,61},{42,48},{53,49},{68,43},{56,55},{60,66},{52,73},
		{45,69},{49,59},{40,61}});
	for(int col=0;col<6;++col) for(int row=0;row<3;++row) {
		const int x=47+7*col+row%2*3,y=82+col*4+row*6;
		stroke(Color(193,255,213,136),1.f,{{x+1,y-3},{x-7,y-3},{x-7,y+4},{x-2,y+4}});
	}
	stroke(black,1.4f,{{101,94},{92,105},{96,119},{108,126}});
	wash(red,{{107,95},{119,87},{122,102},{134,105},{125,110},{128,117},{114,116},
		{101,115},{101,103},{107,95}});
	spot(black,79,94,6);
	spot(black,88,100,4);
	spot(black,123,98,6);
	spot(gold,125,117,11);
	spot(black,125,117,8);
	spot(silk,126,116,3);
	stroke(black,1.5f,{{142,105},{138,104},{137,109},{135,110}});
	stroke(gold,1.4f,{{137,107},{158,114},{128,134},{155,128}});
	stroke(silk,1.2f,{{138,100},{149,97},{145,86},{154,84}});
	g.ResetClip();
	// A short shore break under the gauge. The darker engraved currents
	// are a separate plate, so their colour never obscures the live fill.
	Fit(g,a.marks[KoiSurf],312,54);
	g.SetClip(Rect(0,0,312,54));
	const Color sea(255,17,75,86),jade(255,44,151,156),foam(255,166,233,211);
	wash(sea,{{0,21},{69,10},{119,50},{210,24},{255,12},{280,33},{311,16},
		{282,52},{228,31},{174,46},{113,67},{36,27},{0,21}});
	wash(jade,{{9,22},{97,20},{144,57},{247,16},{277,3},{280,25},{309,17},
		{298,38},{259,26},{221,35},{130,56},{96,48},{9,22}});
	stroke(gold,2,{{0,21},{76,10},{163,60},{256,18}});
	stroke(foam,2,{{12,26},{82,28},{131,57},{224,28}});
	stroke(silk,1,{{83,40},{154,65},{254,15},{298,31}});
	stroke(gold,1.4f,{{140,52},{196,51},{207,33},{289,36}});
	// Curl and spray on the trailing end.
	wash(sea,{{157,41},{208,43},{235,25},{248,12},{270,-8},{293,5},{287,19},
		{274,10},{268,22},{282,23},{289,24},{303,22},{312,14},{294,43},{263,26},{237,33},
		{220,32},{183,45},{157,41}});
	wash(jade,{{208,36},{244,26},{244,8},{266,6},{256,13},{251,21},{263,26},
		{247,21},{230,37},{208,36}});
	stroke(foam,2,{{195,39},{250,31},{239,7},{272,6}});
	stroke(foam,1.2f,{{223,35},{251,32},{246,14},{261,10}});
	stroke(gold,1.4f,{{255,24},{246,10},{280,3},{268,14},{261,19},{277,37},{304,21}});
	wash(silk,{{211,32},{238,28},{244,1},{269,3},{283,1},{294,14},{285,21},
		{288,14},{282,12},{279,12},{283,14},{280,18},{278,17},
		{273,9},{271,18},{268,14},{263,5},{257,11},{256,14},
		{258,6},{250,13},{249,17},{242,17},{234,33},{211,32}});
	stroke(silk,2,{{267,17},{267,31},{301,28},{309,14}});
	for(auto p:{Point(242,11),Point(295,9),Point(237,17),Point(284,4),Point(300,17),
		Point(261,19),Point(270,8),Point(212,28),Point(121,48),Point(79,39)}) {
		spot(silk,p.X,p.Y,4);
		spot(gold,p.X+5,p.Y-4,2);
	}
	g.ResetClip();
	Fit(g,a.marks[KoiKnot],42,72);
	g.SetClip(Rect(0,0,42,72));
	stroke(gold,2,{{21,0},{18,24},{6,15},{7,11},{10,2},{33,36},{21,34},
		{9,36},{32,2},{35,11},{36,15},{24,24},{21,0}});
	wash(red,{{20,28},{25,34},{29,52},{24,70},{19,66},{21,65},{12,63},{16,54},{12,37},{20,28}});
	stroke(orange,2,{{21,32},{13,46},{22,57},{16,64}});
	stroke(gold,1,{{23,35},{27,48},{21,54},{25,66}});
	spot(gold,21,18,10);
	spot(red,21,18,6);
	stroke(gold,3,{{15,34},{18,36},{23,36},{26,34}});
	g.ResetClip();
	Fit(g,a.marks[KoiPetal],36,20);
	wash(Color::White,{{18,16},{13,13},{13,6},{18,0},{23,6},{23,13},{18,16}});
	wash(Color::White,{{14,16},{7,15},{5,9},{5,3},{10,4},{14,9},{14,16}});
	wash(Color::White,{{22,16},{29,15},{31,9},{31,3},{26,4},{22,9},{22,16}});
	wash(Color::White,{{0,12},{8,13},{10,18},{16,18},{10,21},{4,19},{0,12}});
	wash(Color::White,{{36,12},{28,13},{26,18},{20,18},{26,21},{32,19},{36,12}});
	g.ResetTransform();
}

// A dry brush edge follows the length of each stroke. The rail, seal and
// wake use the same grain so a cropped fill stays registered with its track.
void pixels(BYTE* data,const Atlas& a,float scale) {
	for (int key=KoiFish;key<=KoiStar;++key) {
		const auto r=a.marks[key];
		const auto size=MarkSize(*a.art,key);
		for (int j=0;j<r.h;++j) {
			BYTE* p=data+4*((r.y+j)*a.width+r.x);
			for (int i=0;i<r.w;++i,p+=4) {
				if (key<=KoiKnot) {
					std::swap(p[0],p[2]); // GDI+ BGRA to Surface RGBA
					continue;
				}
				const float u=(i+.5f)/r.w,v=(j+.5f)/r.h;
				const float x=u*size.w,y=(v-.5f)*size.h;
				const unsigned seed=i*3266489917u+j*2246822519u;
				const float grain=float((seed^(seed>>13))&255)/255.f;
				auto edge=[&](float d) { return coverage(d*scale); };
				float alpha=0;
				if (key==KoiSeal) {
					const float dx=fabsf(x-43+y*.045f),dy=fabsf(y-(x-43)*.045f);
					const float d=(std::max)({dx+5,dy,(dx+dy-25)*.7f})+grain;
					alpha=(std::max)(edge(35-d),edge(1.8f-fabsf(d-39)));
					if (grain<.10f) alpha*=d>33 ? .12f : .71f;
				} else if (key==KoiMount) {
					const float dx=fabsf(x-36),dy=fabsf(y);
					const float d=(std::max)(dx,dy),t=(std::min)(dx,dy);
					alpha=edge(1-fabsf(d-30))*(t<12 ? .42f : 1.f);
					if (t>=18) alpha=(std::max)(alpha,edge(1-fabsf(d-34)));
					if (t>26) alpha=(std::max)(alpha,edge(1-fabsf(dx+dy-62)));
				} else if (key==KoiSash) {
					const float d=(std::min)({x-fabsf(y)*.55f,120-x,33-fabsf(y)});
					alpha=edge(d)*(.92f+.08f*grain);
					if (d>3 && d<5) alpha*=.23f;
				} else if (key==KoiStar) {
					alpha=edge(7-fabsf(x-9)-fabsf(y)*.5f);
				} else if (key==KoiPetal) {
					p[0]=p[1]=p[2]=255;
					continue;
				} else {
					const bool wash=key==KoiWash;
					const float curve=key==KoiWake ? 3*sinf(u*5.4f-.7f) : wash ? 6*sinf(4*u) : 1.5f-3*u;
					const float half=(wash ? 29.f : key==KoiWake ? 10.4f : 5.8f)*(wash ? 1.1f-.5f*u : 1.06f-.24f*u);
					const float across=y-curve;
					const int row=int(across*scale+128);
					const unsigned hash=unsigned(row)*2246822519u;
					const float fiber=(((hash^(hash>>11))*3266489917u)>>24)/255.f;
					const float tips=(std::min)(u*2,1-u);
					const float ragged=wash ? .18f : .025f;
					const float body=edge(half-fabsf(across)+grain-.55f)*edge((tips-fiber*ragged)*size.w);
					alpha=body*(.89f+.11f*grain);
					if (key==KoiWake) {
						const float ripple=fabsf(across-half-3);
						alpha=(std::max)(alpha,edge(1.1f-ripple)*(.95f-u*.7f));
						if (across>1) alpha*=.72f+.27f*grain;
						if (across>half-3 && across<half-1) alpha*=.33f;
					}
					if (wash) alpha*=.62f+.38f*fiber;
				}
				p[0]=p[1]=p[2]=255;
				p[3]=BYTE(255*alpha+.5f);
			}
		}
	}
}

void gaugeTexel(const GaugeTexel& t, float& bed, float& live, float& trim) {
	const int i=t.i, j=t.j;
	const float v=t.v, x=t.x, y=t.y, cursor=t.cursor, scale=t.scale;
	auto ink=[scale](float d){ return coverage(d*scale); };
	// Ink wash, a broken gilded line and rising bubbles.
	const float d=x-cursor;
	const float belly=sinf(v*3.141593f);
	const float width=.25f+4.05f*belly;
	const float sweep=d+5+1.3f*sinf(9*v);
	const float droplet=MarkRadius(x-27,y-40);
	bed=ink(width+1.2f-fabsf(d))+.54f*ink(2.1f-fabsf(sweep))*ink(29-fabsf(y-52));
	live=ink(width-fabsf(d))*(.72f+.28f*BrushCoverage(i,j,.5f,.5f));
	trim=ink(1.f-fabsf(sweep))*ink(27-fabsf(y-52))
		+ink(.8f-fabsf(droplet-2.6f))+ink(1.35f-MarkRadius(x-25,y-31))
		+ink(.6f-fabsf(d-width-2))*ink(19-fabsf(y-60));
}

float pointerX(float v) {
	return 15+6*sinf(4.8f*v-.4f)-2*v;
}

unsigned pointer(float x, float y) {
	constexpr unsigned dark=0x101821;
	unsigned c=0;
	const float d=x-1.8f*sinf(.34f*y);
	const float body=d*d/(y< -5 ? 20 : 18)+(y+5)*(y+5)/(y< -5 ? 31 : 99);
	const float fluke=fabsf(fabsf(d)-.55f*(y-4))+.16f*y;
	const float fin=fabsf(fabsf(x)-4.9f+.42f*y)+.38f*fabsf(y+1.5f);
	if (body<1.5f || (y>2 && fluke<2.95f) || fin<2.52f) c=dark;
	if (y>2 && fluke<2.06f) c=y>8 ? 0xfff1c2 : 0xff7030;
	if (fin<1.7f) c=0xffbf53;
	if (body<=1) {
		c=0xfff5d8;
		if (MarkRadius(d+.6f,y+7)<2.8f || MarkRadius(d-2,y+1.8f)<2.9f || y>2) c=0xf33c1a;
		if (fabsf(d)>2.7f && fabsf(y+7)<.77f) c=dark;
	}
	return c;
}

unsigned sight(float x, float y) {
	constexpr unsigned ink=0x0b141b, bone=0xfff6da, gold=0xffba36;
	const float u=fabsf(x), v=fabsf(y);
	const float r=MarkRadius(x,y);
	// Pinwheel of curved petals, with a vermilion seal and gilt edges.
	if (r<1.45f) return 0xfff9cf;
	if (r<2.52f) return ink;
	if (u<v) { const float t=x; x=y; y=-t; }
	if (x<0) { x=-x; y=-y; }
	const float t=(x-5.6f)/10;
	const float bend=y-2.5f+7*t*t;
	const float leaf=fabsf(bend)+.52f*fabsf(x-10.4f);
	if (leaf<2.65f) return bend<-.9f ? 0xffbe4a : u<v ? 0xff5933 : 0xfff5ce;
	return leaf<3.9f ? ink : 0;
}

constexpr Size kSizes[] = {{160,156},{312,54},{42,72},{288,32},{190,14},{86,86},{222,76},{36,20},{72,72},{120,68},{18,30}};
static_assert(_countof(kSizes) == KoiStar-KoiFish+1);

void marks(MarkList& list) {
	list.add(Shade,Relax);
	list.add(Speed,Accent);
	list.add(ArcBase,FeedWing);
	list.add(KoiFish,KoiStar);
}
} // namespace

static void voice(Graphics& g, int phase) {
	// Vermilion seal with two tapered brush strokes.
	radio::facet(g,0xffcd62,{{1,7},{6,2},{19,1},{21,15},{17,20},{3,21}});
	SolidBrush seal(radio::ink(0xd03625));
	g.FillEllipse(&seal,1,1,20,20);
	radio::mic(g,11,0xfff8dc);
	radio::facet(g,0xffca58,{{18,13},{21,8},{29,4},{25,10}});
	radio::facet(g,phase ? 0xfff6cb : 0xff8050,{{18,14},{24,13},{28,17},{21,16}});
	if (phase) g.FillEllipse(&seal,26,11,3,3);
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,kSizes,_countof(kSizes),marks,false,KoiWash,{34,86},0,0,
		L"Georgia",true,nullptr,7,7,false,false,deadMark,feedHead,feedWing,vectorPlates,nullptr,
		gaugeTexel,pointerX,pointer,sight,pixels};
	return art;
}
}
