#include "hud/suites/vesper/skeeto_vesper_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_plates.h"

namespace hud_suite::vesper_suite {
using namespace Gdiplus;
namespace {
constexpr unsigned brass=0xffd184, ivory=0xfff5d6, blue=0x25305c, sea=0x73f7ed;
constexpr Size sizes[]={{178,178},{222,82},{220,26},{24,30},{74,84},{66,66},{78,78},{90,31},{262,78},plates::panelSize};
static_assert(_countof(sizes)==End-kCommonMarkCount);
void marks(MarkList& list) {
	list.add(Shade,Rail);
	list.add(ArcBase,End-1);
}

void platesForNight(Graphics& g,const Atlas& atlas) {
	plates::Plate p{g,atlas};
	p.at(Luna);
	// Fine gold astrolabe, lapis enamel and a cut crescent.
	p.disc(89,89,68,0x12112b,211);
	p.ring(89,89,74,1.3f,brass,182);
	p.ring(89,89,66,2,brass);
	p.ring(89,89,61,1,ivory,107);
	for (int i=0;i<48;++i) {
		const float a=i*6.283185f/48;
		const int x=89+int(roundf(70*cosf(a))), y=89+int(roundf(70*sinf(a)));
		if (i%6==0) p.star(x,y,7,ivory);
		else p.disc(x,y,1,brass,200);
	}
	p.poly(0x353068,{{89,23},{132,61},{89,146},{46,61}},125);
	p.poly(0x3c5685,{{89,23},{89,146},{46,61}},94);
	GraphicsPath moon;
	moon.AddBezier(46,101,51,157,124,163,137,102);
	moon.AddBezier(137,102,111,140,69,136,46,101);
	SolidBrush gold(plates::pigment(brass));
	g.FillPath(&gold,&moon);
	p.star(89,118,10,ivory);
	p.star(75,114,4,sea); p.star(103,114,4,sea);
	p.star(89,45,12,brass);
	p.ray(89,2,89,34,1.4f,brass);
	p.ray(89,148,89,176,1.4f,brass);
	p.star(89,161,12,sea);
	for (int side : {-1,1}) for (int i=0;i<4;++i) {
		const int x=89+side*(14+i*10);
		p.ray(x,36+i*4,x,52-i,1.5f,brass,178);
	}

	p.at(Feather);
	// One engraved wing. Mirroring the same plate locks the two tips together.
	p.poly(blue,{{0,21},{163,21},{221,4},{170,61},{103,62},{44,80},{0,46}},208);
	p.poly(brass,{{0,24},{156,18},{222,2},{198,21},{159,25}});
	p.poly(ivory,{{61,22},{160,18},{220,3},{190,15}});
	p.poly(brass,{{0,53},{190,48},{172,54},{47,58},{24,72}});
	for(int i=0;i<5;++i) {
		const int x=12+i*30,h=78-i*4;
		p.poly(brass,{{x,60},{x+30,58},{x+5,h}});
		p.poly(blue,{{x+4,61},{x+22,60},{x+6,h-3}});
	}
	p.ray(6,17,129,12,1.5f,brass,191);
	p.star(144,12,9,ivory);
	p.at(Plume);
	for (int i=0;i<8;++i) {
		const int x=i*25;
		p.poly(0xffffff,{{x+1,3},{x+25,2},{x+15,21},{x+1,22}});
		p.poly(0xa4c9da,{{x+1,22},{x+15,21},{x+1,13}});
		p.poly(0xffffff,{{x+2,4},{x+23,3},{x+20,7},{x+2,8}});
	}
	p.poly(0xffffff,{{201,2},{219,0},{194,18}});
	p.at(Nova);
	p.star(12,15,12,0xffffff);
	p.at(Niche);
	p.poly(brass,{{1,19},{37,0},{73,19},{73,69},{37,83},{1,69}});
	p.poly(blue,{{3,20},{37,4},{71,20},{71,67},{37,80},{3,67}});
	p.star(37,10,6,ivory); p.star(37,73,6,sea);
	// Draw both sizes at their native resolution so the bevel stays one texel wide.
	for (int key : {Prism,Facet}) {
		p.at(key);
		const bool active=key==Facet;
		const int r=active ? 39 : 33;
		const unsigned edge=active ? brass : 0xc1bad7;
		p.poly(0x110f28,{{r,1},{2*r-1,r},{r,2*r-1},{1,r}},204);
		p.poly(active ? 0xc9813a : 0x66639d,{{2,r},{r,1},{2*r-2,r},{r,r+4}},active ? 72 : 46);
		p.poly(edge,{{0,r},{r,0},{2*r,r},{r,4}},active ? 250 : 169);
		p.poly(edge,{{0,r},{r,2*r},{2*r,r},{r,2*r-3}},active ? 211 : 117);
		if (active) {
			p.star(r,5,4,ivory);
			p.ray(6,r,r,2*r-6,.95f,brass,161);
			p.ray(r,2*r-6,2*r-6,r,.95f,brass,161);
		}
	}
	p.at(Pennant);
	p.poly(0x100e29,{{0,2},{208,2},{260,39},{208,76},{0,76}},169);
	p.poly(0x45416b,{{0,6},{202,6},{244,34},{0,35}},93);
	p.poly(brass,{{0,1},{211,1},{250,28},{208,3}},175);
	p.poly(brass,{{0,77},{210,77},{249,50},{206,75}},131);
	p.ray(224,32,235,39,1.5f,brass,202);
	p.ray(224,46,235,39,1.5f,brass,202);
	p.star(245,39,5,ivory);
	p.at(Diadem);
	for (int j=0;j<3;++j) {
		const int x=45+(j-1)*20;
		p.star(x,15,j==1?13:7,0xffffff);
	}
	p.ray(2,15,15,15,1,0xffffff);
	p.ray(75,15,88,15,1,0xffffff);
}

void dead(const GlyphPainter& p) {
	Path(p,{{49,4},{61,4},{61,27},{85,27},{85,40},{61,40},{61,91},{49,91},{49,40},{21,40},{21,27},{49,27}});
}
void head(const GlyphPainter& p) {
	p.g.SetCompositingMode(CompositingModeSourceCopy);
	Profile(p,false);
	Path(p,{{55,11},{61,27},{77,34},{61,41},{55,59},{49,41},{32,34},{49,27}},true);
	Path(p,{{82,0},{85,10},{95,14},{85,17},{82,28},{79,17},{69,14},{79,10}});
	p.g.SetCompositingMode(CompositingModeSourceOver);
}
void wing(const GlyphPainter& p) {
	for(int i=0;i<3;++i) Path(p,{{4+32*i,5+25*i},{186,22+23*i},{177,39+23*i},{46+32*i,26+25*i}});
}
void enamel(int key,int,int,float u,float v,int h,float& a,float& l) {
	if (key==Shade) a=plates::corner(u,v);
	if (key<Bar || key>Rail) return;
	const float d=(std::min)(u,1-u)*18.f;
	a=coverage(h*(d-fabsf(v-.5f)));
	if (key==Rail) a*=.36f;
	if (key==Stripes) a*=.4f+.6f*coverage(1.f-fabsf(remainderf(u*190+v*6,6)));
	l=175+80*(1-v);
}
float edge(float v) { return 7+14*(2*v-1)*(2*v-1); }
void arc(const GaugeTexel& t,float& bed,float& live,float& trim) {
	const float d=t.x-t.cursor, k=1-fabsf(t.v*2-1);
	bed=coverage((4+3*k-fabsf(d))*t.scale);
	live=coverage((1.2f+2*k-fabsf(d))*t.scale);
	trim=coverage((.8f-fabsf(d+5+4*k))*t.scale);
}
unsigned needle(float x,float y) { return KeylineShade((fabsf(x)*1.6f+fabsf(y)-8)*.6f); }
unsigned sight(float x,float y) {
	const float u=fabsf(x),v=fabsf(y),r=MarkRadius(x,y);
	const float d=(std::max)(fabsf(u+v-11)*.707f-.88f,(std::min)(u,v)-4);
	if (r<1.55f) return ivory;
	if (d<=0) return y<0 ? brass : sea;
	if (fabsf(y+15)+2*u<4) return ivory;
	return (r<2.7f || d<1.05f) ? 0x151328 : 0;
}
}
static void voice(Graphics& g, int phase) {
	// Gilded central lozenge and hinged feather pairs.
	radio::facet(g,0xffd484,{{15,0},{23,10},{15,22},{7,10}});
	radio::facet(g,0x21183e,{{15,1},{22,10},{15,21},{8,10}});
	for (int side : {-1,1}) {
		const int tip=15+side*15, root=15+side*8;
		radio::facet(g,0xffda93,{{root,8},{tip,phase ? 1 : 4},{tip-side*2,10},{root,12}});
		radio::facet(g,phase ? 0x79f6ed : 0xada1fa,{{root,13},{tip-side*3,12},{root,17}});
	}
	radio::mic(g,15,0xfff6de);
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,sizes,_countof(sizes),marks,false,Panel,{30,90},190,0,
		L"Palatino Linotype",true,nullptr,7,7,false,false,dead,head,wing,platesForNight,enamel,
		arc,edge,needle,sight,plates::panel<Panel>};
	return art;
}
}
