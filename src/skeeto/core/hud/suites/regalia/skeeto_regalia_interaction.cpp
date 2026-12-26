#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::regalia {
constexpr unsigned velvet=0x031f25, jade=0x61ffd4, leaf=0xefbd64, ivory=0xfff1bb;

void jewel(Ink& p,int x,int y,int radius) {
	diamond(p,x,y,radius,radius,leaf);
	diamond(p,x,y,radius-2,radius-2,0x0e736e);
	p.poly(jade,{{x-radius+2,y},{x,y-radius+2},{x,y+radius-2}});
	p.star(x-1,y-2,3,ivory);
}

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		p.disc(16,16,10,leaf,38);
		p.star(16,16,compact ? 5:9,ivory);
		p.star(16,16,4,0xffffff);
		return;
	}
	const int cx=compact ? 68:150,y=compact ? 39:64;
	const bool live=layer==Layer::Fill;
	if(!live) {
		if(compact) {
			p.poly(velvet,{{8,13},{43,10},{68,4},{93,10},{128,13},{116,39},{68,47},{20,39}},223);
			p.ray(34,11,68,4,1.4f,leaf);
			p.ray(68,4,102,11,1.4f,leaf);
			jewel(p,cx,5,5);
		} else {
			p.wash({150,6},{150,79},0x175354,velvet,
				{{26,20},{91,13},{150,6},{209,13},{274,20},{238,67},{150,80},{62,67}},236);
			p.ray(150,7,266,19,1.3f,leaf);
			p.ray(34,19,150,7,1.3f,leaf);
			for(int dir:{-1,1}) {
				p.ray(cx+dir*39,13,cx+dir*53,6,1,leaf);
				p.ray(cx+dir*53,6,cx+dir*73,6,1,leaf);
				p.disc(cx+dir*75,6,2,ivory);
			}
			jewel(p,150,32,11);
			diamond(p,150,57,2,4,ivory);
		}
	}
	// Separate fan leaves hinge about the central jewel. The gilt eye at
	// each tip illuminates as the two reveal edges travel outward.
	const int count=compact ? 5:9;
	for(int side:{-1,1}) {
		for(int i=0;i<count;++i) {
			const int w=compact ? 11:15;
			const int dx=(compact ? 4:6)+i*w;
			const int rise=(compact ? 12:24)*i*i/(count*count);
			const int x=cx+dx*side, tip=x+(w+1)*side, yy=y-rise;
			p.poly(live ? leaf:0x97855c,{{x,yy},{tip,yy-(compact ? 8:13)},{tip-side,yy+2},
				{x,yy+(compact ? 4:8)}});
			p.poly(live ? 0x00877b:0x163634,{{x+side,yy+1},{tip-side*2,yy-(compact ? 5:9)},
				{tip-side*2,yy+1},{x+side,yy+(compact ? 3:6)}});
			p.disc(tip-side*4,yy-1,compact ? 1:2,live ? jade:0x79744f);
		}
	}
	if(!live) jewel(p,cx,y+(compact ? 5:10),compact ? 6:9);
}

Lights move(const Motion& m) {
	const int cx=m.compact ? 68:150;
	const int height=m.compact ? 11:22;
	const int y=m.y-int(m.fraction*m.fraction*height);
	const int a=114+int(141*pulse(m.phase));
	return {{m.x,y,a},{2*cx-m.x,y,a}};
}
constexpr Art design{
	{300,86,{Path::Wings,8,292,64},209,30,22,91,30,ivory,ivory},
	{136,52,{Path::Wings,8,128,39},68,20,14,0,0,ivory,0},
	render,move,1230};
}

namespace hud_suite::regalia_suite {
const progress::Art& Interaction() { return progress::regalia::design; }
}
