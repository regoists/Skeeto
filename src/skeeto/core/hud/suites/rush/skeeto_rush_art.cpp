#include "hud/suites/rush/skeeto_rush_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_plates.h"

namespace hud_suite::rush_suite {
using namespace Gdiplus;
namespace {
constexpr Size sizes[]={{248,184},{240,120},{144,42},{75,58},{116,73},{83,57},{43,34},{45,42},{320,102}};
static_assert(_countof(sizes)==End-kCommonMarkCount);
constexpr unsigned acid=0xe4ff25, blue=0x184bff, blaze=0xff4629, ice=0xafdaff, black=0x07102a, white=0xffffff;
void marks(MarkList& list) {
	list.add(Shade,Track);
	list.add(ArcBase,End-1);
}

// Heavy raked racing numbers. Open diagonals on 2 and 4 distinguish the face
// from a segmented readout. A short notch breaks the long outside strokes.
void figure(const GlyphPainter& p,int n) {
	auto bowl=[&](int from,int to) {
		Path(p,{{0,from+11},{11,from},{48,from},{56,from+8},{56,to-11},{45,to},{8,to},{0,to-8}});
		Path(p,{{18,from+18},{22,from+14},{38,from+14},{38,to-18},{34,to-14},{18,to-14}},true);
	};
	switch(n) {
	case 0:
		bowl(0,96);
		Path(p,{{56,31},{56,42},{46,42}},true);
		Path(p,{{0,65},{0,54},{10,54}},true);
		break;
	case 1: Path(p,{{1,20},{26,0},{44,0},{44,96},{22,96},{22,24},{1,39}}); break;
	case 2:
		Path(p,{{0,32},{0,12},{12,0},{46,0},{56,10},{56,42},{20,75},{20,79},{56,79},
			{56,96},{0,96},{0,66},{36,33},{36,16},{21,16},{21,24}}); break;
	case 3:
		Path(p,{{0,0},{56,0},{56,19},{35,39},{49,39},{56,46},{56,83},{43,96},{10,96},
			{0,86},{0,64},{20,64},{20,80},{36,80},{36,55},{9,55},{9,41},{34,16},{0,16}}); break;
	case 4:
		Path(p,{{0,49},{22,0},{41,0},{17,55},{31,55},{31,35},{50,26},{50,55},{56,55},
			{56,71},{50,71},{50,96},{31,96},{31,71},{0,71}}); break;
	case 5:
		Path(p,{{0,0},{56,0},{56,16},{19,16},{19,37},{46,37},{56,47},{56,83},{43,96},
			{9,96},{0,87},{0,66},{20,66},{20,80},{36,80},{36,53},{0,53}}); break;
	case 6:
		bowl(36,96);
		Path(p,{{0,47},{0,12},{13,0},{56,0},{47,16},{21,16},{18,20},{18,48}}); break;
	case 7:
		Path(p,{{0,0},{56,0},{56,19},{26,96},{4,96},{36,17},{0,17}}); break;
	case 8: bowl(0,55);bowl(41,96); break;
	case 9:
		bowl(0,60);
		Path(p,{{56,49},{56,83},{43,96},{0,96},{9,80},{35,80},{38,77},{38,49}}); break;
	}
}

void skull(const GlyphPainter& p) {
	Path(p,{{5,48},{16,16},{34,5},{72,5},{92,25},{96,45},{83,64},{73,64},
		{70,88},{59,88},{58,76},{50,76},{50,88},{39,88},{39,76},{32,76},{30,88},{22,88},{22,65},{5,59}});
	Path(p,{{11,33},{45,45},{34,57},{19,56}},true);
	Path(p,{{88,32},{54,45},{64,57},{80,53}},true);
	Path(p,{{54,50},{60,67},{42,67}},true);
}
void head(const GlyphPainter& p) {
	p.g.SetCompositingMode(CompositingModeSourceCopy);
	Profile(p,false);
	Path(p,{{1,44},{13,30},{44,30},{32,44}});
	Path(p,{{4,52},{31,52},{24,62},{0,62}});
	Path(p,{{66,0},{37,32},{48,32},{25,65},{70,27},{58,27},{86,0}},true);
	p.g.SetCompositingMode(CompositingModeSourceOver);
}
void wing(const GlyphPainter& p) {
	for(int i=0;i<4;++i) for(int j=0;j<8;++j) if((i+j)%2==0) {
		const int x=24+21*j-6*i, y=24*i;
		Path(p,{{x,y},{x+21,y},{x+15,y+24},{x-6,y+24}});
	}
}

void dashboard(plates::Plate& p) {
	auto& g=p.g;
	LinearGradientBrush brush(Point(0,0),Point(0,184),plates::pigment(0x1e57ff),plates::pigment(0x060e24,225));
	g.FillEllipse(&brush,3,1,242,242);
	p.disc(124,124,99,black,216);
	for(int r : {100,117,121}) p.ring(124,124,r,r==121 ? 1.5f : 1.f,ice,r==117 ? 236 : 117);
	for(int i=-30;i<=30;++i) {
		const auto saved=g.Save();
		g.TranslateTransform(124,124);
		g.RotateTransform(i*3.f);
		const bool heavy=i%5==0;
		p.ray(0,-97,0,heavy ? -85 : -92,heavy ? 2.5f : 1.2f,i<-15 ? blaze : white,heavy ? 237 : 132);
		g.Restore(saved);
	}
	p.wash({19,0},{236,0},blue,0x122b7c,{{14,140},{233,140},{215,175},{38,175}});
	for (int i=0;i<3;++i) {
		const int x=215+9*i;
		p.poly(i==0 ? ice : white,{{x,141},{x+6,141},{x-11,175},{x-17,175}},240-i*64);
	}
	p.poly(acid,{{114,6},{134,6},{124,20}});
	p.ray(63,178,191,178,2,acid);
	// Give the lower edge a deliberate chamfer where the arc meets the body.
	p.poly(black,{{18,178},{230,178},{205,184},{43,184}});
	for (int x : {20,184})
		p.poly(ice,{{x,178},{x+45,178},{x+52,181},{x+4,181}},178);
}

void helmet(plates::Plate& p) {
	p.wash({12,1},{62,50},white,0x6786fc,{{2,29},{7,15},{18,6},{31,2},{47,3},{61,10},
		{68,20},{64,31},{72,46},{49,56},{11,47}});
	p.poly(blue,{{3,26},{28,9},{54,8},{64,15},{44,14},{9,38}});
	p.poly(black,{{33,21},{70,17},{66,31},{59,37},{42,33}});
	p.poly(acid,{{35,23},{69,19},{66,25},{52,24},{45,29}});
	p.poly(0x15215b,{{8,36},{42,44},{67,37},{71,47},{47,56},{11,47}});
	p.poly(blaze,{{6,39},{42,48},{71,42},{71,46},{42,52},{8,43}});
	p.disc(29,26,8,black);
	p.ring(29,26,5,2,ice);
	p.ray(15,42,37,47,2,white);
}

void artPlates(Graphics& g,const Atlas& atlas) {
	plates::Plate p{g,atlas};
	p.at(Dial);dashboard(p);
	p.at(Tach);
	// Clip this semicircle in x, using the angle at the current health.
	for(int i=-15;i<15;++i) {
		const auto state=g.Save();
		g.TranslateTransform(120,120);
		g.RotateTransform(i*6.f+3.f);
		p.poly(white,{{-5,-115},{5,-115},{4,-102},{-4,-102}});
		g.Restore(state);
	}
	p.at(Checkers);
	for(int i=0;i<4;++i) for(int j=0;j<13;++j) if((i+j)%2==0) {
		const int x=15+10*j-3*i, y=1+i*10;
		p.poly(white,{{x,y},{x+10,y},{x+7,y+10},{x-3,y+10}},245-18*j);
	}
	p.at(Helmet);helmet(p);
	for(int key : {TrackKey,PitKey}) {
		p.at(key);
		const bool active=key==TrackKey;
		const int w=active ? 115 : 82,h=active ? 72 : 56;
		p.wash({8,0},{w-10,h},active ? blue : 0x1e3779,black,
			{{16,1},{w,1},{w-16,h},{0,h}},active ? 248 : 212);
		p.poly(active ? acid : ice,{{1,h},{4,h-8},{w-16,h-8},{w-17,h}},active ? 255 : 111);
		p.poly(active ? acid : white,{{16,1},{42,1},{25,21},{11,21}},active ? 255 : 215);
		p.ray(16,1,w,1,2.1f,active ? acid : blue);
	}
	p.at(ChevronPair);
	for(int i : {0,16}) p.poly(white,{{i,1},{i+12,1},{i+25,17},{i+12,33},{i,33},{i+12,17}});
	p.at(RaceNo);
	p.poly(white,{{9,1},{44,1},{36,41},{1,41}});
}

float curve(float u) {
	const float t=2*u-1;
	return 27-18*t*t;
}
void revs(const GaugeTexel& t,float& bed,float& live,float& trim) {
	const float dy=t.y-curve(t.u),dx=fabsf(remainderf(t.x+.28f*dy-4.5f,9));
	const float half=t.x>134 ? 7.1f : 4.4f;
	bed=coverage((half+1.9f-fabsf(dy))*t.scale);
	live=coverage((half-fabsf(dy))*t.scale)*coverage((3.6f-dx)*t.scale);
	trim=coverage((1.35f-fabsf(dy+half+2.8f))*t.scale);
}
unsigned pointer(float x,float y) {
	return KeylineShade((std::max)(fabsf(x)*1.54f+y-2,-y-4));
}
unsigned sight(float x,float y) {
	const float u=fabsf(x),v=fabsf(y);
	if (u<=1.65f && v<=1.65f) return white;
	const float slant=fabsf(y-1.19f*u-5);
	if(slant<1.9f && u<7) return acid;
	if(y<0 && v<6 && u>6 && u+v<18) return 0x66dfff;
	if((slant<3.3f && u<8) || (v<3 && u<3) || (y<1 && v<7 && u>5 && u+v<20)) return black;
	return 0;
}

void voice(Graphics& g,int phase) {
	radio::facet(g,phase ? acid : white,{{5,1},{23,1},{18,21},{0,21}});
	radio::mic(g,11,black);
	radio::facet(g,phase ? blaze : acid,{{22,5},{27,5},{29,11},{24,17},{19,17},{24,11}});
}
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,sizes,_countof(sizes),marks,false,Panel,{162,36},176,248,
		nullptr,false,figure,11,4,false,true,skull,head,wing,artPlates,nullptr,
		revs,curve,pointer,sight,plates::panel<Panel>};
	return art;
}
}
