#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::koi {
constexpr unsigned silk=0xfff6d8, sumi=0x14191f, vermilion=0xff5737, water=0x6bf0c7, gilt=0xffc66b;

void ripples(Ink& p,int x,int y,int radius) {
	p.disc(x,y,radius,sumi,234);
	for(int i=0;i<3;++i) {
		const int r=radius*(i+1)/4+2;
		p.arc(x,y,r,-56,202,1.5f,water,180-20*i);
		p.arc(x,y,r,168,84,1,gilt,189);
	}
	p.disc(x+1,y,3,vermilion);
}

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		if(compact) {
			p.poly(sumi,{{4,10},{13,13},{20,11},{26,16},{21,21},{14,20},{4,22},{8,16}});
			p.poly(silk,{{6,12},{14,15},{19,12},{25,16},{20,20},{13,18},{6,20},{10,16}});
			p.disc(20,15,2,vermilion);
			p.disc(14,17,1,vermilion);
			return;
		}
		// A red-capped koi. The white stroke separates the fins from the water.
		p.poly(sumi,{{7,16},{2,8},{12,12},{22,10},{29,15},{26,21},{15,22},{11,19},{1,23}});
		p.poly(silk,{{9,16},{4,11},{12,14},{20,11},{26,13},{28,16},{24,20},{16,20},{11,18},{4,21}});
		p.poly(silk,{{17,13},{12,7},{20,12}});
		p.poly(silk,{{14,19},{12,24},{21,19}});
		p.disc(23,15,3,vermilion);
		p.disc(16,17,2,vermilion);
		p.disc(25,14,1,sumi);
		return;
	}
	const int x=compact ? 15:29,y=compact ? 33:50,end=compact ? 112:250;
	const int t=compact ? 4:7;
	if(layer==Layer::Ground) {
		if(compact) {
			p.poly(sumi,{{11,8},{111,4},{105,8},{119,7},{109,27},{115,37},{13,39}},202);
			ripples(p,19,18,14);
			p.poly(vermilion,{{93,5},{101,4},{102,17},{94,18}});
			p.ray(96,8,100,11,1,silk);
		} else {
			p.poly(sumi,{{8,17},{60,11},{237,6},{217,10},{259,7},{242,22},{265,19},
				{233,52},{249,54},{135,57},{147,59},{26,57},{9,51},{22,38}},215);
			p.ray(53,11,183,6,1,sumi,195);
			p.ray(230,13,263,12,1.5f,sumi,178);
			p.ray(61,41,206,39,1,gilt,165);
			ripples(p,35,31,25);
			p.poly(vermilion,{{221,7},{240,6},{240,29},{222,30}});
			p.ray(225,12,235,11,1.2f,silk);
			p.ray(229,10,230,25,1.2f,silk);
			p.ray(225,20,235,15,1.2f,silk);
			p.ray(236,23,231,20,1.2f,silk);
			p.disc(64,10,2,vermilion);
		}
	}
	const unsigned ink=layer==Layer::Fill ? water:0x587571;
	const int mid=(end+x)/2;
	p.curve({x,y},{x+21,y-t},{mid-20,y+t},{mid,y},float(t),ink);
	p.curve({mid,y},{mid+19,y-t},{end-26,y+t},{end,y-1},float(t),ink);
	p.curve({x+2,y+2},{x+32,y-5},{end-39,y+8},{end-2,y},1.f,layer==Layer::Fill ? silk:gilt,164);
}

Lights move(const Motion& m) {
	const int bob=int(std::round((m.compact ? -1.f:-2.f)*sinf(12.56637f*m.fraction)+sinf(m.phase*6.283185f)));
	return {{m.x,m.y+bob,255}};
}

constexpr Art design{
	{268,66,{Path::Across,26,253,50},182,25,20,101,27,silk,gilt},
	{126,46,{Path::Across,13,114,33},63,15,14,0,0,silk,0},
	render,move,1020};
}

namespace hud_suite::koi_suite {
const progress::Art& Interaction() { return progress::koi::design; }
}
