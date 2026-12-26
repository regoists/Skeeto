#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::dead_print {
constexpr unsigned tar=0x1d1918, stock=0xffedc8, blood=0xff5036;

void moth(Ink& p,int x,int y,int r) {
	for(int dir:{-1,1}) {
		const int end=x+dir*r;
		p.poly(tar,{{x,y},{x+dir*r*4/5,y-r/2},{end,y-r/2},{end-dir*2,y},
			{x+dir*r/2,y+2},{x+dir*r*2/3,y+r/3},{x+dir*r/3,y+r/2},{x,y+3}});
		p.disc(x+dir*r*2/3,y-r/5,(std::max)(1,r/8),blood);
		p.ray(x,y-2,x+dir*r/4,y-r/2,1.1f,tar);
	}
	p.disc(x,y,r/4,tar);
	p.disc(x,y-1,r/6,stock);
	p.ray(x,y+2,x,y+r/2,2.2f,tar);
}

void render(Ink& p,bool compact,Layer layer) {
	const int x=compact ? 8:16,y=compact ? 26:43,w=compact ? 106:236,h=compact ? 7:12;
	if(layer==Layer::Marker) {
		const int dy=compact ? 5:9;
		p.poly(tar,{{13,16-dy},{19,16-dy},{19,16+dy},{13,16+dy}});
		p.ray(16,17-dy,16,15+dy,2,stock);
		p.poly(blood,{{11,15-dy},{21,15-dy},{16,20-dy}});
		return;
	}
	if(layer==Layer::Ground) {
		if(compact) {
			p.poly(stock,{{4,5},{99,2},{118,5},{116,13},{120,19},{118,36},{78,36},{64,40},{57,36},{3,37}});
			p.poly(tar,{{36,5},{116,7},{115,23},{35,24}});
			moth(p,20,15,14);
		} else {
			// Torn ticket with a folded counterfoil and offset ink registration.
			p.poly(tar,{{5,12},{263,3},{264,55},{13,62}},202);
			p.poly(stock,{{4,6},{59,8},{62,5},{157,8},{253,3},{264,12},{260,19},{264,30},
				{261,39},{265,46},{261,58},{182,57},{175,60},{14,59},{4,54},{7,39},{3,31},{8,18}});
			p.poly(tar,{{156,9},{256,8},{255,37},{157,40}});
			p.poly(blood,{{152,10},{158,9},{158,38},{154,36}});
			moth(p,33,25,23);
			for(int i=0;i<8;++i) p.ray(63,9+4*i,63,11+4*i,1,tar,153);
			p.ray(72,35,141,34,1,tar,160);
			p.poly(blood,{{254,3},{264,13},{254,12}});
		}
		p.poly(tar,{{x-1,y-1},{x+w+1,y-1},{x+w+1,y+h+1},{x-1,y+h+1}});
		for(int i=0;i<w;i+=6) p.ray(x+i,y+1,x+i+3,y+1,1,stock,112);
	} else {
		p.poly(blood,{{x,y},{x+w,y},{x+w,y+h},{x,y+h}});
		for(int i=0;i<w;i+=4) p.ray(x+i,y+h-1,x+i+2,y+1,1,tar,34);
		for(int i=1;i<8;++i) p.ray(x+i*w/8,y+h,x+i*w/8,y+(i%2 ? h/2:0),1.3f,tar);
	}
	// A repeatable dry-brush grain, never randomized in Paint.
	for(int i=0;i<w/2;++i) {
		const int dx=i*73%w,dy=(i*17+i/3)%(layer==Layer::Fill ? h : y+h-6);
		p.ray(x+dx,6+dy+(layer==Layer::Fill ? y-6:0),x+dx+1,6+dy+(layer==Layer::Fill ? y-6:0),.8f,tar,90);
	}
}

Lights move(const Motion& m) { return {{m.x,m.y,255}}; }
constexpr Art design{
	{268,64,{Path::Across,16,252,49},207,24,21,107,23,stock,tar},
	{122,42,{Path::Across,8,114,30},76,15,14,0,0,stock,0},
	render,move,1000};
}

namespace hud_suite::dead_print_suite {
const progress::Art& Interaction() { return progress::dead_print::design; }
}
