#include "ui_esc/art/skeeto_esc_art.h"
#include <initializer_list>

namespace skesc::art {
namespace {
using namespace Gdiplus;

void Shape(Graphics& g, Color color, std::initializer_list<PointF> points) {
	SolidBrush brush(color);
	g.FillPolygon(&brush, points.begin(), int(points.size()));
}

void Wash(Graphics& g, float left, float right, Color a, Color b, std::initializer_list<PointF> points) {
	LinearGradientBrush brush(PointF(left, 0), PointF(right, 0), a, b);
	brush.SetWrapMode(WrapModeTileFlipXY);
	g.FillPolygon(&brush, points.begin(), int(points.size()));
}

// A 1:5 rake carries from the button shoulders through the equalizer blades.
void Blade(Graphics& g, Color color, float x, float y, float w, float h) {
	const float dx = .1f * h;
	Shape(g, color, {{x+dx,y}, {x+w+dx,y}, {x+w-dx,y+h}, {x-dx,y+h}});
}

// A little screenprint in the end cap. Stay inside the unstretched 32px slice.
void Dots(Graphics& g, float right, Color color) {
	GraphicsPath dots;
	for (int row = 0; row < 7; ++row) {
		for (int column = 0; column < 4; ++column) {
			const float d = 3.1f - column*.62f;
			dots.AddEllipse(right - column*5.f - row, 11.f + row*5.f - d*.5f, d, d);
		}
	}
	SolidBrush ink(color);
	g.FillPath(&ink, &dots);
}

void Button(Graphics& g, Part part) {
	const bool danger = part == Part::Danger;
	const bool hover = part == Part::Hover;
	const float y = part == Part::Slider ? 70.f : 54.f;
	const float dx = (y-2)*.2f;
	const Color nearEdge = hover ? Color(255,164,255,222) :
		danger ? Color(178,71,28,40) : Color(169,29,56,66);
	const Color farEdge = hover ? Color(255,55,233,180) :
		danger ? Color(98,38,21,32) : Color(104,14,30,44);
	Wash(g, 0, 340, nearEdge, farEdge,
		{{17,2}, {338,2}, {338-dx,y}, {22-dx,y}, {18-dx,y-5}});

	// A light-catching bevel at the nose tapers off before the text baseline.
	Wash(g, 15, 225, Color(BYTE(hover ? 225 : 72),224,255,245), Color(0,224,255,245),
		{{17,2}, {225,2}, {225,3}, {17,4}});
	Shape(g, Color(75,0,12,21), {{18-dx,y-5}, {23-dx,y-2}, {338-dx,y-2}, {338-dx,y}, {22-dx,y}});

	if (hover) {
		// Leave a narrow transparent channel between the gold fin and mint plate.
		Blade(g, Color(255,255,187,54), 6.5f, 2, 3.6f, 49);
		Shape(g, Color(90,234,255,242), {{17,2}, {31,2}, {21,54}, {12,54}, {8,49}});
		Dots(g, 326, Color(75,2,53,56));
		Blade(g, Color(216,9,38,44), 330, 7, 3, 41);
	} else if (danger) {
		for (int i = 0; i < 3; ++i)
			Blade(g, Color(BYTE(225-i*47),255,105,94), 8.f-i*1.6f, 16.f+i*8, 4, 5);
		Shape(g, Color(85,243,96,93), {{324,3}, {338,3}, {335,8}, {323,8}});
	} else if (part == Part::Slider) {
		Blade(g, Color(245,97,255,205), 8, 9, 3, 28);
		Shape(g, Color(120,3,14,22), {{18,46}, {328,46}, {324,64}, {14,64}});
		Shape(g, Color(119,112,233,217), {{312,2}, {338,2}, {336,6}, {311,6}});
	} else {
		Blade(g, Color(144,113,226,204), 7, 17, 2.6f, 21);
		Blade(g, Color(65,150,228,213), 330, 9, 2, 36);
	}
}

void Mission(Graphics& g) {
	Wash(g, 0, 480, Color(230,12,57,62), Color(172,10,22,34),
		{{0,2}, {478,2}, {468,54}, {2,54}, {0,52}});
	Shape(g, Color(135,0,17,26), {{0,2}, {56,2}, {46,54}, {0,54}});
	Wash(g, 50, 410, Color(245,90,255,197), Color(0,90,255,197),
		{{50,51}, {410,51}, {410,54}, {49,54}});
	Dots(g, 466, Color(115,116,255,218));
	Blade(g, Color(255,255,186,54), 471, 2, 3, 52);
}

void Emblem(Graphics& g) {
	// Tapered carrier wave split in two by a single amber peak.
	const float heights[] = {5, 12, 23, 15, 36, 20, 11, 7, 4};
	for (int i = 0; i < 9; ++i) {
		const Color ink = i == 4 ? Color(255,255,186,54) : Color(255,105,255,209);
		Blade(g, ink, 1.f + i*4.75f, 22-heights[i]*.5f, 3.3f, heights[i]);
	}
}

void Rail(Graphics& g, bool live) {
	LinearGradientBrush charge(PointF(-1,0), PointF(305,0),
		live ? Color(255,35,198,167) : Color(165,81,113,128),
		live ? Color(255,149,255,211) : Color(165,59,91,107));
	GraphicsPath steps;
	for (int i = 0; i < 19; ++i) {
		const float x = i*16.f;
		const PointF wedge[] = {{x+2,2}, {x+16,2}, {x+14,10}, {x,10}};
		steps.AddPolygon(wedge, 4);
	}
	g.FillPath(&charge, &steps);
}

void Shade(Graphics& g) {
	// Rendered tall and mirrored on the opposite edge. The open side is clear.
	LinearGradientBrush ink(PointF(-1,0), PointF(385,0), Color::Black, Color::Transparent);
	Color stops[] = {Color(226,6,19,28), Color(209,7,21,31), Color(175,7,19,29),
		Color(65,6,19,28), Color(0,6,19,28)};
	REAL positions[] = {0, .30f, .64f, .82f, 1};
	ink.SetInterpolationColors(stops, positions, 5);
	g.FillRectangle(&ink, 0, 0, 384, 512);
	Wash(g, 0, 355, Color(58,10,139,121), Color(0,10,139,121),
		{{0,0}, {354,0}, {282,67}, {0,67}});
	// Long, separated racing stripes in the falloff, clear of the controls.
	for (int i = 0; i < 3; ++i) {
		const float x = 325.f + i*14;
		Wash(g, 200, 368, Color(0,101,249,210), Color(BYTE(31-i*8),101,249,210),
			{{x,0}, {x+9,0}, {x-111,185}, {x-120,185}});
	}

	// Compensate for the vertical stretch of this tile on a 16:9 viewport.
	GraphicsPath screen;
	for (int y = 0; y < 18; ++y) {
		for (int x = 0; x < 37; ++x) {
			const float t = 1.f - x/37.f - y/18.f;
			if (t <= 0) break;
			const float r = 2.9f * std::sqrt(t);
			const float xx = 4.f + x*8;
			const float yy = 2.5f + y*5;
			screen.AddEllipse(xx-r, yy-r*.61f, 2*r, 1.22f*r);
			screen.AddEllipse(xx-r, 512-yy-r*.61f, 2*r, 1.22f*r);
		}
	}
	SolidBrush print(Color(79,79,242,199));
	g.FillPath(&print, &screen);
}
} // namespace

void Signal(Gdiplus::Graphics& g, Part part) {
	using namespace Gdiplus;
	switch (part) {
	case Part::Row:
	case Part::Hover:
	case Part::Danger:
	case Part::Slider: Button(g, part); break;
	case Part::Info:
		Wash(g, 0, 340, Color(105,14,39,52), Color(54,15,32,46),
			{{11,3}, {339,3}, {329,53}, {1,53}});
		Blade(g, Color(75,185,234,231), 334, 6, 1.7f, 43);
		break;
	case Part::Mission: Mission(g); break;
	case Part::Emblem: Emblem(g); break;
	case Part::Track:
	case Part::Fill: Rail(g, part == Part::Fill); break;
	case Part::Thumb:
		Blade(g, Color(255,5,18,26), 3, 0, 14, 22);
		Blade(g, Color(255,255,186,54), 5, 2, 10, 18);
		Blade(g, Color(255,255,240,181), 7, 3, 8, 3);
		break;
	case Part::Shade: Shade(g); break;
	case Part::Glint:
		for (int i=0;i<7;i++)
			Blade(g,Color(24+23*i,247,255,229),14.f+i*15,1.f,4.f+i,30);
		break;
	case Part::Count: break;
	}
}
} // namespace skesc::art
