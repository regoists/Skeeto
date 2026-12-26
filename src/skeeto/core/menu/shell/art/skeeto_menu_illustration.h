#pragma once
#include "menu/shell/art/skeeto_menu_art.h"
#include <initializer_list>

// Drawing primitives used while a themed atlas is being baked. Coordinates
// are local to a slot. RGB literals are in illustrator order, unlike COLORREF.
namespace skmenuart::illustration {
using namespace Gdiplus;
inline Color Ink(unsigned rgb,int opacity=255) {
    return Color((unsigned(opacity)<<24)|rgb);
}
using Points=std::initializer_list<Point>;
inline void Shape(Graphics& g,Color color,Points p) {
    SolidBrush ink(color);
    g.FillPolygon(&ink,p.begin(),int(p.size()));
}
inline void Line(Graphics& g,Color color,float width,Points p) {
    Pen pen(color,width);
    pen.SetLineJoin(LineJoinRound);
    g.DrawLines(&pen,p.begin(),int(p.size()));
}
inline void RectFill(Graphics& g,Color color,int x,int y,int w,int h) {
    SolidBrush ink(color);
    g.FillRectangle(&ink,x,y,w,h);
}
inline void Oval(Graphics& g,Color color,float x,float y,float w,float h) {
    SolidBrush ink(color);
    g.FillEllipse(&ink,x,y,w,h);
}
inline void Wash(Graphics& g,Color from,Color to,int x,int y,int w,int h,bool vertical=false) {
    LinearGradientBrush gradient(Point(x,y),Point(x+(vertical?0:w),y+(vertical?h:0)),from,to);
    gradient.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&gradient,x,y,w,h);
}
inline void FillPath(Graphics& g,Color color,GraphicsPath& path) {
    SolidBrush ink(color);
    g.FillPath(&ink,&path);
}
inline void Halo(Graphics& g,Color center,int x,int y,int w,int h) {
    GraphicsPath path;
    path.AddEllipse(x,y,w,h);
    PathGradientBrush fade(&path);
    auto rim=Color(0,center.GetR(),center.GetG(),center.GetB());
    int count=1;
    fade.SetSurroundColors(&rim,&count);
    fade.SetCenterColor(center);
    g.FillPath(&fade,&path);
}
inline float Beat(float phase) {
    return 1.f-std::abs(2.f*phase-1.f);
}
} // namespace skmenuart::illustration
