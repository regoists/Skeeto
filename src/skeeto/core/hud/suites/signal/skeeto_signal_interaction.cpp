#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::signal {
constexpr unsigned charcoal=0x07171b, mint=0x76ffd1, saffron=0xffbe35, paper=0xfff5d5;

void equalizer(Ink& p,int x,int y,int size) {
	const int heights[]={2,4,3,7,10,6,3,5,2};
	for(int i=0;i<9;++i) {
		const int h=heights[i]*size/10;
		p.ray(x+(i-4)*size/3,y-h,x+(i-4)*size/3,y+h,size*.18f,saffron);
	}
}

void render(Ink& p,bool compact,Layer layer) {
	const int x=compact ? 12:25, y=compact ? 31:47;
	const int w=compact ? 108:234, h=compact ? 5:10;
	if(layer==Layer::Marker) {
		const int dy=compact ? 5:8;
		p.poly(charcoal,{{15,16-dy},{20,16-dy},{17,16+dy},{12,16+dy}});
		p.poly(paper,{{15,16-dy},{18,16-dy},{16,15+dy},{13,15+dy}});
		p.poly(saffron,{{10,14-dy},{22,14-dy},{16,19-dy}});
		return;
	}
	if(layer==Layer::Ground) {
		if(compact) {
			p.poly(charcoal,{{10,4},{131,4},{119,39},{1,39}},205);
			p.ray(11,4,42,4,2,mint);
			equalizer(p,33,17,8);
			p.poly(saffron,{{60,39},{71,39},{65,44}});
		} else {
			p.wash({17,20},{252,62},charcoal,0x143339,{{17,6},{279,6},{262,61},{1,61}},192);
			p.poly(mint,{{17,6},{72,6},{70,10},{16,10}});
			for(int i=0;i<6;++i) {
				const int a=231+7*i;
				p.poly(saffron,{{a,6},{a+4,6},{a+2,12},{a-2,12}},90+25*i);
			}
			for(int j=0;j<8;++j) for(int i=0;i<10-j;++i)
				p.disc(18+4*i,14+4*j,1,mint,68-6*i);
			equalizer(p,47,28,14);
			p.poly(paper,{{164,16},{167,16},{160,38},{157,38}},160);
			p.ray(2,62,112,62,1,saffron,204);
		}
	}
	const int n=compact ? 12:18;
	for(int i=0;i<n;++i) {
		const int a=x+i*w/n, b=x+(i+1)*w/n-1, tilt=h/3;
		p.poly(layer==Layer::Fill ? mint:0x89a3a0,{{a+tilt,y},{b,y},{b-tilt,y+h},{a,y+h}},
			layer==Layer::Fill ? 255:93);
	}
}

Lights move(const Motion& m) {
	return {{m.x,m.y,191+int(64*pulse(m.phase))}};
}

constexpr Art design{
	{280,68,{Path::Across,25,259,52},215,26,23,112,27,paper,paper},
	{132,46,{Path::Across,12,120,34},82,17,15,0,0,paper,0},
	render,move,720};
}

namespace hud_suite::signal_suite {
const progress::Art& Interaction() { return progress::signal::design; }
}
