#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::rush {
constexpr unsigned carbon=0x060e21, lime=0xd6ff37, frost=0xf3faff, electric=0x4d79ff;

void checks(Ink& p,int x,int y,int cell,int n) {
	for(int i=0;i<n;++i) for(int j=0;j<3;++j) {
		if((i+j)&1) continue;
		const int dx=x+i*cell-j*cell/3,dy=y+j*cell;
		p.poly(frost,{{dx,dy},{dx+cell,dy},{dx+cell-cell/3,dy+cell},{dx-cell/3,dy+cell}});
	}
}

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		if(compact) p.poly(frost,{{13,11},{17,16},{13,21},{16,21},{21,16},{16,11}});
		else p.poly(frost,{{13,8},{19,16},{12,24},{16,24},{24,16},{17,8}});
		p.ray(7,16,15,16,2,frost,147);
		return;
	}
	if(layer==Layer::Ground) {
		if(compact) {
			p.poly(carbon,{{7,27},{21,3},{127,3},{111,39},{1,39}},232);
			p.poly(electric,{{22,2},{51,2},{44,25},{15,25}});
			checks(p,26,6,5,4);
			p.poly(lime,{{108,3},{126,3},{120,15}});
		} else {
			p.wash({0,41},{187,7},0x001a41,carbon,{{9,41},{34,7},{286,7},{254,62},{0,62}},222);
			p.poly(electric,{{31,7},{181,7},{165,33},{15,33}});
			p.poly(lime,{{30,6},{74,6},{54,36},{11,36}});
			checks(p,34,11,7,4);
			p.poly(lime,{{11,38},{156,34},{153,38}});
			p.poly(electric,{{265,6},{286,6},{264,41}});
			p.poly(lime,{{293,5},{300,5},{277,42},{270,42}});
			p.ray(14,64,177,64,1.8f,0x76aaff);
		}
	}
	const int n=compact ? 9:14,step=compact ? 12:18;
	int left=compact ? 7:12;
	const int bottom=compact ? 36:59;
	for(int i=0;i<n;++i,left+=step) {
		const int rise=(compact ? 6:12)+i*i*(compact ? 6:12)/(n*n);
		const int top=bottom-rise;
		const int slant=compact ? 4:7;
		const unsigned tint=i==n-1 ? frost : (i>=n-4 ? lime : 0x87dfff);
		p.poly(layer==Layer::Fill ? tint:0x34476b,
			{{left, bottom},{left+slant,top},{left+step+slant-3,top},{left+step-3,bottom}});
	}
}

Lights move(const Motion& m) {
	const int y=m.y-int(m.fraction*m.fraction*(m.compact ? 3:6));
	return {{m.x,y,255},{m.x+int(13*m.phase),y,int(175*(1-m.phase))}};
}
constexpr Art design{
	{302,68,{Path::Across,12,268,53},216,21,23,116,20,frost,frost},
	{128,42,{Path::Across,7,116,33},80,14,15,0,0,frost,0},
	render,move,470};
}

namespace hud_suite::rush_suite {
const progress::Art& Interaction() { return progress::rush::design; }
}
