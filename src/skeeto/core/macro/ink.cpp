#include "macro/ink.h"
#include "shared/skeeto_ui_text.h"

namespace skmacro::editor {
using namespace Gdiplus;
namespace {
void Round(GraphicsPath& p, Box b, int radius) {
    const int d = std::min(radius*2,std::min(b.w,b.h));
    if (!d) { p.AddRectangle(RectF((REAL)b.x,(REAL)b.y,(REAL)b.w,(REAL)b.h)); return; }
    p.AddArc(b.x,b.y,d,d,180,90);
    p.AddArc(b.x+b.w-d,b.y,d,d,270,90);
    p.AddArc(b.x+b.w-d,b.y+b.h-d,d,d,0,90);
    p.AddArc(b.x,b.y+b.h-d,d,d,90,90);
    p.CloseFigure();
}
}

void Ink::Rect(Box b,Tint fill,int radius,Tint border) {
    if (b.w <= 0 || b.h <= 0) return;
    SolidBrush brush(fill);
    if (!radius && !border) { g.FillRectangle(&brush,b.x,b.y,b.w,b.h); return; }
    GraphicsPath path;
    Round(path,b,radius);
    if (fill) g.FillPath(&brush,&path);
    if (border) { Pen pen(border,1); g.DrawPath(&pen,&path); }
}
void Ink::Fade(Box b,Tint first,Tint last,bool vertical,int radius) {
    LinearGradientBrush brush(Point(b.x,b.y),Point(b.x+(vertical?0:b.w),b.y+(vertical?b.h:0)),Color(first),Color(last));
    if (!radius) { g.FillRectangle(&brush,b.x,b.y,b.w,b.h); return; }
    GraphicsPath path;
    Round(path,b,radius);
    g.FillPath(&brush,&path);
}
void Ink::Line(float x,float y,float x1,float y1,Tint c,float stroke) {
    Pen pen(c,stroke);
    g.DrawLine(&pen,x,y,x1,y1);
}
void Ink::Dot(float x,float y,float r,Tint c) {
    SolidBrush brush(c);
    g.FillEllipse(&brush,x-r,y-r,2*r,2*r);
}

void Ink::Label(Box b,const wchar_t* text,int size,Tint c,Face face,Align align) {
    if (!text || !*text || b.w<=0) return;
    const auto* family = face==Face::Code ? &code : face==Face::Brand ? &logo : face==Face::Number ? &numeric
        : g_uiEnglish.load(std::memory_order_relaxed) ? &latin : &prose;
    if (!family->IsAvailable()) family = &latin;
    const int style = face==Face::Bold && family->IsStyleAvailable(FontStyleBold) ? FontStyleBold : FontStyleRegular;
    Font font(family, std::max(10.f/scale,(float)size), style, UnitPixel);
    SolidBrush brush(c);
    StringFormat fmt(StringFormat::GenericTypographic());
    fmt.SetFormatFlags(StringFormatFlagsNoWrap);
    fmt.SetTrimming(StringTrimmingEllipsisCharacter);
    fmt.SetAlignment(align==Align::Left ? StringAlignmentNear : align==Align::Right ? StringAlignmentFar : StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentCenter);
    RectF area((float)b.x,(float)b.y+(face==Face::Number?1.f:0.f),(float)b.w,(float)b.h);
    g.DrawString(text,-1,&font,area,&fmt,&brush);
}

void Ink::Button(Box b,Act action,int arg,const wchar_t* caption,Icon glyph,Tint fill,Tint text,const wchar_t* tip) {
    if (action != Act::Nothing) ui.layout.Add(b,action,arg,tip);
    Rect(b,fill,7,fill==Surface ? Edge : 0);
    Glyph(glyph,b.x+22.f,(float)b.Mid(),text,19);
    Label({b.x+40,b.y,b.w-47,b.h},caption,16,text,Face::Bold);
}
void Ink::IconButton(Box b,Act action,int index,Icon glyph,const wchar_t* tip,Tint ink,Tint fill) {
    ui.layout.Add(b,action,index,tip);
    if (fill) Rect(b,fill,6);
    Glyph(glyph,b.x+b.w*.5f,(float)b.Mid(),ink,20);
}
void Ink::Switch(Box b,Act action,bool value,const wchar_t* caption,const wchar_t* tip) {
    ui.layout.Add(b,action,0,tip);
    Label({b.x,b.y,b.w-54,b.h},caption,16,value ? White : Fog,Face::Bold,Align::Right);
    const int x=b.x+b.w-42;
    Rect({x,b.Mid()-11,42,22},value ? Mint : 0xff404954,11);
    Dot(x+(value?31.f:11.f),(float)b.Mid(),8,value?Night:White);
}
void Ink::Number(Box b,Field f,int value,bool jitter) {
    int id=(int)f;
    Rect(b,Inset,6,Edge);
    ui.layout.Add({b.x+31,b.y,b.w-62,b.h},Act::Edit,id);
    IconButton({b.x,b.y,31,b.h},Act::Adjust,-id,Icon::Minus,nullptr);
    IconButton({b.x+b.w-31,b.y,31,b.h},Act::Adjust,id,Icon::Plus,nullptr);
    wchar_t num[16];
    swprintf_s(num,jitter?L"±%d":L"%d",value);
    Label({b.x+25,b.y,b.w-50,b.h},num,value>9999?16:20,jitter?Sun:White,Face::Number,Align::Center);
}

void Ink::Mark(int x,int y,int size) {
    auto state = g.Save();
    g.TranslateTransform((REAL)x,(REAL)y);
    g.ScaleTransform(size/44.f,size/44.f);
    auto blade=[&](Tint a,Tint b,std::initializer_list<Point> pts) {
        LinearGradientBrush brush(Point(0,0),Point(40,24),Color(a),Color(b));
        g.FillPolygon(&brush,pts.begin(),(int)pts.size());
    };
    blade(Sun,Fire,{{3,18},{17,4},{45,4},{36,13},{19,13},{14,18}});
    blade(Fire,0xffff5a38,{{3,18},{14,18},{40,26},{29,26}});
    blade(0xffff753b,Sun,{{0,40},{9,31},{25,31},{29,26},{40,26},{26,40}});
    g.Restore(state);
}

void Ink::Glyph(Icon icon,float x,float y,Tint color,float size,float weight) {
    auto state = g.Save();
    g.TranslateTransform(x-size*.5f,y-size*.5f);
    g.ScaleTransform(size/24.f,size/24.f);
    Pen pen(color,weight);
    pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    pen.SetLineJoin(LineJoinRound);
    SolidBrush brush(color);
    auto path=[&](std::initializer_list<Point> pts) { g.DrawLines(&pen,pts.begin(),(int)pts.size()); };
    auto fill=[&](std::initializer_list<Point> pts) { g.FillPolygon(&brush,pts.begin(),(int)pts.size()); };
    auto arc=[&](int l,int t,int w,int h,int start,int span) {g.DrawArc(&pen,l,t,w,h,start,span);};
    switch(icon) {
    case Icon::Plus: path({{12,5},{12,19}}); [[fallthrough]];
    case Icon::Minus: path({{5,12},{19,12}}); break;
    case Icon::Times: path({{5,5},{19,19}});path({{5,19},{19,5}});break;
    case Icon::Right: path({{9,5},{16,12},{9,19}});break;
    case Icon::Left: path({{15,5},{8,12},{15,19}});break;
    case Icon::Down: path({{5,9},{12,16},{19,9}});break;
    case Icon::Up: path({{5,15},{12,8},{19,15}});break;
    case Icon::Load: path({{12,2},{12,15},{7,10}});path({{12,15},{17,10}});path({{3,15},{3,20},{21,20},{21,15}});break;
    case Icon::Save: case Icon::Check: path({{3,12},{9,18},{21,5}});break;
    case Icon::Edit: path({{3,21},{4,15},{17,2},{22,7},{9,20},{3,21}});path({{14,5},{19,10}});break;
    case Icon::Clone: g.DrawRectangle(&pen,8,8,13,13);path({{4,16},{3,16},{3,3},{16,3},{16,4}});break;
    case Icon::Copy: path({{12,16},{12,2},{7,7}});path({{12,2},{17,7}});path({{5,11},{3,11},{3,21},{21,21},{21,11},{19,11}});break;
    case Icon::Paste: path({{6,5},{4,5},{4,22},{20,22},{20,5},{18,5}});g.DrawRectangle(&pen,8,2,8,5);path({{8,13},{16,13}});path({{8,17},{14,17}});break;
    case Icon::Bin: path({{3,6},{21,6}});path({{9,3},{15,3}});path({{6,6},{7,21},{17,21},{18,6}});path({{10,10},{10,17}});path({{14,10},{14,17}});break;
    case Icon::Filter: path({{3,6},{9,6}});path({{15,6},{21,6}});path({{3,17},{12,17}});path({{18,17},{21,17}});g.DrawEllipse(&pen,9,3,6,6);g.DrawEllipse(&pen,12,14,6,6);break;
    case Icon::Wave: path({{2,12},{6,12},{9,4},{13,20},{16,12},{22,12}});break;
    case Icon::Key: g.DrawRectangle(&pen,2,5,20,14);for(int i=6;i<=18;i+=4)Dot((REAL)i,10,1.1f,color);path({{8,15},{16,15}});break;
    case Icon::Mouse: arc(5,2,14,14,180,180);arc(5,8,14,14,0,180);path({{5,9},{5,15}});path({{19,9},{19,15}});path({{12,6},{12,10}});break;
    case Icon::Command: path({{4,6},{10,12},{4,18}});path({{13,18},{21,18}});break;
    case Icon::Record: g.DrawEllipse(&pen,2,2,20,20);Dot(12,12,5,color);break;
    case Icon::Once: case Icon::Play: fill({{6,3},{21,12},{6,21}});break;
    case Icon::Stop: g.FillRectangle(&brush,5,5,14,14);break;
    case Icon::Loop: path({{3,12},{3,6},{21,6},{17,2}});path({{21,12},{21,18},{3,18},{7,22}});break;
    case Icon::Toggle: g.DrawEllipse(&pen,3,3,18,18);Dot(12,12,4,color);break;
    case Icon::Count: path({{9,3},{6,21}});path({{18,3},{15,21}});path({{4,8},{21,8}});path({{3,16},{20,16}});break;
    case Icon::Timer: g.DrawEllipse(&pen,4,5,16,16);path({{10,2},{14,2}});path({{12,9},{12,13},{16,15}});break;
    case Icon::Fit: path({{3,8},{3,3},{8,3}});path({{16,3},{21,3},{21,8}});path({{3,16},{3,21},{8,21}});path({{16,21},{21,21},{21,16}});break;
    case Icon::Undo: path({{8,3},{3,8},{8,13}});path({{4,8},{14,8}});arc(8,8,12,12,-90,180);path({{14,20},{8,20}});break;
    case Icon::Reload: arc(3,3,18,18,200,130);arc(3,3,18,18,20,130);path({{20,2},{20,8},{14,8}});path({{4,22},{4,16},{10,16}});break;
    case Icon::Skeet: arc(5,5,14,14,0,360);Dot(12,12,2.2f,color);path({{12,1},{12,7}});path({{1,12},{7,12}});path({{12,17},{12,23}});path({{17,12},{23,12}});break;
    case Icon::Sword: fill({{5,15},{17,3},{23,1},{20,8},{9,18}});path({{3,13},{11,21}});path({{2,22},{7,17}});path({{8,4},{2,10}});break;
    case Icon::Shove: fill({{2,4},{8,4},{14,12},{8,20},{2,20},{8,12}});fill({{12,4},{18,4},{24,12},{18,20},{12,20},{18,12}});break;
    case Icon::Hop: path({{2,11},{12,3},{22,11}});path({{4,18},{12,11},{20,18}});path({{10,22},{14,22}});break;
    case Icon::Capsule: {
        g.TranslateTransform(12.f,12.f);
        g.RotateTransform(-45.f);
        GraphicsPath pill;
        Round(pill,{-11,-5,22,10},5);
        g.DrawPath(&pen,&pill);
        g.FillPie(&brush,-11,-5,10,10,90,180);
        g.FillRectangle(&brush,-6,-5,6,10);
        break;
    }
    case Icon::Axe:
        fill({{2,21},{16,3},{19,5},{5,23}});
        fill({{7,2},{15,5},{22,9},{23,16},{17,15},{12,10},{5,6}});
        break;
    case Icon::Grip: for(int i:{9,15})for(int j:{5,12,19})Dot((float)i,(float)j,1.4f,color);break;
    case Icon::Warning: path({{12,2},{23,21},{1,21},{12,2}});path({{12,9},{12,13}});Dot(12,17,1,color);break;
    case Icon::Lock: arc(7,2,10,12,180,180);g.DrawRectangle(&pen,5,9,14,12);break;
    default: break;
    }
    g.Restore(state);
}
}
