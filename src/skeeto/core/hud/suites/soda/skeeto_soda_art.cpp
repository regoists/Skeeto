#include "hud/suites/soda/skeeto_soda_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_plates.h"

namespace hud_suite::soda_suite {
using namespace Gdiplus;
namespace {
constexpr unsigned sodaInk=0x291d48, foam=0xfffbea, pink=0xff65ad, pool=0x62f9eb, lemon=0xffec60;
constexpr Size sizes[]={{148,134},{72,31},{260,23},{92,46},{68,64},{152,108},{24,24},{76,28},{230,80},{292,48},plates::panelSize};
static_assert(_countof(sizes)==End-kCommonMarkCount);
void marks(MarkList& list) {
	list.add(Shade,Rail);
	list.add(Dots,End-1);
}

// A soft, forward-leaning display face drawn with a single round nib.
void numeral(const GlyphPainter& p,int n) {
	GraphicsPath f;
	auto line=[&](int x,int y,int u,int v){f.AddLine(x,y,u,v);};
	auto curve=[&](int x,int y,int a,int b,int c,int d,int u,int v){f.AddBezier(x,y,a,b,c,d,u,v);};
	switch (n) {
	case 0:
		f.AddArc(9,9,38,39,180,180);
		f.AddArc(9,48,38,39,0,180);
		f.CloseFigure(); break;
	case 1: line(12,25,33,9); line(33,9,33,87); break;
	case 2:
		curve(9,26,11,1,48,3,47,30);
		curve(47,30,47,49,9,66,9,87); line(9,87,48,87); break;
	case 3:
		curve(10,17,39,-6,66,27,25,45);
		curve(25,45,66,47,44,104,8,81); break;
	case 4:
		line(23,9,7,59); line(7,59,50,59);
		f.StartFigure(); line(40,32,40,87); break;
	case 5:
		line(46,9,13,9); line(13,9,9,44);
		curve(9,44,62,22,57,108,8,82); break;
	case 6:
		curve(41,9,18,14,8,36,9,64);
		f.StartFigure(); f.AddEllipse(9,43,38,44); break;
	case 7: line(8,9,48,9); curve(48,9,44,26,21,58,19,87); break;
	case 8: f.AddEllipse(11,9,34,36); f.AddEllipse(9,45,38,42); break;
	case 9:
		f.AddEllipse(9,9,38,44);
		f.StartFigure(); curve(47,30,48,56,39,81,14,87); break;
	}
	Pen pen(Color::White,17);
	pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
	pen.SetLineJoin(LineJoinRound);
	p.g.DrawPath(&pen,&f);
}

void mascot(plates::Plate& p) {
	auto& g=p.g;
	p.at(Kitten);
	// Die-cut border joins both headphone cups to the face and pointed ears.
	GraphicsPath cat;
	cat.AddBezier(28,56,24,36,19,4,29,9);
	cat.AddLine(29,9,56,27);
	cat.AddBezier(56,27,66,24,82,24,92,27);
	cat.AddLine(92,27,119,9);
	cat.AddBezier(119,9,129,4,124,36,120,56);
	cat.AddBezier(120,56,150,100,121,124,74,124);
	cat.AddBezier(74,124,27,124,-2,100,28,56);
	cat.CloseFigure();
	Pen rim(plates::pigment(foam),14),outline(plates::pigment(sodaInk),7);
	rim.SetLineJoin(LineJoinRound); outline.SetLineJoin(LineJoinRound);
	SolidBrush coat(plates::pigment(foam));
	g.DrawPath(&rim,&cat);
	g.FillPath(&coat,&cat);
	g.DrawPath(&outline,&cat);
	for (int c : {-1,1}) {
		const auto x=[c](int d){return 74+c*d;};
		p.poly(pink,{{x(42),21},{x(23),37},{x(40),49}});
		p.round(x(55)-14,53,28,49,13,foam);
		p.round(x(55)-12,55,24,45,11,sodaInk);
		p.round(x(56)-8,60,16,34,8,pink);
		p.ray(x(59),66,x(59),79,4,lemon);
		p.disc(x(30),95,8,0xffb4c8);
		p.ray(x(33),96,x(31),92,2,pink);
		p.ray(x(28),96,x(26),92,2,pink);
		p.round(x(21)-8,65,16,26,8,sodaInk);
		p.disc(x(21)-2,71,4,0xffffff);
		p.disc(x(21)+2,85,2,pool);
		p.ray(x(37),95,x(50),94,3,sodaInk);
		p.ray(x(37),100,x(47),105,3,sodaInk);
	}
	for (int i=0;i<3;++i) {
		const unsigned colors[]={sodaInk,pool,foam};
		Pen band(plates::pigment(colors[i]),i==0?17.f:i==1?10.f:2.f);
		g.DrawArc(&band,18,34+i,112,102,197,146);
	}
	p.star(100,48,14,sodaInk); p.star(100,48,9,lemon);
	p.star(86,51,5,pink);
	p.poly(sodaInk,{{69,87},{79,87},{74,92}});
	Pen smile(plates::pigment(sodaInk),3);
	g.DrawArc(&smile,63,88,11,12,0,180);
	g.DrawArc(&smile,74,88,11,12,0,180);
	p.at(Blink);
	for (int x : {15,57}) {
		p.round(x-10,0,20,30,9,foam);
		p.ray(x-7,17,x,13,4,sodaInk);
		p.ray(x,13,x+7,17,4,sodaInk);
	}
}

void stickers(Graphics& g,const Atlas& a) {
	plates::Plate p{g,a};
	mascot(p);
	p.at(HeartRow);
	for (int i=0;i<10;++i) {
		const int x=13+26*i;
		p.disc(x-5,8,7,0xffffff);
		p.disc(x+5,8,7,0xffffff);
		p.poly(0xffffff,{{x-12,9},{x+12,9},{x+10,14},{x,23},{x-10,14}});
		p.poly(0xd9c3da,{{x-10,14},{x,18},{x+10,14},{x,23}});
	}
	p.at(Bubble);
	p.round(1,1,90,44,22,0xffffff);
	p.at(Keycap);
	p.round(1,2,66,62,19,0xffffff);
	// Stitched candy wrappers. The bevel and trim share the sticker silhouette.
	p.at(Ribbon);
	p.round(0,4,230,76,23,0x19122d,149);
	p.round(1,1,228,74,22,0x74628d,220);
	p.round(2,2,226,72,21,sodaInk,237);
	p.round(68,6,153,29,14,0xad81f2,34);
	for (int x : {193,200,207,214}) p.disc(x,70,1,foam,132);
	p.at(Lozenge);
	p.round(0,4,292,44,22,0x17112d,131);
	p.round(0,0,292,44,22,sodaInk,218);
	p.ray(20,4,50,4,2,foam,108);
	p.disc(56,4,1,foam,149);
	p.at(Burst);
	p.poly(foam,{{3,38},{25,33},{13,7},{54,19},{70,1},{87,17},{137,3},{121,31},{150,39},
		{128,61},{148,87},{109,82},{102,105},{72,90},{37,104},{40,84},{2,90},{20,62}});
	p.poly(sodaInk,{{9,40},{29,35},{19,12},{55,24},{70,6},{86,22},{130,9},{115,32},{144,41},
		{124,61},{141,83},{106,78},{100,100},{72,85},{41,99},{45,79},{9,85},{25,62}});
	p.poly(lemon,{{20,44},{40,40},{29,20},{61,31},{70,12},{86,26},{119,17},{107,39},{135,42},
		{116,59},{129,76},{100,70},{98,93},{71,79},{48,91},{54,72},{20,79},{34,59}});
	for (int j=-3;j<=3;++j) for (int i=-5;i<=5;++i)
		if (i*i+2*j*j<32) p.disc(76+i*8+(j&1)*4,54+j*8,2,pink,190);
	p.at(Spark);
	p.star(12,12,12,0xffffff);
	p.at(Gum);
	p.round(1,1,74,26,13,0xffffff);
}

void outMark(const GlyphPainter& p) {
	Pen pen(Color::White,12);
	pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
	for(int x : {31,73}) {
		p.g.DrawLine(&pen,x-10,20,x+10,42);
		p.g.DrawLine(&pen,x+10,20,x-10,42);
	}
	p.g.DrawArc(&pen,28,62,48,29,200,140);
}
void popHead(const GlyphPainter& p) {
	p.g.SetCompositingMode(CompositingModeSourceCopy);
	Profile(p,false);
	Path(p,{{53,8},{63,25},{83,20},{70,37},{77,54},{58,47},{42,57},{44,39},{28,26},{49,26}},true);
	p.g.FillEllipse(&p.ink,52,28,13,13);
	p.g.SetCompositingMode(CompositingModeSourceOver);
}
void fizz(const GlyphPainter& p) {
	for (int i=0;i<3;++i) {
		Pen pen(Color::White,10);
		pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
		p.g.DrawLine(&pen,37+i*12,48,132+(i==1?50:0),10+i*38);
	}
	p.g.FillEllipse(&p.ink,5,39,18,18);
}

void pillRail(int key,int,int,float u,float v,int h,float& alpha,float& luma) {
	if (key==Shade) alpha=plates::corner(u,v);
	if (key<Bar || key>Rail) return;
	const float x=(std::min)(u,1-u)*154/11.f;
	const float d=MarkRadius((std::max)(.5f-x,0.f),v-.5f);
	alpha=coverage((.5f-d)*h);
	if (key==Rail) alpha*=.38f;
	if (key==Stripes) alpha*=.38f+.62f*coverage(1.4f-fabsf(remainderf(u*154+v*7,6.f)));
	luma=245-40*v;
}
float dropY(float u) { return 16.f-32*(u-.5f)*(u-.5f); }
float neutral(float) { return 0; }
void bubbles(const GaugeTexel& t,float& bed,float& live,float& trim) {
	// Nine rising beads, each with its own specular reflection.
	const float x=7+12*roundf((t.x-7)/12);
	const float dx=t.x-x,dy=t.y-dropY(x/110);
	const float d=MarkRadius(dx,dy);
	bed=coverage((5.9f-d)*t.scale);
	live=coverage((4.35f-d)*t.scale);
	trim=coverage((1.25f-MarkRadius(dx+1.3f,dy+1.5f))*t.scale);
}
unsigned marker(float x,float y) {
	return KeylineShade((fabsf(x)+fabsf(y)-4)*.7f);
}
unsigned sight(float x,float y) {
	const float u=fabsf(x),r=MarkRadius(x,y);
	const float ear=(std::max)(fabsf(u-8.f+.28f*(y+8))-1.f,fabsf(y+8)-3.f);
	const float side=MarkRadius(u-10,y-2);
	const float chin=MarkRadius(x,y-9);
	if (r<1.45f || ear<0) return 0xffffff;
	if (side<1.95f) return pink;
	if (chin<1.65f) return pool;
	return r<2.5f || ear<1.2f || side<3 || chin<2.8f ? sodaInk : 0;
}
}
static void voice(Graphics& g, int phase) {
	// Candy-coloured speech bubble with an offset ink shadow and a pop star.
	SolidBrush shadow(radio::ink(0x29173f)), bubble(radio::ink(0x5bffe0));
	g.FillEllipse(&shadow,0,0,24,21);
	g.FillEllipse(&bubble,1,1,21,18);
	radio::facet(g,0x5bffe0,{{6,16},{12,17},{4,22}});
	radio::mic(g,11,0x29173f);
	radio::facet(g,0xff527e,{{23,4},{25,9},{30,11},{25,13},{23,18},{21,13},{17,11},{21,9}});
	SolidBrush pop(radio::ink(0xffef54));
	g.FillEllipse(&pop,21,9,4,4);
	if (phase) g.FillEllipse(&pop,26,2,3,3);
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,sizes,_countof(sizes),marks,false,Panel,{110,24},154,0,
		nullptr,false,numeral,12,2,false,true,outMark,popHead,fizz,stickers,pillRail,
		bubbles,neutral,marker,sight,plates::panel<Panel>};
	return art;
}
}
