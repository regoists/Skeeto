#include "hud/suites/bloom/skeeto_bloom_suite.h"
#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::bloom {
using bloom_suite::flower;
using bloom_suite::leaf;
constexpr unsigned deep=0x311631, plum=0x713254, pearl=0xfff2e1, rose=0xff9ac3, honey=0xffdb91;

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		flower(p,16,16,compact ? 6:10,-9,true);
		p.star(16,16,4,pearl);
		return;
	}
	const int y=compact ? 36:56;
	const int x=compact ? 20:49,end=compact ? 107:255;
	const bool live=layer==Layer::Fill;
	if(!live) {
		if(compact) {
			p.round(12,6,102,35,15,deep,224);
			p.curve({4,33},{11,0},{27,29},{39,2},2.5f,plum);
			leaf(p,23,18,34,14);
			flower(p,15,18,13,18,true);
			flower(p,32,10,6,-12,false);
			p.ray(103,36,103,44,1,honey);
			p.disc(103,44,2,rose);
		} else {
			p.wash({109,4},{119,64},0x652848,deep,{{30,16},{203,10},{248,23},{263,47},{199,65},
				{100,65},{32,59}},211);
			p.curve({10,62},{29,18},{43,25},{109,6},4,deep);
			p.curve({9,62},{26,19},{51,25},{109,6},1.2f,honey);
			p.curve({186,12},{229,9},{207,28},{265,32},1.4f,honey);
			leaf(p,46,33,-58,27);
			leaf(p,44,28,15,24);
			leaf(p,62,22,58,16);
			leaf(p,240,31,28,21);
			leaf(p,239,30,-19,14);
			flower(p,33,36,23,-19,true);
			flower(p,58,16,12,15,false);
			flower(p,235,26,10,15,true);
			p.disc(258,24,2,rose);
			p.ray(232,55,232,68,1,honey);
			p.disc(232,68,3,rose);
			p.star(223,11,4,honey);
		}
	}
	const int mid=(x+end)/2;
	p.curve({x,y},{mid-16,y-6},{mid+25,y+6},{end,y-3},compact ? 4:6,live ? rose:0x885372);
	p.curve({x,y-1},{mid-16,y-7},{mid+25,y+5},{end,y-4},1.35f,live ? pearl:0xa77590);
	const int buds=compact ? 5:9;
	for(int i=0;i<buds;++i) {
		const int px=x+5+i*(end-x-9)/(buds-1);
		const int py=y+(i%2 ? 3:-3);
		p.disc(px,py,compact ? 2:3,live ? honey:0x925474);
		if(!compact) p.disc(px,py,1,pearl,live ? 255:83);
	}
}
Lights move(const Motion& m) {
	const float t=m.fraction;
	const int y=m.y+int(std::round(18*t*(1-t)*(2*t-1)-3*t*t*t));
	return {{m.x,y,255},{m.x+int(8*sinf(m.phase*6.283f)),y+int(11*m.phase),int(98*pulse(m.phase))}};
}
constexpr Art design{
	{272,74,{Path::Across,46,258,56},182,30,21,108,32,pearl,0xffc4d9},
	{122,50,{Path::Across,18,109,36},72,17,15,0,0,pearl,0},
	render,move,1820};
}

namespace hud_suite::bloom_suite {
const progress::Art& Interaction() { return progress::bloom::design; }
}
