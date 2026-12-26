#include "hud/suites/regalia/skeeto_regalia_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_plates.h"

namespace hud_suite::regalia_suite {
using namespace Gdiplus;
namespace {
constexpr Size sizes[]={{244,152},{116,38},{84,42},{78,62},{78,62},{202,86},{40,40},{20,22},plates::panelSize};
static_assert(_countof(sizes)==End-kCommonMarkCount);
constexpr unsigned gilt=0xf1c575, gleam=0xfff5c5, jade=0x54f5c1, onyx=0x02191c;

void marks(MarkList& list) {
	list.add(Shade,Track);
	list.add(ArcBase,End-1);
}

// Fine inner rim and broad fluted stems, like the numerals on a lift dial.
// Build the counters from the same octagon so that small sizes keep open bowls.
void figure(const GlyphPainter& p,int n) {
	Matrix upright(1,0,1.f/6,1,-12,0);
	p.g.MultiplyTransform(&upright);
	auto bowl=[&](int top,int bottom) {
		Path(p,{{0,top+13},{13,top},{43,top},{56,top+13},{56,bottom-13},
			{43,bottom},{13,bottom},{0,bottom-13}});
		Path(p,{{14,top+14},{20,top+8},{36,top+8},{42,top+14},{42,bottom-14},
			{36,bottom-8},{20,bottom-8},{14,bottom-14}},true);
	};
	switch(n) {
	case 0: bowl(0,96); break;
	case 1:
		Path(p,{{5,18},{30,0},{38,0},{38,82},{49,90},{49,96},{8,96},{8,90},{22,82},{22,19},{5,28}});
		break;
	case 2:
		Path(p,{{0,28},{0,13},{13,0},{43,0},{56,13},{56,37},{15,83},{45,83},
			{56,72},{56,96},{0,96},{0,83},{42,35},{42,14},{36,8},{20,8},{14,14},{14,24},{0,34}});
		break;
	case 3:
		Path(p,{{0,19},{0,0},{56,0},{56,10},{29,42},{42,42},{56,55},{56,82},{42,96},
			{12,96},{0,84},{0,69},{14,76},{14,82},{20,88},{36,88},{42,82},{42,58},
			{36,51},{13,51},{13,45},{41,12},{8,12}});
		break;
	case 4:
		Path(p,{{0,60},{32,0},{46,0},{46,60},{56,60},{56,70},{46,70},{46,96},{31,96},{31,70},{0,70}});
		Path(p,{{10,60},{31,20},{31,60}},true); break;
	case 5:
		Path(p,{{0,0},{56,0},{46,13},{12,13},{12,38},{43,38},{56,51},{56,82},{42,96},
			{13,96},{0,83},{0,69},{14,76},{14,82},{20,88},{36,88},{42,82},{42,53},
			{36,47},{11,47},{0,55}}); break;
	case 6:
		bowl(38,96);
		Path(p,{{0,54},{0,17},{17,0},{51,0},{43,9},{23,9},{14,18},{14,54}}); break;
	case 7:
		Path(p,{{0,0},{56,0},{56,12},{29,96},{12,96},{44,13},{10,13},{0,25}}); break;
	case 8: bowl(0,51); bowl(42,96); break;
	case 9:
		bowl(0,57);
		Path(p,{{56,41},{56,78},{38,96},{6,96},{15,87},{34,87},{42,78},{42,41}}); break;
	}
}

void mask(const GlyphPainter& p) {
	Path(p,{{6,33},{22,16},{43,16},{52,5},{61,16},{82,16},{98,33},{87,66},{72,70},
		{66,89},{58,83},{52,93},{46,83},{38,89},{32,70},{17,66}});
	for (int d : {-1,1})
		Path(p,{{52+d*39,34},{52+d*6,47},{52+d*16,60},{52+d*32,54}},true);
	Path(p,{{52,55},{60,70},{52,65},{44,70}},true);
	Path(p,{{52,22},{59,30},{52,38},{45,30}},true);
}
void head(const GlyphPainter& p) {
	p.g.SetCompositingMode(CompositingModeSourceCopy);
	Profile(p,false);
	Path(p,{{25,23},{28,1},{40,13},{53,0},{62,13},{79,4},{71,26}});
	Path(p,{{49,25},{69,44},{49,65},{29,44}},true);
	Path(p,{{49,32},{54,39},{61,44},{54,49},{49,56},{44,49},{37,44},{44,39}});
	p.g.SetCompositingMode(CompositingModeSourceOver);
}
void wing(const GlyphPainter& p) {
	Path(p,{{1,6},{99,14},{188,53},{123,43},{64,24},{24,23}});
	Path(p,{{30,34},{88,40},{185,62},{75,58}});
	Path(p,{{74,70},{187,72},{117,88}});
}

void jewel(plates::Plate& p,int x,int y,int r) {
	p.poly(gilt,{{x,y-r},{x+r,y},{x,y+r},{x-r,y}});
	--r;
	p.poly(0x007e6e,{{x,y-r},{x+r,y},{x,y+r},{x-r,y}});
	p.poly(0x6affd9,{{x,y-r},{x-r,y},{x,y+r/3}});
	p.poly(0x003443,{{x,y+r},{x,y+r/3},{x+r,y}});
	p.ray(x-r+1,y,x,y-r+1,1.3f,gleam);
}

// The feather eyes are nested teardrops, refracted around the same pivot.
// This entire fan is a single native-size stamp, including the gold threads.
void fan(plates::Plate& p) {
	auto& g=p.g;
	g.TranslateTransform(122,135);
	for (int i=-6;i<=6;++i) {
		const auto state=g.Save();
		g.RotateTransform(12.f*i);
		int r=129-abs(i)*2;
		const int w=13;
		p.wash({0,-r},{0,1},i&1 ? 0x0e8b75 : 0x10695e,0x021a22,
			{{0,0},{-w,18-r},{-w+2,9-r},{-6,3-r},{0,-r},{6,3-r},{w-2,9-r},{w,18-r}});
		for (int d : {-1,1}) {
			p.ray(0,0,d*w,18-r,1.4f,gilt);
			p.ray(d*w,18-r,d*(w-2),9-r,1,gilt);
			p.ray(d*(w-2),9-r,0,-r,1.4f,gleam);
			for (int j=0;j<8;++j)
				p.ray(0,51-r+j*5,d*(11-j),37-r+j*6,.85f,j&1 ? jade : gilt,143);
		}
		const int y=20-r;
		SolidBrush gold(plates::pigment(gilt)), dark(plates::pigment(onyx));
		g.FillEllipse(&gold,-9,y-10,18,23);
		g.FillEllipse(&dark,-7,y-8,14,18);
		p.disc(0,y+1,6,0x03b096);
		p.disc(0,y+2,4,0x012233);
		p.disc(-2,y-1,2,gleam);
		p.ray(0,y+11,0,-28,1,gilt);
		g.Restore(state);
	}
	// Black enamel center and the layered foot of the fan.
	SolidBrush well(plates::pigment(onyx,244));
	g.FillPie(&well,-83,-83,166,166,180,180);
	for (int r : {79,83}) {
		Pen ring(plates::pigment(r==79 ? gilt : gleam),r==79 ? 1.f : 2.f);
		g.DrawArc(&ring,-r,-r,2*r,2*r,180,180);
	}
	for (int i=-8;i<=8;++i) {
		const auto state=g.Save();
		g.RotateTransform(10.f*i);
		p.ray(0,-83,0,-87-(i%3==0 ? 4 : 0),2,gilt);
		g.Restore(state);
	}
	p.poly(0x032321,{{-88,-15},{88,-15},{78,2},{41,4},{23,10},{-23,10},{-41,4},{-78,2}});
	for (int d : {-1,1}) {
		p.ray(0,0,88*d,0,2,gilt);
		p.ray(48*d,4,75*d,4,1.4f,gleam);
	}
	jewel(p,0,3,10);
}

void artPlates(Graphics& g,const Atlas& atlas) {
	plates::Plate p{g,atlas};
	p.at(Fan);
	fan(p);
	p.at(Keystone);
	for (int d : {-1,1}) {
		for (int i=0;i<4;++i) {
			const int x=58+d*(56-i*9);
			p.ray(x,12+i*6,58+d*9,15+i*5,2.2f,i&1 ? 0xaf8f54 : gilt);
			p.ray(x,12+i*6,x+d*1,7+i*6,1.4f,gilt);
		}
		p.poly(gilt,{{58,34},{58+24*d,7},{58+12*d,13},{58,1}});
		p.poly(onyx,{{58,29},{58+14*d,13},{58,6}});
	}
	jewel(p,58,16,9);
	p.at(Wing);
	for(int i=0;i<5;++i) {
		const int x=2+10*i,y=4+8*i;
		p.wash({0,0},{84,0},i%2 ? 0xab8249 : gleam,gilt,{{x,y},{83,y+1},{83,y+4},{x+5,y+5}});
	}
	for (int key : {Socket,Selected}) {
		p.at(key);
		const bool high=key==Selected;
		const unsigned edge=high ? gleam : 0xb2a26f;
		p.wash({0,1},{0,62}, high ? 0x137765 : 0x153634,onyx,{{1,10},{10,1},{68,1},
			{77,10},{77,52},{68,61},{10,61},{1,52}},high ? 249 : 196);
		for (int d : {-1,1}) {
			const int x=39+d*37;
			p.ray(x,11,x,51,1.2f,edge);
			for(int e : {-1,1}) {
				const int y=31+e*29;
				p.ray(x,y-9*e,x-9*d,y,1.6f,edge);
				p.ray(x-9*d,y,39,y,high ? 2.4f : 1.f,edge);
				p.ray(x-4*d,y-12*e,x-12*d,y-4*e,1.4f,edge);
			}
		}
		if (high) p.poly(gilt,{{4,47},{11,53},{63,53},{76,46},{67,59},{11,59}});
	}
	p.at(Cartouche);
	p.wash({0,0},{201,0},0x093e3b,onyx,{{1,21},{10,21},{10,12},{19,12},{27,4},
		{184,4},{192,12},{192,20},{201,20},{201,68},{192,68},{192,75},{185,82},
		{18,82},{10,75},{10,68},{1,68}},225);
	for (int d : {-1,1}) {
		const int x=101+100*d;
		for(int e : {-1,1}) {
			const int y=43+39*e;
			p.ray(x,y-17*e,x-9*d,y-17*e,1.6f,gilt);
			p.ray(x-9*d,y-17*e,x-9*d,y-8*e,1.6f,gilt);
			p.ray(x-9*d,y-8*e,x-17*d,y,1.6f,gilt);
			p.ray(x-17*d,y,101,y,1,gilt);
		}
		p.ray(x,22,x,64,1,gilt);
	}
	p.ray(28,7,148,7,1,gleam,98);
	p.ray(60,79,176,79,1,jade,98);
	p.at(Spark);
	p.star(20,20,19,gleam);
	p.star(20,20,10,0xffffff);
	p.at(Jewel);
	jewel(p,10,11,9);
}

void finish(int key,int,int,float u,float v,int height,float& alpha,float& luma) {
	if(key<Bar || key>Track) return;
	const float rim=(std::min)(v,1-v)*height;
	const float bevel=coverage((u<.5f ? u : 1-u)*(key<=Rail ? 112.f : 193.f)*height/
		(key<=Rail ? 11.f : 19.f)-fabsf(v-.5f)*height*.66f);
	if (key==Track || key==Rail) alpha=bevel*(.17f+.48f*coverage(1.4f-rim));
	else {
		if(key==Bar || key==Life) alpha=bevel;
		luma=151+64*(1-v)+40*coverage(1.4f-fabsf(v-.21f)*height);
	}
}

// A curved string of gem settings. The pointer rides the outer rim.
float bow(float v) { return 9+12*4*v*(1-v); }
void facet(const GaugeTexel& t,float& bed,float& live,float& trim) {
	const float x=t.x-t.cursor, y=fabsf(remainderf(t.y-4.5f,9.f));
	const float d=(std::max)(fabsf(x),fabsf(x)*.54f+y);
	bed=coverage((6-d)*t.scale);
	live=coverage((3.9f-d)*t.scale);
	trim=coverage((1-fabsf(x-6))*t.scale);
}
unsigned pointer(float x,float y) { return KeylineShade(fabsf(x)+.7f*fabsf(y)-3.3f); }
unsigned sight(float x,float y) {
	const float u=fabsf(x),v=fabsf(y),r=u+v;
	if (r<2.65f) return 0xfff9d1;
	if (fabsf(r-10)<1.35f && (u>6 || v>6)) return 0x5fffd3;
	if ((u<1 && v>13 && v<17) || (v<1 && u>13 && u<17)) return 0xffd886;
	if (r<4 || (fabsf(r-10)<2.5f && (u>5 || v>5)) ||
		((std::min)(u,v)<2 && (std::max)(u,v)>12 && (std::max)(u,v)<18)) return onyx;
	return 0;
}
void voice(Graphics& g,int phase) {
	radio::facet(g,onyx,{{0,11},{10,1},{20,1},{30,11},{20,21},{10,21}});
	radio::mic(g,15,gleam);
	for(int d : {-1,1}) {
		const int x=15+d*(phase ? 12 : 10);
		radio::facet(g,phase ? jade : gilt,{{x,5},{x+3,11},{x,17},{x-3,11}});
	}
}
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,sizes,_countof(sizes),marks,false,Panel,{31,90},112,193,
		nullptr,false,figure,7,7,false,false,mask,head,wing,artPlates,finish,
		facet,bow,pointer,sight,plates::panel<Panel>};
	return art;
}
}
