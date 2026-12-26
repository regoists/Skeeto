#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::mw4 {
constexpr unsigned paper=0xf3f2ed, gold=0xffc170, ember=0xef6846, charcoal=0x131110;
constexpr Layout local{272,70,{Path::Across,20,252,55},209,23,22,96,23,paper,paper};
constexpr Layout overhead{136,46,{Path::Across,16,120,34},80,15,15,0,0,paper,0};

// The two rails share the roster's rake, rounded to whole design pixels.
constexpr int rise(bool compact) { return compact ? 4 : 8; }

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		const int top=compact ? 10 : 6, bottom=compact ? 20 : 22;
		p.ray(16,top,16,bottom,4,charcoal);
		p.ray(16,top,16,bottom,2,gold);
		p.poly(paper,{{12,top},{20,top},{16,top+4}});
		return;
	}
	const auto& layout=compact ? overhead : local;
	const int w=layout.w,h=layout.h;
	if(layer==Layer::Ground) {
		p.wash({0,0},{w,0},0x392a1e,charcoal,{{4,5},{w-4,5},{w-4,h-6},{4,h-6}},215);
		// Match the four registration corners on the ammo readout.
		for(int i=0;i<4;++i) {
			const int x=i&1 ? w-3 : 3, y=i&2 ? h-5 : 4;
			p.ray(x,y,x+(i&1 ? -10 : 10),y,1.5f,paper,225);
			p.ray(x,y,x,y+(i&2 ? -6 : 6),1.5f,paper,225);
		}
		const int x=compact ? 19 : 25, y=layout.timeY;
		for(int i=0;i<3;++i)
			p.ray(x+5*i,y-4,x+5*i,y+4,2.5f,gold,255-48*i);
		if(compact) p.poly(gold,{{63,40},{73,40},{68,45}});
		else p.ray(151,14,151,32,1,paper,128);
	}
	const bool live=layer==Layer::Fill;
	const auto& r=layout.rail;
	const int a=r.start,b=r.end,y=r.axis,dy=rise(compact);
	const int half=compact ? 2 : 3;
	p.poly(live ? paper : 0x716d65,{{a,y-half},{b,y-dy-half},{b,y-dy+half},{a,y+half}});
	// The narrow orange rail breaks once at half progress.
	const int top=y-(compact ? 6 : 9), thick=compact ? 2 : 3;
	for(int i=0;i<2;++i) {
		const int left=i ? w/2+2 : a, right=i ? b : w/2-2;
		const int start=top-i*dy/2, end=start-dy/2;
		p.poly(live ? ember : 0x684632,{{left,start},{right,end},{right,end+thick},{left,start+thick}});
	}
}

Lights move(const Motion& m) {
	const int y=m.y-int(rise(m.compact)*m.fraction+.5f);
	return {{m.x,y,213+int(42*pulse(m.phase))}};
}
constexpr Art design{local,overhead,render,move,820};
}

namespace hud_suite::mw4_suite {
const progress::Art& Interaction() { return progress::mw4::design; }
}
