#include "hud/suites/common/skeeto_suite_progress_art.h"

namespace hud_suite::progress::relay {
constexpr unsigned caseInk=0x031c19, green=0x78ffae, phosphor=0xe9ffdc, amber=0xffba45;

void trace(Ink& p,int left,int y,int pitch,int height,unsigned c,float weight) {
	for(int beat=0;beat<3;++beat) {
		const int x=left+pitch*beat;
		const auto dx=[&](int pc){return x+pc*pitch/100;};
		p.ray(x,y,dx(23),y,weight,c);
		p.ray(dx(23),y,dx(32),y-height/3,weight,c);
		p.ray(dx(32),y-height/3,dx(41),y+height/5,weight,c);
		p.ray(dx(41),y+height/5,dx(51),y-height,weight,c);
		p.ray(dx(51),y-height,dx(59),y+height*2/3,weight,c);
		p.ray(dx(59),y+height*2/3,dx(67),y,weight,c);
		p.ray(dx(67),y,x+pitch,y,weight,c);
	}
}

void render(Ink& p,bool compact,Layer layer) {
	if(layer==Layer::Marker) {
		const int dy=compact ? 6:10;
		p.ray(16,17-dy,16,15+dy,compact ? 4:6,green,66);
		p.ray(16,16-dy,16,16+dy,1.5f,phosphor);
		p.poly(amber,{{12,14-dy},{20,14-dy},{16,19-dy}});
		return;
	}
	const int w=compact ? 124:274,h=compact ? 48:70;
	const int x=compact ? 8:11,y=compact ? 33:48;
	const int pitch=compact ? 36:84, height=compact ? 6:12;
	const bool live=layer==Layer::Fill;
	if(!live) {
		p.poly(caseInk,{{9,3},{w-9,3},{w-2,10},{w-2,h-10},{w-9,h-3},{9,h-3},{2,h-10},{2,10}},228);
		for(int j=10;j<h-4;j+=6) p.ray(5,j,w-5,j,1,green,24);
		for(int i=x;i<=w-x;i+=12) p.ray(i,y-height-2,i,y+height,1,green,37);
		for(int side:{-1,1}) {
			const int start=side<0 ? 9:w-9;
			p.ray(start,3,start-17*side,3,1.6f,green);
			p.ray(start,3,start+6*side,9,1.6f,green);
			p.ray(start,h-3,start+6*side,h-9,1.6f,green);
			p.ray(start,h-3,start-17*side,h-3,1.6f,green);
		}
		p.disc(compact ? 20:24,compact ? 16:21,compact ? 3:5,amber);
		p.disc(compact ? 20:24,compact ? 16:21,compact ? 1:2,phosphor);
		if(!compact) {
			for(int i=0;i<7;++i)
				p.round(126+i*5,17,3,10,1,i<4 ? green:0x317058);
			p.ray(36,31,118,31,1,green,82);
		} else p.poly(green,{{57,44},{67,44},{62,48}});
	}
	trace(p,x,y,pitch,height,live ? green:0x366a54,compact ? 1.6f:2.4f);
	if(live) {
		trace(p,x,y,pitch,height,phosphor,.8f);
		p.ray(x,y+height,x+pitch*3,y+height,compact ? 1.f:2.f,green,212);
	}
}
Lights move(const Motion& m) {
	return {{m.x,m.y,215+int(40*pulse(m.phase))}};
}
constexpr Art design{
	{274,70,{Path::Across,11,263,48},211,21,21,77,21,phosphor,green},
	{124,48,{Path::Across,8,116,33},69,15,14,0,0,phosphor,0},
	render,move,680};
}

namespace hud_suite::relay_suite {
const progress::Art& Interaction() { return progress::relay::design; }
}
