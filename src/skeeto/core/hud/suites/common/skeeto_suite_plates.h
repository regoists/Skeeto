#pragma once
#include "hud/shared/skeeto_atlas_ink.h"
#include "hud/suites/common/skeeto_suite_glyphs.h"

// Private stamps are rasterized once. GDI+ writes BGRA into the RGBA atlas.
namespace hud_suite::plates {
using hud_art::pigment;
using hud_art::Ink;
// Separate horizontal and vertical fades leave a uniform center under both
// rows. The wide horizontal ramp avoids visible steps on point-sampled panels.
inline constexpr Size panelSize{512,192};
inline float fade(float t) {
	t=std::clamp(t,0.f,1.f);
	return t*t*(3-2*t);
}
inline float corner(float u,float v) {
	return fade((1-u)*3.6f)*fade((1-v)*4);
}
template<int Key>
void panel(BYTE* data,const Atlas& atlas,float) {
	const auto r=atlas.marks[Key];
	for (int y=0;y<r.h;++y) {
		BYTE* px=data+4*((y+r.y)*atlas.width+r.x);
		const float opacity=255*fade((std::min)(y,r.h-1-y)*5.f/(r.h-1));
		for (int x=0;x<r.w;++x,px+=4) {
			const float edge=fade((std::min)(x,r.w-1-x)*6.f/(r.w-1));
			px[0]=px[1]=px[2]=255;
			px[3]=BYTE(opacity*edge+.5f);
		}
	}
}

struct Plate : Ink {
	Plate(Gdiplus::Graphics& graphics, const Atlas& target) : Ink{graphics}, atlas(target) {}
	const Atlas& atlas;
	void at(int key) {
		const auto size=MarkSize(*atlas.art,key);
		g.ResetClip();
		Fit(g,atlas.marks[key],size.w,size.h);
		g.SetClip(Gdiplus::Rect(0,0,size.w,size.h));
		g.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
	}
	~Plate() { g.ResetClip(); g.ResetTransform(); }
};
}
