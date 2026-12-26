#include "ui_esc/art/skeeto_esc_art.h"
#include <initializer_list>

namespace skesc::art {
namespace {
using namespace Gdiplus;

void Lens(GraphicsPath& p,float x,float y,float w,float h,float r) {
    const float d=r*2;
    p.AddArc(x,y,d,d,180,90);
    p.AddArc(x+w-d,y,d,d,270,90);
    p.AddArc(x+w-d,y+h-d,d,d,0,90);
    p.AddArc(x,y+h-d,d,d,90,90);
    p.CloseFigure();
}

void Facet(Graphics& g, Color ink,std::initializer_list<PointF> path) {
    SolidBrush face(ink);
    g.FillPolygon(&face,path.begin(),int(path.size()));
}

// Engraved polar star: alternately lit sides, translucent eight-point corona.
void Star(Graphics& g) {
    const auto state=g.Save();
    g.TranslateTransform(22.f,22.f);
    Pen rim(Color(115,181,226,255),1.f);
    g.DrawEllipse(&rim,-16,-16,32,32);
    for (int i=0;i<4;i++) {
        Facet(g,Color(242,237,253,255),{{0,-22},{0,-4},{-4,-4}});
        Facet(g,Color(233,99,211,255),{{0,-22},{4,-4},{0,-4}});
        Facet(g,Color(190,156,173,255),{{4,-4},{12,-12},{6,-2}});
        g.RotateTransform(90);
    }
    SolidBrush center(Color(255,242,255,255));
    g.FillEllipse(&center,-2,-2,4,4);
    g.Restore(state);
}

void Aurora(Graphics& g) {
    LinearGradientBrush fade(Point(0,0),Point(384,0),Color::Black,Color::Black);
    Color sky[]={Color(238,6,18,39), Color(206,16,38,62),Color(155,33,62,91),Color(0,18,31,65)};
    REAL stops[]={0,.49f,.75f,1};
    fade.SetInterpolationColors(sky,stops,4);
    g.FillRectangle(&fade,0,0,384,512);

    // Translucent bands of light disappear behind a ridge at the bottom.
    for(int band=0;band<2;++band) {
        for(int i=0;i<335;i+=2) {
            float x=float(i);
            float h=24+28*(1.f+std::sin(.036f*x))+11*std::sin(.062f*x);
            float y=365+44*std::cos(.012f*x+1.8f)+band*38;
            int a=int((1.f-i/336.f)*(55+18*std::cos(.83f*x)));
            Color tint=band ? Color(a,116,177,255) : Color(a,100,248,223);
            LinearGradientBrush glow(PointF(x,y-h),PointF(x,y),Color(0,tint.GetR(),tint.GetG(),tint.GetB()),tint);
            Pen ray(&glow,2.1f);
            g.DrawLine(&ray,x+22,y-h+1,x,y-1);
        }
    }
    for(int i=0;i<112;++i) {
        int x=(i*67)%329,y=(i*i*11+17*i)%449;
        SolidBrush flake(Color(20+(i*17)%70,221,245,255));
        int r=i%9 ? 1:2;
        g.FillEllipse(&flake,x,y,r,r);
    }
    Facet(g,Color(130,63,112,160),{{0,416},{58,390},{145,428},{199,404},{263,443},{347,464},{316,512},{0,512}});
    Facet(g,Color(215,33,67,102),{{0,466},{122,430},{177,452},{265,390},{333,450},{374,490},{236,512},{0,512}});
    Facet(g,Color(160,164,215,247),{{177,452},{265,390},{239,420},{234,417},{224,431},{218,429}});
    Facet(g,Color(184,11,30,59),{{265,390},{285,430},{301,438},{314,462},{367,485},{332,449}});
    Facet(g,Color(220,15,34,60),{{0,429},{68,448},{110,440},{157,462},{240,446},{313,474},{384,493},{384,512},{0,512}});
    Facet(g,Color(215,5,16,36),{{0,470},{111,462},{184,484},{234,468},{344,512},{0,512}});
}

void Glass(Graphics& g, Part part) {
    const bool active=part==Part::Hover, banner=part==Part::Mission, danger=part==Part::Danger;
    const float w=banner ? 480.f:340.f, h=part==Part::Slider ? 72.f:56.f;
    const bool info=part==Part::Info;
    GraphicsPath path;
    Lens(path,1.5f,1.5f,w-3,h-4,10);
    Color upper=active ? Color(252,239,255,255) : danger ? Color(195,80,42,65) : Color(info?156:196,43,71,99);
    Color lower=active ? Color(251,158,212,255) : danger ? Color(172,39,25,51) : Color(info?128:172,15,31,55);
    LinearGradientBrush base(PointF(0,0),PointF(0,h),upper,lower);
    g.FillPath(&base,&path);
    auto saved=g.Save();
    g.SetClip(&path,CombineModeIntersect);
    LinearGradientBrush light(PointF(0,0),PointF(w,0),Color::White,Color::White);
    Color sheen[]={Color(banner?98:22,100,190,255),Color(0,174,215,255),
                   Color(active?65:16,177,149,255),Color(0,167,222,255)};
    REAL positions[]={0,.28f,.78f,1};
    light.SetInterpolationColors(sheen,positions,4);
    g.FillRectangle(&light,0.f,0.f,w,h);
    if (active || banner) {
        SolidBrush gloss(Color(active?80:18,255,255,255));
        g.FillEllipse(&gloss,-80.f,-.88f*h,w+10,1.45f*h);
        Facet(g,Color(68,255,255,255),{{w-37,h},{w-18,0},{w,0},{w,h}});
        Facet(g,Color(57,147,158,246),{{w-24,h},{w-7,0},{w,0},{w,h}});
    }
    g.Restore(saved);
    LinearGradientBrush rim(PointF(0,0),PointF(0,h),Color(active?250:112,190,235,255),Color(18,203,219,255));
    Pen edge(&rim,1.1f);
    g.DrawPath(&edge,&path);
}

void IceTrack(Graphics& g, bool fill) {
    GraphicsPath p;
    Lens(p,0.f,3.f,304.f,6.f,3.f);
    LinearGradientBrush gradient(Point(0,0),Point(304,0),fill?Color(255,137,159,255):Color(168,6,17,37),
        fill?Color(255,135,255,248):Color(120,102,128,167));
    g.FillPath(&gradient,&p);
    Pen line(Color(82,219,248,255),1.f);
    g.DrawLine(&line,3,9,301,9);
}

} // namespace

void Frost(Gdiplus::Graphics& g, Part part) {
    using namespace Gdiplus;
    switch(part) {
    case Part::Row: case Part::Hover: case Part::Danger: case Part::Slider:
    case Part::Info: case Part::Mission: Glass(g,part); break;
    case Part::Emblem: Star(g); break;
    case Part::Shade: Aurora(g); break;
    case Part::Glint: {
        LinearGradientBrush halo(Point(0,0),Point(128,0),Color::White,Color::White);
        Color light[]={Color(0,196,251,255),Color(194,255,255,255),Color(0,160,245,255)};
        REAL stops[]={0,.61f,1};
        halo.SetInterpolationColors(light,stops,3);
        g.FillRectangle(&halo,0,0,128,32);
        Facet(g,Color(87,255,255,255),{{76,32},{96,0},{104,0},{84,32}});
        break;
    }
    case Part::Track: case Part::Fill: IceTrack(g,part==Part::Fill); break;
    case Part::Thumb: {
        SolidBrush shadow(Color(190,3,23,60)), core(Color(255,247,255,255)), inset(Color(255,79,150,209));
        g.FillEllipse(&shadow,0,2,20,20);
        g.FillEllipse(&core,1,1,18,18);
        g.FillEllipse(&inset,6,6,8,8);
        break;
    }
    case Part::Count: break;
    }
}
} // namespace skesc::art
