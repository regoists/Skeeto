#include "panels/skeeto_panel_frame.h"
#include "panels/skeeto_panel_atlas.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_animation_clock.h"

#include <algorithm>
#include <cmath>

namespace panel_ui {
namespace {
constexpr COLORREF white = RGB(255,255,255);
constexpr float tau = 6.28318531f;
using atlas::Tile;

void Fill(int x, int y, int r, int b, COLORREF c, int a) {
	TbFill(x,y,r,b,GetRValue(c),GetGValue(c),GetBValue(c),a);
}

bool Ink(const PanelStyleColors& ps, Tile tile, int x, int y, int r, int b, COLORREF tint, int a) {
	if (ps.atlas<0 || a<=0 || x>=r || y>=b) return false;
	SurfColor(GetRValue(tint),GetGValue(tint),GetBValue(tint),a);
	constexpr float w=atlas::Width-1.f, h=atlas::Height-1.f;
	return SurfDrawTexturedUv(x,y,r,b,ps.atlas,(tile.x-.5f)/w,(tile.y-.5f)/h,
		(tile.x+tile.w-.5f)/w,(tile.y+tile.h-.5f)/h);
}
void Mark(const PanelStyleColors& ps, Tile tile, int cx, int cy, int size, COLORREF tint, int alpha) {
	const int x=cx-size/2, y=cy-size/2;
	Ink(ps,tile,x,y,x+size,y+size,tint,alpha);
}

// Use the illustration's own 640 x 144 coordinate space. Movement is confined
// to the artwork, not to text, portraits or score columns.
struct Scene {
	const PanelStyleColors& ps;
	int x,y,w,h,alpha;
	int X(float u) const { return x+int(u*w/640.f+.5f); }
	int Y(float v) const { return y+int(v*h/144.f+.5f); }
	void dab(Tile tile,float u,float v,float diameter,COLORREF color,int a) const {
		const int x0=X(u-diameter*.5f), y0=Y(v-diameter*.5f);
		const int x1=X(u+diameter*.5f), y1=Y(v+diameter*.5f);
		if (x0>=x && y0>=y && x1<=x+w && y1<=y+h)
			Ink(ps,tile,x0,y0,x1,y1,color,a*alpha/255);
	}
};

void Light(const Scene& s) {
	const float f=s.ps.phase;
	const float sweep=.5f+.5f*std::cos(f*2.f*tau);
	const float pulse=sweep*sweep*sweep;
	s.dab(atlas::Flare,495,28,54,RGB(255,209,122),int(55+144*pulse));
	s.dab(atlas::Spark,495,28,12+23*pulse,RGB(255,250,214),int(80+175*pulse));
	for (int i=0; i<2; ++i) {
		const float t=std::fmod(f+i*.43f,1.f);
		const int a=int(std::sin(t*tau*.5f)*224);
		s.dab(atlas::SmallFleck,232+124*t,47-21*t+7*std::sin(t*tau)+i*11,18-i*4,white,a);
	}
}

void Turntable(const Scene& s) {
	// Opposed specular glints track the groove, passing behind the tonearm.
	for (int i=0; i<2; ++i) {
		const float f=(i*.5f-2*s.ps.phase)*tau;
		const float px=486+std::cos(f)*49, py=72+std::sin(f)*49;
		const float gain=std::clamp((std::abs(py-92)-3.f)/10.f,0.f,1.f);
		const float amp=px>503 ? gain : 1.f;
		s.dab(atlas::Flare,px,py,34,RGB(189,161,255),int(127*amp));
		s.dab(atlas::Spark,px,py,14,white,int(242*amp));
	}
	const float hit=std::fmod(10*s.ps.phase,1.f);
	s.dab(atlas::Flare,486,72,55-12*hit,RGB(244,255,111),int(116*(1-hit)*(1-hit)));
}

void Moonlight(const Scene& s) {
	for (int i=0; i<3; ++i) {
		const float t=std::fmod(s.ps.phase+i/3.f,1.f);
		const float u=586+i*16-73*t+14*std::sin(t*tau+i);
		const float y=47+94*t;
		s.dab(atlas::SmallFleck,u,y,10+4*i,white,int(222*std::sin(t*tau*.5f)));
	}
	const float glint=.5f+.5f*std::cos(s.ps.phase*tau);
	s.dab(atlas::Spark,310,87,8+11*glint,RGB(255,239,168),int(84+161*glint));
	s.dab(atlas::Spark,458,112,18-10*glint,white,int(250-181*glint));
}

struct Character {
	void (*light)(const Scene&);
	COLORREF wash;
	int trim;
};
constexpr Character characters[] = {
	{Light,RGB(42,172,205),37}, {Turntable,RGB(135,54,251),90}, {Moonlight,RGB(194,104,177),46}
};
static_assert(_countof(characters)==int(PanelTheme::Count)-1);
} // namespace

void Animate(PanelStyleColors& ps, bool chapter, int page) {
	ps.atlas=atlas::Texture(ps.theme,ps.quiet);
	if (!ps.motion) {
		ps.enter=1.f;
		ps.phase=.25f;
		return;
	}
	struct Track {
		PanelTheme theme{};
		int page=0;
		std::uint32_t seen=0, start=0;
	};
	static Track views[2];
	auto& track=views[chapter ? 1 : 0];
	const auto now=SkeetoAnimationMs();
	if (track.theme!=ps.theme || track.page!=page || now-track.seen>350u)
		track={ps.theme,page,now,now};
	track.seen=now;
	const float left=1.f-(std::min)(1.f,(now-track.start)/280.f);
	ps.enter=1.f-left*left*left;
	ps.phase=float(now%6000u)/6000.f;
}

void Frame(const PanelStyleColors& ps, int x0, int y0, int x1, int y1, int headBottom) {
	const COLORREF accent=RGB(ps.accR,ps.accG,ps.accB);
	const auto& style=characters[int(ps.theme)-1];
	// Keep adjoining translucent regions disjoint to avoid a dark seam.
	if (const int d=ps.edge) {
		const int a=ps.edgeA*2;
		Fill(x0-d,y0-d,x1+d,y0,accent,a);
		Fill(x0-d,y0,x0,y1,accent,a);
		Fill(x1,y0,x1+d,y1,accent,a);
		Fill(x0-d,y1,x1+d,y1+d,accent,a);
	}
	TbFill(x0,y0,x1,headBottom,ps.headR,ps.headG,ps.headB,ps.bgA);
	TbFill(x0,headBottom,x1,y1,ps.bodyR,ps.bodyG,ps.bodyB,ps.bgA);
	Ink(ps,atlas::Field,x0,y0,x1,headBottom,style.wash,style.trim);
	Ink(ps,atlas::Field,x0,headBottom,x1,y1,style.wash,style.trim/4);
}

void Banner(const PanelStyleColors& ps, int x0, int y0, int x1, int y1, int alpha) {
	const Tile tile=(x1-x0<=426 ? atlas::SmallBanner : atlas::Banner);
	if (Ink(ps,tile,x0,y0,x1,y1,white,alpha) && ps.motion)
		characters[int(ps.theme)-1].light({ps,x0,y0,x1-x0,y1-y0,alpha});
}

void Crest(const PanelStyleColors& ps, int cx, int cy, int size, int alpha) {
	Mark(ps,size<=64 ? atlas::SmallCrest : atlas::Crest,cx,cy,size,white,alpha);
}

void Fleck(const PanelStyleColors& ps, int cx, int cy, int size, int alpha) {
	Mark(ps,size<=24 ? atlas::SmallFleck : atlas::Fleck,cx,cy,size,white,alpha);
}

void Fade(const PanelStyleColors& ps, int x0, int y0, int x1, int y1, COLORREF c, int a) {
	if (!Ink(ps,atlas::Fade,x0,y0,x1,y1,c,a)) Fill(x0,y0,x1,y1,c,a/2);
}

void Slab(const PanelStyleColors& ps, int x0, int y0, int x1, int y1, COLORREF c, int a) {
	const int h=y1-y0;
	if (h<1 || x1<=x0 || a<=0) return;
	// Use prefiltered edges close to the badge height. On a long badge
	// stretch only the flat centre. The caps keep their aspect ratio.
	auto tile=h<=16 ? atlas::Cap12 : h<=27 ? atlas::Cap24 :
		h<=38 ? atlas::Cap32 : h<=64 ? atlas::Cap48 : atlas::Slab;
	if (x1-x0<=2*h || ps.atlas<0) {
		if (!Ink(ps,tile,x0,y0,x1,y1,c,a)) Fill(x0,y0,x1,y1,c,a);
		return;
	}
	tile.w/=2;
	const int start=x0+h, end=x1-h;
	if (!Ink(ps,tile,x0,y0,start,y1,c,a)) Fill(x0,y0,start,y1,c,a);
	Fill(start,y0,end,y1,c,a);
	tile.x+=tile.w;
	if (!Ink(ps,tile,end,y0,x1,y1,c,a)) Fill(end,y0,x1,y1,c,a);
}
}
