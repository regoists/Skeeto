#include "menu/shell/art/skeeto_menu_art.h"

namespace skmenuart {
namespace {
using namespace Gdiplus;

// Each contour is an offset of the same coast, with a gentler bend offshore.
// Draw in local chart coordinates so the header and watermark share a coast.
void Soundings(Graphics& g,float x,float y,float size,const Color& color) {
    auto state=g.Save();
    g.TranslateTransform(x,y);
    g.ScaleTransform(size,size);
    for (int i=0;i<11;++i) {
        const float t=4.f*i;
        PointF coast[]={{-16-t,-4},{-18-t,-11-t},{6,-12-t},{28+t,-2-t*.6f},
            {27+t,7},{8+t*.7f,11+t*.8f},{-8,6+t},{-14-t*.7f,7+t*.8f}};
        Pen wire(color,(i%4==0?1.2f:.62f)/size);
        g.DrawClosedCurve(&wire,coast,8,.62f);
    }
    g.Restore(state);
}

void Chart(Graphics& g) {
    LinearGradientBrush sea(Point(0,0),Point(600,0),Color::Black,Color::Black);
    Color tones[]={Color(12,19,39),Color(17,26,53),Color(29,47,91),Color(18,34,74),Color(43,36,89)};
    REAL stops[]={0,.58f,.77f,.88f,1};
    sea.SetInterpolationColors(tones,stops,5);
    g.FillRectangle(&sea,0,0,600,80);
    Pen grid(Color(35,138,183,255),.8f);
    for (int x=352;x<600;x+=16) g.DrawLine(&grid,x,0,x,80);
    for (int y=7;y<80;y+=16) g.DrawLine(&grid,350,y,600,y);
    Soundings(g,415,-9,1.04f,Color(135,91,147,251));
    Soundings(g,461,91,.94f,Color(109,117,119,254));
    Soundings(g,588,54,1.14f,Color(163,142,125,255));

    // Range rings and a sweep through the northeast quadrant.
    const int x=512,y=39;
    Pen range(Color(142,104,203,255),.88f),bright(Color(232,147,235,255),1.3f);
    SolidBrush water(Color(152,10,20,53));
    g.FillEllipse(&water,x-36,y-36,72,72);
    LinearGradientBrush beam(Point(x,y-35),Point(x+25,y+6),Color(0,81,120,255),Color(215,59,254,255));
    g.FillPie(&beam,x-35,y-35,70,70,-108,85);
    for (int r:{12,23,35}) g.DrawEllipse(&range,x-r,y-r,r*2,r*2);
    g.DrawArc(&bright,x-35,y-35,70,70,129,78);
    g.DrawArc(&bright,x-35,y-35,70,70,-53,64);
    for (int i=0;i<48;++i) {
        const float angle=i*.130899694f;
        const float dx=std::cos(angle),dy=std::sin(angle);
        const float inner=i%6?32.5f:29.f;
        g.DrawLine(i%6?&range:&bright,x+inner*dx,y+inner*dy,x+35*dx,y+35*dy);
    }
    g.DrawLine(&bright,x,y,544,25);
    Pen wake(Color(176,141,222,255),1.38f);
    REAL dash[]={2.4f,2.4f};
    wake.SetDashPattern(dash,2);
    Point route[]={{365,58},{416,53},{445,31},{471,55},{498,51},{x,y},{544,25},{567,30},{598,9}};
    g.DrawLines(&wake,route,9);
    SolidBrush pulse(Color(58,83,227,255)),fix(Color(255,197,252,255));
    for (int i:{1,2,3,6,7}) {
        const int u=route[i].X,v=route[i].Y;
        g.FillEllipse(&pulse,u-6,v-6,12,12);
        g.DrawEllipse(&bright,u-3,v-3,6,6);
        g.FillEllipse(&fix,u-1,v-1,2,2);
    }

    SolidBrush needle(Color(66,233,255));
    Point nose[]={{520,24},{511,41},{499,47}};
    Point tail[]={{520,24},{519,51},{511,41}};
    g.FillPolygon(&fix,nose,3);
    g.FillPolygon(&needle,tail,3);

    // Feather the artwork into the title field and the panel below.
    LinearGradientBrush veil(Point(350,0),Point(430,0),Color(17,26,53),Color(0,17,26,53));
    veil.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&veil,349,0,82,80);
    LinearGradientBrush fade(Point(0,61),Point(0,80),Color(0,12,19,39),Color(12,19,39));
    g.FillRectangle(&fade,0,61,600,19);
}

void Strip(Graphics& g,Tile t) {
    const bool selected=t.y==focus.y, footer=t.y==deck.y;
    const int top=footer?0:1,bottom=t.h-1;
    LinearGradientBrush glass(Point(0,0),Point(t.w,0),Color::White,Color::White);
    Color stops[]={Color(selected?95:footer?40:44,255,255,255),Color(selected?40:8,255,255,255),
        Color(selected?27:6,255,255,255),Color(selected?65:30,255,255,255)};
    REAL pos[]={0,.2f,.8f,1};
    glass.SetInterpolationColors(stops,pos,4);
    g.FillRectangle(&glass,0,top,t.w,bottom-top);
    Pen line(Color(selected?108:footer?86:38,255,255,255),1.f);
    g.DrawLine(&line,0,top,t.w,top);
    if (footer) {
        for (int i=0;i<33;i++) g.DrawLine(&line,172+i*8,1,172+i*8,i%4?3:6);
        return;
    }
    SolidBrush tab(Color(selected?245:138,255,255,255));
    g.FillRectangle(&tab,0,t.h/2-7,selected?4:2,14);
    if (!selected) g.DrawLine(&line,52,11,52,bottom-10);
    // Range arcs seen through the edge of the viewport.
    for (int d:{48,64,80}) g.DrawArc(&line,t.w+4-d/2,(t.h-d)/2,d,d,150,60);
}
} // namespace

void Sonar(Gdiplus::Graphics& g,Tile t) {
    if (t.y==skyline.y) Chart(g);
    else if (t.y==grain.y) {
        Soundings(g,322,78,1.48f,Gdiplus::Color(212,255,255,255));
        Soundings(g,179,98,1.14f,Gdiplus::Color(127,255,255,255));
    } else Strip(g,t);
}
} // namespace skmenuart
