#pragma once
#include "ui_esc/art/skeeto_esc_art.h"
#include <initializer_list>

namespace skesc::art::ink {
using namespace Gdiplus;

inline void Facet(Graphics& g, Color color, std::initializer_list<PointF> points) {
    SolidBrush fill(color);
    g.FillPolygon(&fill,points.begin(),int(points.size()));
}

inline void Stroke(Graphics& g, Color color, float width, std::initializer_list<PointF> points) {
    Pen line(color,width);
    g.DrawLines(&line,points.begin(),int(points.size()));
}

inline void Oval(Graphics& g, Color color, float cx, float cy, float rx, float ry) {
    SolidBrush fill(color);
    g.FillEllipse(&fill,cx-rx,cy-ry,rx*2,ry*2);
}

struct Stop { float at; Color color; };
template<int N>
inline void Ramp(LinearGradientBrush& brush, const Stop (&stops)[N]) {
    Color colors[N];
    float positions[N];
    for (int i=0;i<N;++i) {
        positions[i]=stops[i].at;
        colors[i]=stops[i].color;
    }
    brush.SetInterpolationColors(colors,positions,N);
    brush.SetWrapMode(WrapModeTileFlipXY);
}
} // namespace skesc::art::ink
