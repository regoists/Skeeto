#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::soda {
constexpr unsigned pop=0xff7399, fizz=0x66ffe2, ink=0x291844, vanilla=0xfffbe7, lemon=0xffec62;

void heart(Ink& p,int x,int y,int r,unsigned c) {
	p.disc(x-r+1,y-r/2,r,c);
	p.disc(x+r-1,y-r/2,r,c);
	p.poly(c,{{x-2*r+1,y-r/2},{x+2*r-1,y-r/2},{x+2*r-2,y+r/3},{x,y+r*2},{x-2*r+2,y+r/3}});
}

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		p.ring(16,16,3,1.5f,vanilla,233);
		p.disc(15,15,1,vanilla);
		p.star(21,10,3,lemon);
		return;
	}
	if(compact) {
		if(layer==Layer::Ground) {
			p.round(19,7,88,30,14,ink);
			p.round(22,9,82,26,13,0x523a87);
			p.poly(ink,{{54,36},{67,36},{58,43}});
			heart(p,22,21,11,ink);
			heart(p,22,21,9,vanilla);
			heart(p,22,21,8,0x755585);
			p.star(99,10,5,lemon);
		} else heart(p,22,21,8,pop);
		return;
	}
	if(layer==Layer::Ground) {
		// The glass is a real vertical gauge. Keep its straw and lid fixed.
		p.round(26,17,220,50,21,ink);
		p.round(26,21,216,40,18,vanilla);
		p.round(143,21,99,40,18,0x58348a);
		p.poly(ink,{{71,25},{76,6},{96,21},{109,21},{128,5},{134,25}});
		p.poly(pop,{{77,19},{79,12},{88,20}});
		p.poly(pop,{{116,20},{126,12},{128,19}});
		p.ray(35,23,41,6,8,ink);
		p.ray(41,6,56,6,8,ink);
		p.ray(35,23,41,6,3,pop);
		p.ray(41,6,56,6,3,pop);
		p.poly(ink,{{7,18},{62,18},{55,73},{14,73}});
		p.poly(vanilla,{{12,22},{57,22},{51,68},{18,68}});
		p.poly(0x826bb9,{{16,26},{53,26},{48,65},{21,65}});
		p.round(4,15,61,12,6,ink);
		p.round(8,17,53,7,3,pop);
		p.ray(15,19,37,19,2,vanilla);
		p.star(238,18,9,lemon);
		p.star(248,31,4,vanilla);
		for(int i=0;i<3;++i) heart(p,91+i*12,59,3,pop);
	} else {
		p.wash({34,26},{34,65},fizz,0x16acdc,{{16,26},{53,26},{48,65},{21,65}});
		p.disc(27,56,2,vanilla);
		p.disc(42,43,3,vanilla,168);
	}
	if(layer==Layer::Ground) {
		p.ray(19,32,22,50,2,vanilla,179);
		p.disc(25,57,2,vanilla,172);
	}
}

Lights move(const Motion& m) {
	const float t=m.phase;
	const int dx=int(6*sinf(t*6.283185f));
	const int rise=int((m.compact ? 8:14)*t);
	return {{m.x+dx,m.y-rise,int(255*pulse(t))},
		{m.x-dx,m.y+2,200,true}};
}

constexpr Art design{
	{256,78,{Path::Up,26,65,34},192,41,23,103,40,vanilla,ink},
	{112,46,{Path::Up,9,37,22},71,22,16,0,0,vanilla,0},
	render,move,1100};
}

namespace hud_suite::soda_suite {
const progress::Art& Interaction() { return progress::soda::design; }
}
