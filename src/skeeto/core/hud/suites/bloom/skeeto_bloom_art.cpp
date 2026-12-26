#include "hud/suites/bloom/skeeto_bloom_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_plates.h"

namespace hud_suite::bloom_suite {
using namespace Gdiplus;
namespace {
constexpr Size sizes[]={{256,113},{98,98},{19,16},{214,50},{66,83},{86,86},{123,53},{26,26},{26,26},{154,116},{171,57},{344,108}};
static_assert(_countof(sizes)==End-kCommonMarkCount);
constexpr unsigned petalPink=0xff88b9, pearl=0xfff6e9, pollen=0xffde92, berry=0x922c71, plum=0x381a41;
void marks(MarkList& list) {
	list.add(Shade,Track);
	list.add(ArcBase,End-1);
}

void death(const GlyphPainter& p) {
	p.g.FillEllipse(&p.ink,11,9,81,67);
	Path(p,{{31,62},{72,62},{68,89},{59,85},{52,93},{44,85},{36,89}});
	p.g.FillEllipse(&p.hole,19,36,26,21);
	p.g.FillEllipse(&p.hole,58,36,26,21);
	Path(p,{{51,52},{60,67},{51,63},{43,67}},true);
	Path(p,{{49,30},{37,15},{47,10},{51,14},{55,10},{65,15}},true);
}
void head(const GlyphPainter& p) {
	p.g.SetCompositingMode(CompositingModeSourceCopy);
	Profile(p,false);
	p.g.FillEllipse(&p.hole,10,5,51,51);
	for(int i=0;i<5;++i) {
		const auto saved=p.g.Save();
		p.g.TranslateTransform(35,30);
		p.g.RotateTransform(72.f*i);
		Path(p,{{0,-4},{-9,-15},{-7,-23},{-3,-25},{0,-20},{3,-25},{7,-23},{9,-15}});
		p.g.Restore(saved);
	}
	p.g.SetCompositingMode(CompositingModeSourceOver);
}
void wing(const GlyphPainter& p) {
	for(int i=0;i<4;++i) {
		const auto saved=p.g.Save();
		p.g.TranslateTransform(20.f+44*i,56.f-16*(i%2));
		p.g.RotateTransform(-41.f+27*i);
		p.g.FillEllipse(&p.ink,-10,-25,20,50);
		p.g.Restore(saved);
	}
}

// One notched petal master, shaded from the heart to a pale rim. The bud,
// leaf clusters, voice and full flower all keep the same petal silhouette.
void petal(Graphics& g,unsigned heart,unsigned edge) {
	GraphicsPath path;
	path.AddBezier(0,1,-7,0,-25,-29,-9,-43);
	path.AddBezier(-9,-43,-5,-45,-2,-39,0,-37);
	path.AddBezier(0,-37,3,-42,7,-47,12,-41);
	path.AddBezier(12,-41,23,-26,9,-3,0,1);
	LinearGradientBrush brush(Point(-5,2),Point(4,-44),plates::pigment(heart),plates::pigment(edge));
	g.FillPath(&brush,&path);
	Pen outline(plates::pigment(pearl,191),1.45f);
	g.DrawPath(&outline,&path);
	Pen rib(plates::pigment(pearl,124),1.35f);
	g.DrawBezier(&rib,0,-5,8,-17,6,-31,6,-34);
	g.DrawBezier(&rib,0,-5,-6,-9,-11,-25,-10,-33);
}

} // namespace

void flower(plates::Ink& p,int x,int y,int radius,float turn,bool light) {
	auto& g=p.g;
	const auto state=g.Save();
	g.TranslateTransform(REAL(x),REAL(y));
	g.RotateTransform(turn);
	g.ScaleTransform(radius/45.f,radius/45.f);
	for (int j=0;j<5;++j) {
		petal(g,light ? 0xf472a2 : 0xb12976,light ? pearl : 0xffa6ce);
		g.RotateTransform(72.f);
	}
	p.disc(0,0,9,berry,134);
	for(int i=0;i<10;++i) {
		const int tip=i&1 ? 11 : 15;
		p.ray(0,0,0,-tip,1.2f,pollen);
		p.disc(0,-tip,2,pearl);
		g.RotateTransform(36.f);
	}
	p.disc(0,0,4,pollen);
	g.Restore(state);
}
void leaf(plates::Ink& p,int x,int y,float turn,int size) {
	const auto state=p.g.Save();
	p.g.TranslateTransform(REAL(x),REAL(y));
	p.g.RotateTransform(turn);
	p.g.ScaleTransform(size/24.f,size/24.f);
	p.wash({0,0},{0,-25},0x4a255b,0x87dfd1,{{0,0},{-6,-10},{-5,-19},{0,-24},{6,-13},{4,-5}});
	p.ray(0,0,0,-20,.84f,pearl,148);
	p.g.Restore(state);
}

namespace {
void bough(plates::Plate& p) {
	auto& g=p.g;
	Pen wood(plates::pigment(plum),5.f),silk(plates::pigment(0xffb08e),1.25f);
	Pen branch(plates::pigment(0x713055),2.8f);
	g.DrawBezier(&wood,2,77,91,8,116,139,253,91);
	g.DrawBezier(&silk,2,74,91,5,116,136,253,88);
	g.DrawBezier(&branch,28,60,56,39,54,20,98,9);
	g.DrawBezier(&branch,81,60,137,64,156,19,211,31);
	g.DrawBezier(&branch,155,94,109,77,93,111,62,96);
	g.DrawBezier(&silk,18,94,66,50,136,127,249,81);
	leaf(p,51,39,-30,24);leaf(p,48,40,55,20);
	leaf(p,167,36,38,21);leaf(p,185,29,-16,20);
	leaf(p,75,62,-28,30);leaf(p,77,63,138,22);
	leaf(p,150,93,-75,24);leaf(p,158,95,32,19);
	leaf(p,209,101,63,25);
	for(int i : {0,1,2}) {
		p.disc(105+i*7,48-i*7,3,petalPink);
		p.disc(106+i*7,47-i*7,1,pearl);
	}
	flower(p,25,63,22,33,false);
	flower(p,73,20,15,6,true);
	flower(p,104,9,8,10,false);
	flower(p,200,30,13,56,false);
	flower(p,146,42,16,-8,true);
	flower(p,59,65,32,-18,true);
	flower(p,95,71,15,-12,false);
	flower(p,123,89,21,48,true);
	flower(p,175,95,12,2,false);
	p.star(139,12,5,pollen);p.star(32,94,4,pollen);p.star(236,41,5,pearl);
}

void paperLantern(plates::Plate& p) {
	auto& g=p.g;
	LinearGradientBrush wash(Point(3,0),Point(63,0),plates::pigment(0xbd3466),plates::pigment(0xffddb2));
	g.FillEllipse(&wash,4,11,58,56);
	p.ring(33,39,28,1,pearl);
	Pen rib(plates::pigment(0x92265b,140),1.4f);
	g.DrawEllipse(&rib,14,12,38,54);
	g.DrawEllipse(&rib,25,12,16,54);
	p.ray(33,0,33,12,2,pearl);
	for(int y : {8,62}) {
		p.round(19,y,28,8,2,plum);
		p.ray(19,y+2,47,y+2,1,pollen);
	}
	for(int x=31;x<=35;x+=2) p.ray(x,69,x,82-abs(33-x),1.6f,pollen);
	p.disc(33,71,3,petalPink);
}

// A miniature landscape between the title and the falling petals. Bake
// the moon, distant ridge, roofs and their broken reflection as one plate.
void moonrise(plates::Plate& p) {
	auto& g=p.g;
	constexpr unsigned dusk=0x391a47, haze=0xbb7089;
	for(int i=7;i>0;--i) p.disc(83,49,37+2*i,0xff9179,17);
	LinearGradientBrush moon(Point(0,9),Point(0,91),plates::pigment(0xfff8ce),plates::pigment(0xffb790));
	g.FillEllipse(&moon,44,10,78,78);
	p.poly(haze,{{10,80},{49,60},{62,57},{89,65},{117,55},{151,76},{111,82}},219);
	p.poly(0x71385e,{{3,80},{36,71},{57,63},{67,66},{94,70},{118,60},{151,72},{129,83},{40,82}});
	p.poly(dusk,{{3,78},{14,74},{40,78},{56,71},{99,72},{134,60},{153,80},{107,84},{44,82}});
	p.ray(23,85,127,85,1.5f,pearl,162);
	for(int i=0;i<9;++i) {
		const int mid=85+(i%3)*4-4,len=29-i*3;
		p.ray(mid-len,88+i*3,mid+len,88+i*3,1.8f,pollen,208-i*18);
		if(i%2==0) p.ray(mid-len-24,86+i*3,mid-len-7,86+i*3,1,petalPink,152);
	}
	p.ray(50,22,50,46,1.4f,dusk);
	for(int j=0;j<3;++j) {
		const int y=38+13*j,h=14+j*4;
		p.poly(dusk,{{50-h,y-3},{43,y-5},{50,y-12},{57,y-5},{50+h,y-3},
			{50+h-6,y+1},{63,y+1},{61,y+13},{39,y+13},{37,y+1},{57-h,y+1}});
		p.ray(50-h+3,y,47+h,y,.83f,petalPink,136);
		for(int x : {44,50,56}) p.ray(x,y+3,x,y+6,2,pollen);
	}
	for(int i=0;i<3;++i) {
		const int x=74+13*i,y=37-5*(i&1)-4*i;
		p.ray(x,y,x+4,y+3,1.1f,dusk);
		p.ray(x+4,y+3,x+9,y-1,1.1f,dusk);
	}
	p.ray(104,38,144,38,1.2f,pearl,158);
	p.ray(111,41,128,41,1.6f,pearl,203);
	p.star(32,16,4,pollen);
	p.star(132,22,3,pearl);
}

void silk(plates::Plate& p) {
	Pen thread(plates::pigment(0xffc89e,164),1.4f);
	p.g.DrawBezier(&thread,1,34,53,46,113,20,167,33);
	p.g.DrawBezier(&thread,1,29,72,39,93,20,142,25);
	p.star(155,29,4,pearl);
	p.star(36,31,2,pollen);
	leaf(p,126,31,32,20);
	flower(p,116,27,12,-14,false);
	flower(p,138,29,16,15,true);
}

void platesForBloom(Graphics& g,const Atlas& atlas) {
	plates::Plate p{g,atlas};
	p.at(Moonrise);moonrise(p);
	p.at(Silk);silk(p);
	p.at(Bough);bough(p);
	p.at(Blossom);flower(p,49,49,48,8,true);
	p.at(Petal);
	g.TranslateTransform(4,15);g.RotateTransform(39);g.ScaleTransform(.36f,.4f);
	petal(g,0xfb6f9d,pearl);
	p.at(Cloud);
	for (int y : {13,29,39}) {
		const int x=y==13 ? 37 : y==29 ? 3 : 61;
		p.round(x,y,211-x-2*(y-13),7,3,0xffffff,183);
		p.ray(x+12,y-4,194-2*(y-13),y-4,1.2f,0xffffff,168);
	}
	p.disc(71,21,14,0xffffff,150);p.disc(94,18,17,0xffffff,159);
	p.disc(118,23,10,0xffffff,170);
	p.at(Lantern);paperLantern(p);
	p.at(Wreath);
	p.disc(43,43,39,0x26152f,221);
	for(int i=0;i<6;++i) {
		const auto st=g.Save();
		g.TranslateTransform(43,43);g.RotateTransform(i*60.f);
		Pen brush(plates::pigment(i%2 ? pearl : petalPink),1.7f);
		g.DrawArc(&brush,-39,-39,78,78,-118,52);
		p.disc(0,-39,2,pollen);
		g.Restore(st);
	}
	p.ring(43,43,35,1,petalPink,164);
	flower(p,70,70,13,4,true);
	p.at(Spray);
	Pen tendril(plates::pigment(pollen),1.6f);
	g.DrawBezier(&tendril,3,39,43,54,69,-1,119,17);
	leaf(p,61,23,-35,19);leaf(p,61,23,129,24);
	flower(p,30,33,16,-31,true);
	flower(p,89,17,14,9,false);
	p.at(Bud);flower(p,13,13,13,-12,true);
	p.at(Pip);
	p.disc(13,13,12,0xffffff);
	p.ring(13,13,10,1.1f,pearl);
}

void finish(int key,int,int,float u,float v,int height,float& alpha,float& luma) {
	if(key<Bar || key>Track) return;
	const float x=(std::min)(u,1-u)*height*(key<=Rail ? 14.f : 10.f);
	const float y=fabsf(v-.5f)*height;
	const float dx=(std::max)(.47f*height-x,0.f);
	const float distance=.47f*height-sqrtf(dx*dx+y*y);
	const float shape=coverage(distance);
	if(key==Rail || key==Track) alpha=shape*(.19f+.36f*coverage(1.f-distance));
	else {
		if(key==Stripes || key==Buffer) alpha*=shape;
		else alpha=shape;
		luma=184+48*(1-v)+23*coverage(1.f-fabsf(v-.25f)*height);
	}
}

// The right-hand branch and the moving star share a circle about the sight.
// Convert its screen-space x to the local column of the cached gauge mask.
float stem(float v) {
	const float y=(v-.5f)*gaugeSize.h;
	return sqrtf(72.f*72.f-y*y)-gaugeOffset;
}
void leaves(const GaugeTexel& t,float& bed,float& live,float& trim) {
	// Split tip, rounded shoulders and a taper toward the outside vein.
	const float y=remainderf(t.y-6,12),x=fabsf(t.x-t.cursor-y*.29f);
	const float edge=4.35f-.105f*(y+1.5f)*(y+1.5f)-x;
	const float d=(std::min)(edge,y+3.65f+.8f*x);
	const float vein=fabsf(t.x-t.cursor-5.85f);
	live=coverage(d*t.scale);
	bed=coverage((std::max)(d+1.45f,1.75f-vein)*t.scale);
	trim=coverage((.8f-vein)*t.scale);
}
unsigned pointer(float x,float y) {
	const float u=fabsf(x),v=fabsf(y);
	return KeylineShade((std::min)(u,v)+.28f*(std::max)(u,v)-1.7f);
}
unsigned sight(float x,float y) {
	const float u=fabsf(x),v=fabsf(y),r=x*x+y*y;
	const float a=(std::max)(u,v)-10.f,b=(std::min)(u,v);
	const float f=.37f*a*a+b*b;
	if(r<3.7f) return 0xfff8c1;
	if(f<6.7f && (a<1 || b>.6f)) return y<0 ? 0xffa4c9 : 0xb7fff0;
	if(r<8.f || f<12.f) return 0x481637;
	return 0;
}
void voice(Graphics& g,int phase) {
	SolidBrush dark(radio::ink(plum));
	g.FillEllipse(&dark,1,1,20,20);
	radio::mic(g,11,pearl);
	const auto saved=g.Save();
	g.TranslateTransform(19,phase ? 12.f : 18.f);
	g.RotateTransform(phase ? 44.f : 30.f);g.ScaleTransform(.23f,.27f);
	petal(g,petalPink,pearl);
	g.Restore(saved);
	SolidBrush dot(radio::ink(pollen));
	g.FillEllipse(&dot,24,phase ? 13 : 4,4,4);
}
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,sizes,_countof(sizes),marks,false,Panel,gaugeSize,154,191,
		L"Constantia",true,nullptr,7,7,false,false,death,head,wing,platesForBloom,finish,
		leaves,stem,pointer,sight,plates::panel<Panel>};
	return art;
}
}
