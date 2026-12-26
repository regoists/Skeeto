#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::bf6 {
constexpr unsigned frost=0xedf8fc, green=0xaeff89, steel=0xbacdd5, ink=0x101920;
constexpr Layout local{280,64,{Path::Wings,16,264,48},211,23,22,98,23,frost,green};
constexpr Layout overhead{128,44,{Path::Wings,16,112,31},77,15,15,0,0,frost,0};

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		// One half of the selected weapon's split bracket. The two halves
		// meet at the center, then follow opposite edges of the live crop.
		const int d=compact ? 5 : 8;
		p.ray(16,16-d,16,16+d,4,ink);
		p.ray(16,16-d,16,16+d,2,frost);
		p.ray(16,16-d,20,16-d,2,frost);
		p.ray(16,16+d,20,16+d,2,frost);
		return;
	}
	const auto& layout=compact ? overhead : local;
	const int w=layout.w, bottom=layout.h-(compact ? 6 : 3);
	if(layer==Layer::Ground) {
		p.poly(ink,{{2,3},{w-2,3},{w-2,bottom},{2,bottom}},216);
		const int tab=compact ? 21 : 37;
		p.ray(3,3,tab,3,2,green);
		p.ray(w-tab,bottom,w-3,bottom,2,green);
		// Echo the chapter objective diamond beside the action or timer.
		const int x=compact ? 23 : 29, y=layout.timeY, d=compact ? 8 : 12;
		diamond(p,x,y,d,d,green);
		diamond(p,x,y,d-3,d-3,ink);
		diamond(p,x,y,compact ? 2 : 3,compact ? 2 : 3,green);
		const int divider=compact ? 40 : 156;
		p.ray(divider,y-d+1,divider,y+d-1,1.5f,steel,158);
		if(compact) p.poly(green,{{59,bottom},{69,bottom},{64,43}});
	}
	const auto& r=layout.rail;
	const int n=compact ? 4 : 8, half=compact ? 3 : 5;
	const int span=(r.end-r.start)/2;
	for(int side : {-1,1}) for(int i=0;i<n;++i) {
		const int x=w/2+side*(i*span/n);
		const int end=w/2+side*((i+1)*span/n-(i+1==n ? 0 : 1));
		p.poly(layer==Layer::Fill ? green : 0x44555e,
			{{x,r.axis-half},{end,r.axis-half},{end,r.axis+half},{x,r.axis+half}});
	}
}

Lights move(const Motion& m) {
	const int width=m.compact ? overhead.w : local.w;
	const int alpha=198+int(57*pulse(m.phase));
	return {{m.x,m.y,alpha},{width-m.x,m.y,alpha,true}};
}
constexpr Art design{local,overhead,render,move,740};
}

namespace hud_suite::bf6_suite {
const progress::Art& Interaction() { return progress::bf6::design; }
}
