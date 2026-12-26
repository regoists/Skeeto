#pragma once
#include "hud/suites/common/skeeto_suite_glyphs.h"

// Private stamps are rasterized once. GDI+ writes BGRA into the RGBA atlas.
namespace hud_suite::plates {
inline Gdiplus::Color pigment(unsigned rgb,int a=255) {
	return Gdiplus::Color(BYTE(a),BYTE(rgb),BYTE(rgb>>8),BYTE(rgb>>16));
}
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

struct Plate {
	Gdiplus::Graphics& g;
	const Atlas& atlas;
	void at(int key) {
		const auto size=MarkSize(*atlas.art,key);
		g.ResetClip();
		Fit(g,atlas.marks[key],size.w,size.h);
		g.SetClip(Gdiplus::Rect(0,0,size.w,size.h));
		g.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
	}
	~Plate() { g.ResetClip(); g.ResetTransform(); }
	void poly(unsigned rgb,std::initializer_list<Gdiplus::Point> pts,int a=255) {
		Gdiplus::SolidBrush b(pigment(rgb,a));
		g.FillPolygon(&b,pts.begin(),int(pts.size()));
	}
	// Bake the colour ramp into the plate. Runtime tint remains independent.
	void wash(Gdiplus::Point start,Gdiplus::Point end,unsigned first,unsigned last,
		std::initializer_list<Gdiplus::Point> pts,int alpha=255) {
		Gdiplus::LinearGradientBrush brush(start,end,pigment(first,alpha),pigment(last,alpha));
		g.FillPolygon(&brush,pts.begin(),int(pts.size()));
	}
	void disc(int x,int y,int radius,unsigned rgb,int a=255) {
		Gdiplus::SolidBrush b(pigment(rgb,a));
		g.FillEllipse(&b,x-radius,y-radius,radius*2,radius*2);
	}
	void ring(int x,int y,int radius,float weight,unsigned rgb,int a=255) {
		Gdiplus::Pen pen(pigment(rgb,a),weight);
		g.DrawEllipse(&pen,x-radius,y-radius,radius*2,radius*2);
	}
	void round(int x,int y,int w,int h,int r,unsigned rgb,int a=255) {
		Gdiplus::GraphicsPath path;
		const int d=2*r;
		path.AddArc(x,y,d,d,180,90);
		path.AddArc(x+w-d,y,d,d,270,90);
		path.AddArc(x+w-d,y+h-d,d,d,0,90);
		path.AddArc(x,y+h-d,d,d,90,90);
		path.CloseFigure();
		Gdiplus::SolidBrush b(pigment(rgb,a));
		g.FillPath(&b,&path);
	}
	void ray(int x,int y,int x1,int y1,float width,unsigned rgb,int a=255) {
		Gdiplus::Pen pen(pigment(rgb,a),width);
		pen.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);
		g.DrawLine(&pen,x,y,x1,y1);
	}
	void star(int x,int y,int r,unsigned rgb) {
		const int d=(std::max)(1,r/4);
		poly(rgb,{{x,y-r},{x+d,y-d},{x+r,y},{x+d,y+d},{x,y+r},{x-d,y+d},{x-r,y},{x-d,y-d}});
	}
};
}
