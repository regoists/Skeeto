#pragma once
#include "ui_main/art/skeeto_mainui_atlas.h"
#include <initializer_list>

// These helpers rasterize artwork once at atlas bake time. Per-frame overlays
// use only the resulting UVs, never Graphics or an extra Surface texture.
namespace skmainart::illustration {
using namespace Gdiplus;

inline Color Ink(unsigned rgb,int alpha=255) {
    return Color((ARGB(alpha)<<24)|rgb);
}

inline void Polygon(Graphics& g,Color c,std::initializer_list<PointF> p) {
    SolidBrush b(c);
    g.FillPolygon(&b,p.begin(),int(p.size()));
}

inline void Fill(Graphics& g,Color c,float x,float y,float w,float h) {
    SolidBrush b(c);
    g.FillRectangle(&b,x,y,w,h);
}

inline void Wash(Graphics& g,Color a,Color b,float x,float y,float w,float h,bool horizontal=false) {
    LinearGradientBrush fade(PointF(x,y),PointF(horizontal?x+w:x,horizontal?y:y+h),a,b);
    fade.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&fade,x,y,w,h);
}

inline void Line(Graphics& g,Color c,float size,float x,float y,float x2,float y2) {
    Pen p(c,size);
    g.DrawLine(&p,x,y,x2,y2);
}

inline void Dot(Graphics& g,Color c,float x,float y,float r) {
    SolidBrush b(c);
    g.FillEllipse(&b,x-r,y-r,2*r,2*r);
}

inline void Ring(Graphics& g,Color c,float size,float x,float y,float r) {
    Pen p(c,size);
    g.DrawEllipse(&p,x-r,y-r,2*r,2*r);
}

inline void Halo(Graphics& g,unsigned rgb,int alpha,float x,float y,float rx,float ry) {
    GraphicsPath p;
    p.AddEllipse(x-rx,y-ry,2*rx,2*ry);
    PathGradientBrush glow(&p);
    INT count=1;
    Color end=Ink(rgb,0);
    glow.SetCenterColor(Ink(rgb,alpha));
    glow.SetSurroundColors(&end,&count);
    g.FillPath(&glow,&p);
}

inline void PaintShape(Graphics& g,GraphicsPath& shape,Color top,Color bottom,float height,
                       Color border,float width) {
    LinearGradientBrush gradient(PointF(0,0),PointF(0,height),top,bottom);
    gradient.SetWrapMode(WrapModeTileFlipXY);
    g.FillPath(&gradient,&shape);
    Pen edge(border,width);
    edge.SetLineJoin(LineJoinRound);
    g.DrawPath(&edge,&shape);
}

inline void Lift(Graphics& g,GraphicsPath& shape,Color shadow,float width) {
    auto state=g.Save();
    g.TranslateTransform(0,1.6f);
    Pen outline(shadow,width);
    outline.SetLineJoin(LineJoinRound);
    g.DrawPath(&outline,&shape);
    g.Restore(state);
}
} // namespace skmainart::illustration
