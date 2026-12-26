#include "ui_main/art/skeeto_mainui_masthead.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <algorithm>
#include <initializer_list>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace skmainart {
namespace {
using namespace Gdiplus;
using Points = std::initializer_list<Point>;

void Cut(Graphics& g, Color color, Points points) {
    SolidBrush ink(color);
    g.FillPolygon(&ink, points.begin(), int(points.size()));
}

void Contour(GraphicsPath& p, Points points) {
    p.AddPolygon(points.begin(), int(points.size()));
}

// All three wordmarks have a 64-unit cap height, with optical overshoots.
// A short dark keyline keeps the silhouettes intact over bright video frames.
void Print(Graphics& g, GraphicsPath& letters, Brush& ink) {
    Pen shadow(Color(155,4,12,20),4.f);
    shadow.SetLineJoin(LineJoinRound);
    auto state=g.Save();
    g.TranslateTransform(0,1.5f);
    g.DrawPath(&shadow,&letters);
    g.Restore(state);
    g.FillPath(&ink,&letters);
}

void North(Graphics& g) {
    auto state=g.Save();
    g.TranslateTransform(49,48);
    LinearGradientBrush night(Point(-24,-36),Point(24,36),Color(246,15,40,78),Color(243,55,128,166));
    g.FillEllipse(&night,-35,-35,70,70);
    Pen rim(Color(194,166,230,255),1.6f);
    g.DrawEllipse(&rim,-35,-35,70,70);
    Pen ice(Color(230,227,251,255),2.f);
    for (int i=0;i<4;++i) {
        g.DrawArc(&ice,-40,-40,80,80,13,32);
        g.DrawLine(&rim,26,26,30,30);
        Cut(g,Color(220,116,248,231),{{20,0},{44,0},{22,-4}});
        Cut(g,Color(250,238,254,255),{{20,0},{44,0},{22,4}});
        g.RotateTransform(90);
    }
    Cut(g,Color(233,137,198,252),{{-31,12},{-17,-6},{-12,0},{-1,-4},{17,-10},{32,13},{-3,22}});
    Cut(g,Color(255,14,48,88),{{-32,13},{-16,3},{0,-28},{12,-4},{23,7},{31,16},{4,24},{-8,20}});
    Cut(g,Color(255,238,253,255),{{-30,15},{-1,-28},{-6,-6},{-10,-2},{-8,0},{-17,6},{-17,4}});
    Cut(g,Color(255,141,255,240),{{-1,-28},{12,-4},{24,9},{12,3},{7,3},{-6,-6}});
    Cut(g,Color(255,236,252,255),{{0,-45},{6,-23},{0,-27},{-6,-23}});
    Cut(g,Color(240,164,234,255),{{-9,15},{0,8},{10,15},{0,27}});
    Cut(g,Color(255,255,255,255),{{-9,15},{0,8},{0,27}});
    g.Restore(state);
}

void Frost(Graphics& g) {
    North(g);
    g.TranslateTransform(110,16);
    GraphicsPath p;
    // Smooth, asymmetric S. The other letters terminate in cut crystal faces.
    p.AddBezier(65,0, 64,0, 38,-1, 23,0);
    p.AddBezier(23,0, -5,0, -6,33, 16,37);
    p.AddLine(16,37,47,41);
    p.AddBezier(47,41,56,42,54,51,46,51);
    p.AddLine(46,51,8,51);
    p.AddLine(8,51,0,64);
    p.AddLine(0,64,46,64);
    p.AddBezier(46,64,75,64,75,31,51,28);
    p.AddLine(51,28,22,24);
    p.AddBezier(22,24,13,23,15,13,24,13);
    p.AddLine(24,13,57,13);
    p.CloseFigure();
    Contour(p,{{79,0},{94,0},{94,25},{102,25},{127,0},{147,0},{116,31},
               {148,64},{126,64},{102,39},{94,39},{94,64},{79,64}});
    for (int x : {156,228}) {
        Contour(p,{{x,0},{x+61,0},{x+53,13},{x+15,13},{x+15,26},{x+53,26},
                   {x+46,38},{x+15,38},{x+15,51},{x+60,51},{x+52,64},{x,64}});
    }
    Contour(p,{{300,0},{363,0},{355,14},{334,14},{334,64},{319,64},{319,14},{292,14}});
    p.AddArc(366,-1,47,47,180,90);
    p.AddArc(389,-1,47,47,270,90);
    p.AddArc(389,18,47,47,0,90);
    p.AddArc(366,18,47,47,90,90);
    p.CloseFigure();
    p.AddArc(381,13,21,21,180,90);
    p.AddArc(400,13,21,21,270,90);
    p.AddArc(400,30,21,21,0,90);
    p.AddArc(381,30,21,21,90,90);
    p.CloseFigure();
    LinearGradientBrush snow(Point(0,-2),Point(0,66),Color(255,255,255,255),Color::White);
    Color sky[]={Color(255,195,239,255),Color(255,255,255,255),Color(255,235,251,255),
                 Color(255,155,201,248),Color(255,216,253,254)};
    REAL pos[]={0,.17f,.54f,.84f,1};
    snow.SetInterpolationColors(sky,pos,5);
    Print(g,p,snow);
    g.SetClip(&p,CombineModeIntersect);
    Cut(g,Color(103,255,255,255),{{-2,64},{88,40},{134,50},{324,13},{435,9},{435,1},{0,0}});
    Cut(g,Color(96,134,255,225),{{110,64},{217,53},{257,30},{293,24},{261,41},{338,40},{306,64}});
    Cut(g,Color(93,255,255,255),{{365,64},{423,0},{438,0},{392,64}});
}

void Signal(Graphics& g) {
    // A carrier wave and forward-leaning strokes share the same rake.
    Matrix slant(1,0,-.22f,1,10,0);
    g.MultiplyTransform(&slant);
    constexpr int peaks[]={7,17,31,60,35,84,43,23,13,7};
    for (int i=0;i<10;++i) {
        const int x=5+i*9, h=peaks[i];
        SolidBrush bar(i==5?Color(255,255,192,59):Color(255,95,255,202));
        g.FillRectangle(&bar,x,48-h/2,6,h);
    }
    g.TranslateTransform(107,16);
    GraphicsPath p;
    Contour(p,{{0,64},{0,49},{46,49},{46,39},{0,39},{0,12},{12,0},{66,0},
               {66,15},{19,15},{19,25},{66,25},{66,52},{54,64}});
    Contour(p,{{77,0},{97,0},{97,24},{104,24},{123,0},{146,0},{121,31},
               {147,64},{122,64},{104,40},{97,40},{97,64},{77,64}});
    for (int x : {154,226}) {
        Contour(p,{{x,0},{x+62,0},{x+62,15},{x+19,15},{x+19,25},{x+52,25},
                   {x+52,39},{x+19,39},{x+19,49},{x+62,49},{x+62,64},{x,64}});
    }
    Contour(p,{{297,0},{361,0},{361,16},{339,16},{339,64},{319,64},{319,16},{297,16}});
    Contour(p,{{370,12},{382,0},{437,0},{437,52},{425,64},{370,64}});
    Contour(p,{{390,20},{394,16},{417,16},{417,44},{413,48},{390,48}});
    LinearGradientBrush jade(Point(0,-1),Point(0,65),Color(255,197,255,227),Color(255,42,232,176));
    Print(g,p,jade);
    SolidBrush gold(Color(255,255,189,66));
    for (int x : {209,281}) g.FillRectangle(&gold,x,25,7,14);
    for(int x : {401,414,427}) g.FillRectangle(&gold,x,-8,10,4);
    g.SetClip(&p,CombineModeIntersect);
    Cut(g,Color(89,255,255,255),{{0,-1},{268,-1},{220,19},{0,37}});
    Cut(g,Color(55,4,76,91),{{90,65},{435,33},{435,42}});
    SolidBrush halftone(Color(74,6,68,79));
    for (int j=0;j<3;++j)
        for(int x=0;x<437;x+=6) g.FillEllipse(&halftone,x,50+5*j,1+j,1+j);
}

void Aftermath(Graphics& g) {
    LinearGradientBrush sun(Point(0,4),Point(0,92),Color(255,255,220,109),Color(255,255,107,40));
    g.FillEllipse(&sun,7,6,84,84);
    Color soot(255,27,22,18);
    // Broken horizon and the crow's two raised wings.
    Cut(g,soot,{{3,70},{37,65},{71,68},{89,65},{83,72},{48,71},{18,76}});
    Cut(g,soot,{{8,22},{30,30},{42,42},{47,34},{79,11},{72,25},{64,30},{70,29},
                {62,40},{55,44},{62,44},{68,49},{80,52},{64,55},{58,62},{44,61},
                {21,77},{8,74},{28,55},{21,52},{13,39},{27,44},{15,35}});
    Cut(g,Color(255,255,228,116),{{58,49},{65,49},{61,52}});
    Cut(g,Color(255,244,153,44),{{30,57},{40,45},{54,44},{43,48}});
    g.TranslateTransform(108,16);
    GraphicsPath p;
    Contour(p,{{1,5},{11,0},{65,0},{64,16},{22,16},{22,24},{65,24},{65,58},
               {57,64},{0,64},{0,48},{44,48},{44,40},{3,40}});
    Contour(p,{{76,0},{98,0},{98,23},{103,23},{119,0},{143,0},{121,29},
               {145,64},{119,64},{103,39},{98,39},{98,64},{76,64}});
    for (int x : {155,227}) {
        Contour(p,{{x,0},{x+60,0},{x+60,16},{x+21,16},{x+21,24},{x+49,24},
                   {x+49,40},{x+21,40},{x+21,48},{x+61,48},{x+61,64},{x,64}});
    }
    Contour(p,{{298,0},{362,0},{362,17},{341,17},{341,64},{319,64},{319,17},{298,17}});
    Contour(p,{{371,9},{381,0},{427,0},{438,9},{438,54},{428,64},{381,64},{371,54}});
    Contour(p,{{393,16},{416,16},{416,48},{393,48}});
    SolidBrush paper(Color(255,255,239,200));
    Print(g,p,paper);
    g.SetClip(&p,CombineModeIntersect);
    SolidBrush amber(Color(255,255,188,61));
    g.FillRectangle(&amber,148,-1,150,67);
    for (int x : {31,403}) {
        Cut(g,soot,{{x-2,-1},{x+2,-1},{x+2,65},{x-2,65}});
    }
    Cut(g,soot,{{33,35},{76,33},{57,33},{191,25},{121,33},{149,32},{76,36}});
    Cut(g,soot,{{164,60},{372,40},{329,46},{411,43},{289,51},{304,48}});
    SolidBrush wear(Color(178,48,31,15));
    for (int i=0;i<180;++i) {
        const int x=i*157%438, y=(i*43+i*i)%67;
        g.FillRectangle(&wear,x,y,2+i%5,1+i%2);
    }
}
} // namespace

void Masthead(Gdiplus::Graphics& g, int theme) {
    using Draw = void(*)(Gdiplus::Graphics&);
    constexpr Draw marks[]={Aftermath,Signal,Frost};
    if (theme<1 || theme>int(_countof(marks))) return;
    const auto state=g.Save();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    marks[theme-1](g);
    g.Restore(state);
}
} // namespace skmainart
