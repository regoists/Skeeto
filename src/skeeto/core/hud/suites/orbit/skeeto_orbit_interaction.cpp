#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::orbit {
constexpr unsigned deep=0x02122d, cyan=0x5ff5ff, amber=0xffbe55, ice=0xeafaff;

void render(Ink& p,bool compact,Layer layer) {
	const int x=compact ? 24:45,y=compact ? 25:44,r=compact ? 16:33;
	if(layer==Layer::Marker) {
		p.disc(16,16,7,cyan,41);
		p.disc(16,16,4,deep);
		p.disc(16,16,3,amber);
		p.disc(15,15,1,ice);
		return;
	}
	if(layer==Layer::Fill) {
		p.ring(x,y,r,compact ? 3.5f : 5.f,cyan);
		p.ring(x,y,r-1,1,ice,207);
		return;
	}
	if(compact) {
		p.round(21,9,83,32,15,deep,216);
		p.ray(46,39,89,39,1,cyan,158);
		p.poly(amber,{{51,42},{59,42},{55,46}});
	} else {
		p.wash({52,22},{208,81},deep,0x0f4375,{{44,15},{183,15},{213,44},{183,73},{44,73}},213);
		p.ray(70,15,179,15,1,cyan);
		p.ray(70,73,179,73,1,cyan,164);
		for(int i=0;i<3;++i) {
			const int start=167+7*i;
			p.ray(start,22,start+20,42,2,cyan,55+i*50);
			p.ray(start,66,start+20,46,2,cyan,55+i*50);
		}
		p.disc(192,44,2,amber);
	}
	p.disc(x,y,r+5,deep,239);
	p.ring(x,y,r,compact ? 3.5f:5.f,0x35577a);
	p.arc(x,y,r+6,128,107,1,cyan,212);
	p.arc(x,y,r+6,242,41,1.3f,amber);
	p.arc(x,y,r-6,42,134,1,cyan,116);
	p.disc(x,y,compact ? 5:11,0x136497);
	p.disc(x-1,y-1,compact ? 3:8,cyan,200);
	const auto save=p.g.Save();
	p.g.TranslateTransform(float(x),float(y));
	p.g.RotateTransform(-30);
	Gdiplus::Pen pen(plates::pigment(ice),compact ? 1.f:1.5f);
	p.g.DrawEllipse(&pen,-r*2/3,-r/7,r*4/3,r*2/7);
	p.g.Restore(save);
}

Lights move(const Motion& m) {
	const float a=m.phase*6.2831853f;
	const int radius=m.compact ? 16:33;
	const int cx=m.compact ? 24:45,cy=m.compact ? 25:44;
	const float angle=6.2831853f*m.fraction;
	return {{cx+int(std::round(radius*sinf(angle))),cy-int(std::round(radius*cosf(angle))),255},
		{cx+int(.58f*radius*cosf(a)),cy+int(.58f*radius*sinf(a)),99}};
}
constexpr Art design{
	{216,88,{Path::Orbit,8,80,45},130,53,25,130,29,ice,cyan},
	{108,50,{Path::Orbit,7,43,24},72,24,16,0,0,ice,0},
	render,move,2500};
}

namespace hud_suite::orbit_suite {
const progress::Art& Interaction() { return progress::orbit::design; }
}
