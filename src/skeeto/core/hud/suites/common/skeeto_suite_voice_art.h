#pragma once
#include "hud/suites/common/skeeto_suite_glyphs.h"

// Local 30 x 22 design space. GDI+ stores BGRA, the suite upload uses RGBA.
namespace hud_suite::radio {
inline Gdiplus::Color ink(unsigned rgb) {
	return Gdiplus::Color(255, BYTE(rgb), BYTE(rgb>>8), BYTE(rgb>>16));
}

template<size_t N>
void facet(Gdiplus::Graphics& g, unsigned rgb, const Gdiplus::Point (&points)[N]) {
	Gdiplus::SolidBrush brush(ink(rgb));
	g.FillPolygon(&brush,points,int(N));
}

// A solid capsule, separate pickup yoke and foot stay legible at small scales.
inline void mic(Gdiplus::Graphics& g, int x, unsigned rgb) {
	Gdiplus::Pen pen(ink(rgb),1.8f);
	pen.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);
	g.DrawArc(&pen,x-5,5,10,10,0,180);
	g.DrawLine(&pen,x,15,x,18);
	g.DrawLine(&pen,x-2,18,x+2,18);
	Gdiplus::Pen stem(ink(rgb),5.f);
	stem.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);
	g.DrawLine(&stem,x,6,x,10);
}
}
