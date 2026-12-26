#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::vesper {
constexpr unsigned navy=0x151131, violet=0xc4a5ff, gold=0xffd782, frost=0xfff7de;

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		if(compact) {
			diamond(p,16,16,4,6,navy);
			diamond(p,16,16,3,5,gold);
			p.star(16,16,3,frost);
			return;
		}
		p.disc(16,16,9,violet,48);
		diamond(p,16,16,6,9,navy);
		diamond(p,16,16,4,7,gold);
		p.star(16,16,5,frost);
		return;
	}
	const int cx=compact ? 69:153, y=compact ? 36:60;
	const int length=compact ? 62:139;
	if(layer==Layer::Ground) {
		if(compact) {
			p.poly(navy,{{25,8},{69,1},{113,8},{108,32},{69,46},{30,32}},223);
		} else {
			p.wash({153,0},{153,72},0x453263,navy,{{80,11},{153,4},{226,11},{209,61},{153,76},{97,61}},228);
			p.arc(153,38,38,196,27,1,gold,205);
			p.arc(153,38,38,317,27,1,gold,205);
			for(int d:{-1,1}) {
				p.ray(cx+d*60,14,cx+d*89,18,1.3f,violet);
				p.star(cx+d*62,14,4,gold);
			}
		}
		p.disc(cx,y+3,compact ? 6:9,gold);
		p.disc(cx+3,y,compact ? 6:9,navy);
		p.star(cx+2,y+2,compact ? 3:5,frost);
	}
	const int gap=compact ? 8:12;
	for(int side:{-1,1}) {
		const int root=cx+side*gap, tip=cx+side*length;
		const int rise=compact ? 13:27;
		const int k=layer==Layer::Fill ? 255:129;
		for(int i=0;i<3;++i) {
			const int yy=y+3+i*(compact ? 3:5);
			const int xx=tip-side*i*(compact ? 7:16);
			const int head=yy-rise+(compact ? 3:4)*i;
			p.poly(layer==Layer::Fill ? (i==0 ? frost:i==1 ? 0xbfa5ff:0x8ff4ed) : 0x726a97,
				{{root,yy},{xx+side*2,head},{xx-side*(compact ? 7:12),head+(compact ? 6:10)},
					{root+side*3,yy+(compact ? 2:4)}},k);
		}
		p.ray(root,y+1,tip,y+1-rise,1.3f,layer==Layer::Fill ? gold:navy,245);
	}
}

Lights move(const Motion& m) {
	const int cx=m.compact ? 69:153;
	const int rise=m.compact ? 13:27;
	const int x=(std::max)(m.x,cx+(m.compact ? 8:12));
	const int y=m.y+2-int(rise*m.fraction);
	const int alpha=182+int(73*pulse(m.phase));
	return {{x,y,alpha},{2*cx-x,y,alpha,true}};
}

constexpr Art design{
	{306,82,{Path::Wings,12,294,60},153,40,19,153,18,frost,gold},
	{138,48,{Path::Wings,5,133,36},69,16,15,0,0,frost,0},
	render,move,1340};
}

namespace hud_suite::vesper_suite {
const progress::Art& Interaction() { return progress::vesper::design; }
}
