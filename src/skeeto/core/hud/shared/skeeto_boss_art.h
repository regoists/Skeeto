#pragma once
// Mask artwork for the four screen-space boss readouts. The corner tile
// includes its own dark backing, so the cut in the silhouette is transparent.
namespace boss_art {
using namespace Gdiplus;
using skfinish::BossMark;
inline constexpr int sizes[]={20,26,32,40,52,70};
inline void Symbol(Graphics& g, BossMark mark) {
    GraphicsPath p(FillModeAlternate);
    auto polygon=[&](std::initializer_list<Point> pts){p.AddPolygon(pts.begin(),int(pts.size()));};
    SolidBrush white(Color::White);
    switch (mark) {
    case BossMark::Lock:
        for(int i=0;i<4;++i) {
            polygon({{5,34},{5,13},{13,5},{34,5},{34,14},{18,14},{14,18},{14,34}});
            g.FillPath(&white,&p); p.Reset();
            g.TranslateTransform(100,0); g.RotateTransform(90);
        }
        p.AddEllipse(35,23,30,32);
        p.AddBezier(21,74,23,52,77,52,79,74);
        p.AddLine(79,74,79,79); p.AddLine(79,79,21,79); p.CloseFigure();
        break;
    case BossMark::Eye:
        p.AddBezier(3,54,25,15,75,15,97,54);
        p.AddBezier(97,54,72,91,28,91,3,54);
        p.CloseFigure();
        p.AddBezier(17,54,33,29,67,29,83,54);
        p.AddBezier(83,54,65,78,35,78,17,54);
        p.CloseFigure();
        g.FillPath(&white,&p); p.Reset();
        p.AddEllipse(33,32,34,36);
        polygon({{50,34},{55,50},{50,66},{45,50}});
        polygon({{46,17},{50,1},{55,17}});
        polygon({{23,25},{15,10},{32,20}});
        polygon({{77,25},{85,10},{68,20}});
        polygon({{38,85},{62,85},{50,97}});
        break;
    case BossMark::Heart:
        p.AddBezier(50,91,35,76,5,55,5,34);
        p.AddBezier(5,34,5,7,35,2,50,22);
        p.AddBezier(50,22,65,2,95,7,95,34);
        p.AddBezier(95,34,95,55,65,76,50,91); p.CloseFigure();
        polygon({{15,46},{32,46},{42,26},{54,56},{62,40},{69,46},{85,46},
                 {81,54},{65,54},{53,74},{41,45},{37,54},{20,54}});
        break;
    case BossMark::Left:
    case BossMark::Right: {
        if(mark==BossMark::Right){g.TranslateTransform(100,0);g.ScaleTransform(-1,1);}
        for(int i=0;i<3;++i){
            const int x=i*27, inset=28-i*10;
            SolidBrush paint(Color(105+75*i,255,255,255));
            Point v[]={{x,inset},{x+14,inset},{x+38,50},{x+14,100-inset},{x,100-inset},{x+22,50}};
            g.FillPolygon(&paint,v,6);
        }
        return;
    }
    case BossMark::Band: {
        // Inward-cut ends seat the moving chevrons. The long edges stay level.
        SolidBrush field(Color(106,9,14,23));
        Point band[]={{0,0},{100,0},{93,50},{100,100},{0,100},{7,50}};
        g.FillPolygon(&field,band,6);
        return;
    }
    case BossMark::Corner: {
        // Mirrored chamfers. Leave a gutter between quadrants for filtering.
        SolidBrush body(Color(106,9,14,23)), trim(Color(240,255,152,194));
        Point field[]={{0,22},{22,0},{48,0},{48,48},{0,48}};
        Point edge[]={{0,22},{22,0},{48,0},{48,6},{25,6},{6,25},{6,48},{0,48}};
        for(int i=0;i<4;++i){
            g.FillPolygon(&body,field,5);g.FillPolygon(&trim,edge,7);
            g.TranslateTransform(100,0);g.RotateTransform(90);
        }
        return;
    }
    }
    Pen outline(Color(200,4,9,15),5.f);
    outline.SetLineJoin(LineJoinRound);
    g.DrawPath(&outline,&p);
    g.FillPath(&white,&p);
}
inline void Atlas(Graphics& g,int) {
    int y=1;
    for(int size:sizes) {
        for(int i=0;i<=int(BossMark::Band);++i) {
            const auto saved=g.Save();
            g.TranslateTransform(float(1+i*(size+2)),float(y));
            g.ScaleTransform(size/100.f,size/100.f);
            Symbol(g,BossMark(i));
            g.Restore(saved);
        }
        y+=size+2;
    }
}
}
