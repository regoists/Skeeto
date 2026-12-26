#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <initializer_list>

// GDI+ stores BGRA. These colours target a straight-alpha RGBA buffer.
namespace hud_art {
inline Gdiplus::Color pigment(unsigned rgb,int a=255) {
	return Gdiplus::Color(BYTE(a),BYTE(rgb),BYTE(rgb>>8),BYTE(rgb>>16));
}
struct Ink {
	Gdiplus::Graphics& g;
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
	void star(int x,int y,int r,unsigned rgb,int alpha=255) {
		const int d=(std::max)(1,r/4);
		poly(rgb,{{x,y-r},{x+d,y-d},{x+r,y},{x+d,y+d},{x,y+r},{x-d,y+d},{x-r,y},{x-d,y-d}},alpha);
	}
	void arc(int x,int y,int radius,float start,float sweep,float width,unsigned rgb,int a=255) {
		Gdiplus::Pen pen(pigment(rgb,a),width);
		pen.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);
		g.DrawArc(&pen,x-radius,y-radius,radius*2,radius*2,start,sweep);
	}
	void curve(Gdiplus::Point from,Gdiplus::Point a,Gdiplus::Point b,Gdiplus::Point to,
		float width,unsigned rgb,int alpha=255) {
		Gdiplus::Pen pen(pigment(rgb,alpha),width);
		pen.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);
		g.DrawBezier(&pen,from,a,b,to);
	}
};
}
