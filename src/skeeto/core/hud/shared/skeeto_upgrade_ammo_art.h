#pragma once

// Special ammunition is a pair of native-sized sprites. Both are baked
// together so alternating weapons never resizes or rebuilds the texture.
namespace upgrade_art {
using namespace Gdiplus;

inline void Flame(Graphics& g, Pen& edge) {
    GraphicsPath plume;
    plume.AddBezier(45,91,13,91,1,64,16,37);
    plume.AddBezier(16,37,16,48,22,52,27,53);
    plume.AddBezier(27,53,18,31,43,24,37,7);
    plume.AddBezier(37,7,52,10,63,26,59,43);
    plume.AddBezier(59,43,71,40,80,30,78,20);
    plume.AddBezier(78,20,100,48,90,85,64,90);
    plume.CloseFigure();
    g.DrawPath(&edge,&plume);
    SolidBrush orange(Color(255,255,90,36));
    g.FillPath(&orange,&plume);
    GraphicsPath core;
    core.AddBezier(44,88,26,82,20,71,21,61);
    core.AddBezier(21,61,24,65,30,67,36,67);
    core.AddBezier(36,67,29,53,48,42,46,23);
    core.AddBezier(46,23,65,45,42,58,76,46);
    core.AddBezier(76,46,80,70,67,86,44,88);
    SolidBrush ember(Color(255,255,185,57));
    g.FillPath(&ember,&core);
}

inline void Impact(Graphics& g, Pen& edge, int size) {
    // Leave wide notches between the rays so they survive at minimum scale.
    Point rays[]={{10,49},{30,41},{12,13},{43,28},{57,7},{59,32},
                  {93,16},{76,47},{94,65},{67,62},{73,91},{45,69},{25,75}};
    GraphicsPath flash;
    flash.AddPolygon(rays,int(std::size(rays)));
    g.DrawPath(&edge,&flash);
    SolidBrush gold(Color(255,255,192,33)), white(Color(255,255,251,197));
    g.FillPath(&gold,&flash);
    Point hot[]={{27,50},{42,43},{29,29},{48,39},{54,26},{57,41},
                 {78,30},{65,50},{79,59},{58,55},{66,73},{43,57}};
    g.FillPolygon(&white,hot,int(std::size(hot)));
    if (size>=28) {
        Point shard[]={{82,77},{94,80},{87,91}};
        GraphicsPath chip;
        chip.AddPolygon(shard,3);
        g.DrawPath(&edge,&chip);
        g.FillPath(&gold,&chip);
    }
}

inline void Cartridge(Graphics& g,bool fire,Pen& edge) {
    // An upright tracer inside the flame, a low diagonal on impact.
    g.TranslateTransform(fire?51.f:37.f,fire?63.f:65.f);
    g.RotateTransform(fire?18.f:45.f);
    GraphicsPath casework;
    casework.AddBezier(-12,-12,-12,-22,-6,-31,0,-35);
    casework.AddBezier(0,-35,6,-31,12,-22,12,-12);
    casework.AddLine(12,-12,12,23);
    casework.AddLine(12,23,-12,23);
    casework.CloseFigure();
    g.DrawPath(&edge,&casework);
    SolidBrush light(Color(255,255,251,219)), dark(Color(255,28,27,31));
    SolidBrush side(fire?Color(255,255,163,74):Color(255,230,163,56));
    g.FillPath(&light,&casework);
    Point bevel[]={{2,-29},{10,-18},{10,14},{1,14},{4,-15}};
    g.FillPolygon(&side,bevel,5);
    g.FillRectangle(&dark,-13,-10,26,6);
    g.FillRectangle(&dark,-13,12,26,6);
}

inline void BakePair(Graphics& g,int size) {
    Pen edge(Color(255,20,17,23),size<23 ? 12.f : 9.f);
    edge.SetLineJoin(LineJoinRound);
    for(int i=0;i<2;++i) {
        const auto saved=g.Save();
        g.TranslateTransform(float(1+i*(size+2)),1.f);
        g.ScaleTransform(size/100.f,size/100.f);
        if (i==0) Flame(g,edge); else Impact(g,edge,size);
        Cartridge(g,i==0,edge);
        g.Restore(saved);
    }
}
}
