#include "hud/suites/relay/skeeto_relay_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_plates.h"

namespace hud_suite::relay_suite {
using namespace Gdiplus;
namespace {
constexpr Size sizes[]={{224,112},{84,39},{192,12},{74,58},{172,68},{32,30},{24,24},plates::panelSize};
static_assert(_countof(sizes)==End-kCommonMarkCount);
void marks(MarkList& list) {
	list.add(Shade,Track);
	list.add(ArcBase,End-1);
}

// A five-column dot face on a 6x7 grid, with a slashed zero. Adjacent
// segments share a single outline, preserving their stems at caption sizes.
void figure(const GlyphPainter& p,int n) {
	constexpr unsigned char cells[][7]={
		{14,17,19,21,25,17,14},{4,12,20,4,4,4,31},
		{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
		{2,6,10,18,31,2,2},{31,16,16,30,1,17,14},
		{7,8,16,30,17,17,14},{31,1,2,4,8,8,8},
		{14,17,17,14,17,17,14},{14,17,17,15,1,2,28}
	};
	Matrix transform;
	p.g.GetTransform(&transform);
	float e[6];
	transform.GetElements(e);
	Matrix upright(e[0]*12,0,0,e[3]*(96.f/7),3*e[0],0);
	p.g.SetTransform(&upright);
	GraphicsPath shape(FillModeWinding);
	for (int j=0;j<7;++j) for (int i=0;i<5;++i)
		if (cells[n][j] & (16>>i)) shape.AddRectangle(Rect(i,j,1,1));
	p.g.FillPath(&p.ink,&shape);
}

// Cut a two-tone skull and register the feed hit at the temple.
void skull(const GlyphPainter& p) {
	Path(p,{{28,9},{68,9},{68,18},{81,18},{81,55},{68,55},{68,68},
		{60,68},{60,81},{53,81},{53,69},{44,69},{44,81},{37,81},
		{37,68},{28,68},{28,55},{15,55},{15,18},{28,18}});
	for (int x : {26,52}) p.g.FillRectangle(&p.hole,x,32,18,14);
	p.g.FillRectangle(&p.hole,44,50,8,9);
}
void head(const GlyphPainter& p) {
	p.g.SetCompositingMode(CompositingModeSourceCopy);
	skull(p);
	p.g.FillRectangle(&p.ink,55,24,12,28);
	p.g.FillRectangle(&p.ink,67,29,26,6);
	p.g.FillRectangle(&p.ink,65,1,6,26);
	p.g.FillRectangle(&p.hole,60,24,13,13);
	p.g.SetCompositingMode(CompositingModeSourceOver);
}
void wing(const GlyphPainter& p) {
	for(int i=0;i<10;++i) {
		const int h=i%3==0 ? 36 : i%2==0 ? 19 : 12;
		p.g.FillRectangle(&p.ink,6+18*i,48-h,8,2*h);
	}
}

void platesForRelay(Graphics& g,const Atlas& atlas) {
	plates::Plate p{g,atlas};
	constexpr unsigned W=0xffffff;
	p.at(Scope);
	p.round(1,1,222,110,10,0x051711,109);
	p.round(7,7,210,98,7,0x002916,65);
	for(int i=10;i<105;i+=4) p.ray(8,i,216,i,.95f,0x66ffa5,22);
	for(int i=18;i<210;i+=16) p.ray(i,8,i,103,1,0x96ffbe,18);
	for(int side : {0,1}) {
		const int x=side ? 222 : 2, dx=side ? -1 : 1;
		p.ray(x,12,x,99,1.5f,0x73d49e,143);
		for(int y : {2,110}) {
			const int dy=y==2 ? 1 : -1;
			p.ray(x+7*dx,y,x+31*dx,y,2,0xb4ffca);
			p.ray(x+7*dx,y,x,y+7*dy,2,0xb4ffca);
			p.disc(x+11*dx,y+9*dy,2,0x83dcb6,153);
		}
	}
	p.at(ECG);
	const Point trace[]={{0,22},{12,22},{18,16},{23,22},{30,22},{34,30},{40,3},
		{45,35},{50,22},{58,22},{64,15},{71,22},{84,22}};
	for (int i=1;i<int(_countof(trace));++i) {
		const auto& a=trace[i-1]; const auto& b=trace[i];
		p.ray(a.X,a.Y,b.X,b.Y,6,W,43);
		p.ray(a.X,a.Y,b.X,b.Y,2,W);
	}
	p.at(Strip);
	for(int i=0;i<24;++i) {
		p.round(8*i,0,6,12,1,W,210);
		p.ray(8*i,2,8*i+5,2,2,W);
	}
	p.at(Plug);
	p.poly(W,{{1,6},{6,1},{68,1},{73,6},{73,48},{65,56},{9,56},{1,48}},61);
	p.ray(1,7,1,46,1,W,158);
	p.ray(73,7,73,46,1,W,158);
	p.ray(7,2,67,2,2,W,138);
	p.ray(10,55,64,55,3,W);
	p.ray(3,48,9,54,2,W);
	p.ray(71,48,65,54,2,W);
	p.at(Grid);
	for(int i=1;i<68;i+=4) p.ray(0,i,171,i,1,W,56);
	for(int i=6;i<172;i+=12) for(int j=5;j<68;j+=12) p.disc(i,j,1,W,112);
	p.at(Bolt);
	p.poly(W,{{11,0},{28,0},{19,11},{29,11},{8,30},{13,17},{3,17}});
	p.at(Target);
	for(int x : {1,21}) for(int y : {1,21}) {
		p.ray(x,y,x+(x==1 ? 6 : -6),y,2,W);
		p.ray(x,y,x,y+(y==1 ? 6 : -6),2,W);
	}
	p.round(8,8,6,6,1,W);
}

void finish(int key,int,int,float u,float v,int h,float& a,float& l) {
	if (key==Shade) a=plates::corner(u,v);
	if (key<Bar || key>Track) return;
	const bool self=key>=Life;
	const float x=u*(self ? 24 : 28);
	const float stripe=fabsf(remainderf(x-.5f,1.f));
	a=coverage((.39f-stripe)*h*.55f);
	if (key==Track || key==Rail) a*=.31f;
	if ((key==Buffer || key==Stripes) && v>.25f && v<.75f) a*=.24f;
	l=190+65*(1-v);
}

// Phosphor bars sit under the sight along a shallow curved scale.
float curve(float u) { const float x=2*u-1; return 16-11*x*x; }
void scopeTick(const GaugeTexel& t,float& bed,float& live,float& trim) {
	const float dx=fabsf(remainderf(t.x-4.f,8.f));
	const float dy=t.y-curve(t.u);
	const float half=fabsf(t.x-52)<3 ? 7.f : 4.f;
	bed=coverage((half+1.3f-fabsf(dy))*t.scale);
	live=coverage((half-fabsf(dy))*t.scale)*coverage((2.4f-dx)*t.scale);
	trim=coverage((1.f-fabsf(dy-half-2.2f))*t.scale);
}
float tickX(float v) { return 104*v; }
unsigned pointer(float x,float y) {
	return KeylineShade((std::max)(fabsf(x)-3.5f,fabsf(y)-2.1f));
}
unsigned sight(float x,float y) {
	const float u=fabsf(x),v=fabsf(y);
	const float radius=(std::max)(u,v);
	const bool bracket=(std::min)(u,v)>4;
	if (radius<=1.6f) return 0xffffbc;
	if (bracket && fabsf(radius-10)<1) return 0x8dffc2;
	if (v<.9f && u>7 && u<14) return 0xffc24b;
	if ((bracket && fabsf(radius-10)<2) || radius<2.8f || (v<2 && u>6 && u<15)) return 0x0c1816;
	return 0;
}
}

static void voice(Graphics& g, int phase) {
	// Stepped screen corners and discrete phosphor columns.
	radio::facet(g,0x08251e,{{1,1},{26,1},{29,4},{29,21},{4,21},{1,18}});
	SolidBrush green(radio::ink(0x7affb3)), amber(radio::ink(0xffc052));
	g.FillRectangle(&green,1,1,7,2);
	g.FillRectangle(&green,22,19,7,2);
	radio::mic(g,10,0x91ffc3);
	for (int col=0;col<3;++col) {
		const int n=phase ? 4-col : col+1;
		for (int row=0;row<n;++row)
			g.FillRectangle(row==3 ? &amber : &green,17+4*col,14-3*row,3,2);
	}
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,sizes,_countof(sizes),marks,false,Panel,{104,28},222,192,
		nullptr,false,figure,7,7,false,false,skull,head,wing,platesForRelay,finish,
		scopeTick,tickX,pointer,sight,plates::panel<Panel>};
	return art;
}
}
