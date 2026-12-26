#include "ui_esc/art/skeeto_esc_paint.h"

namespace skesc::art {
namespace {
using namespace ink;

void Jewel(Graphics& g,float x,float y,float rx,float ry,Color light,Color dark) {
    Facet(g,light,{{x-rx,y},{x,y-ry},{x+rx,y},{x,y+ry}});
    Facet(g,dark,{{x,y-ry},{x+rx,y},{x,y+ry}});
}

// A feather runs from its rose-cut eye towards the origin at its stem.
// The outside vein and narrow lacquer inset also read at menu icon size.
void Plume(Graphics& g,float x,float y,float angle,float length,float breadth) {
    auto state=g.Save();
    g.TranslateTransform(x,y);
    g.RotateTransform(angle);
    g.ScaleTransform(breadth/30,length/100);
    GraphicsPath blade;
    blade.AddBezier(0,0,-3,-48,-32,-82,0,-100);
    blade.AddBezier(0,-100,32,-82,3,-48,0,0);
    LinearGradientBrush enamel(Point(0,-100),Point(0,0),0xff187462,0xff061b20);
    Ramp(enamel,{{0,0xff32897b},{.31f,0xff0f5756},{.72f,0xff0a3839},{1,0xff091d22}});
    g.FillPath(&enamel,&blade);
    const bool large=length>140;
    Pen edge(0xffe2b866,large?150.f/length:1.1f);
    g.DrawPath(&edge,&blade);
    Stroke(g,0xa2f1d289,large?.52f:1,{{0,-4},{0,-64}});
    if (large) {
        Pen filament(0x858ce7cc,.29f);
        for(int side:{-1,1}) for(int i=0;i<19;++i) {
            const float stem=12.f+i*2.65f;
            const float reach=(.092f*stem+.00165f*stem*stem)*side;
            g.DrawBezier(&filament,0.f,-stem,reach*.34f,-stem-6,reach*.97f,-stem-9,reach,-stem-18);
        }
        GraphicsPath prism;
        prism.AddBezier(0,-95,17,-86,13,-64,0,-57);
        prism.AddBezier(0,-57,-13,-64,-17,-86,0,-95);
        LinearGradientBrush gilt(PointF(-8,-93),PointF(7,-56),0xff7e5a31,0xffffedb0);
        Ramp(gilt,{{0,0xff98652e},{.22f,0xffffe3a1},{.48f,0xffc49a4e},
                   {.68f,0xff97612c},{.86f,0xfff8d998},{1,0xffbc8a44}});
        g.FillPath(&gilt,&prism);
        Pen gloss(0xbfffe8b2,.45f);
        g.DrawPath(&gloss,&prism);
        Oval(g,0xff063033,0,-77,9.8f,14.4f);
        Oval(g,0xffc49757,0,-77,8.2f,12.3f);
        Oval(g,0xff152127,0,-77,7.7f,11.7f);
        Jewel(g,0,-77,4.3f,8,0xff97d7b5,0xff067575);
        Facet(g,0xff2da49a,{{0,-77},{-4.3f,-77},{0,-69}});
        Facet(g,0xff499e8d,{{0,-77},{4.3f,-77},{0,-85}});
        Jewel(g,0,-88,1,2,0xfffdefb5,0xffddaa60);
    } else {
        Oval(g,0xffc09250,0,-77,10.6f,15.4f);
        Oval(g,0xfff7da89,0,-80,9,13);
        Oval(g,0xff102a35,0,-78,7.4f,11.2f);
        Jewel(g,0,-78,3.7f,6.9f,0xff8fe8c6,0xff1b8c84);
    }
    g.Restore(state);
}

void Curtain(Graphics& g) {
    LinearGradientBrush velvet(Point(0,0),Point(565,0),0xff081d21,0x00061d1d);
    Ramp(velvet,{{0,0xf509181c},{.28f,0xdb073732},{.63f,0xc50c2c2d},
                 {.80f,0x8c09211f},{1,0x00102925}});
    g.FillRectangle(&velvet,0,0,565,1080);
    Pen rays(0x37d6ad68,1.2f);
    for(int i=0;i<19;++i)
        g.DrawLine(&rays,420,1092,14+i*31,202+(i%2)*130);
    for (int i=0;i<5;++i) {
        const float x=388.f+i*11, h=166.f+i*41;
        Stroke(g,Color(BYTE(112-i*17),203,166,94),1.3f,
            {{x,1018},{x,h+28},{x-32,h},{0,h}});
    }
    for(int i=0;i<9;++i) {
        const float y=228.f+i*80;
        Jewel(g,388,y,3,6,0xffb69052,0xff7f6034);
        Stroke(g,0x5fb89352,1,{{388,y-8},{401,y},{388,y+8}});
    }
    Stroke(g,0x7cddb468,1.5f,{{13,0},{13,1080}});
    Stroke(g,0x4bdfae5b,1,{{20,0},{20,1080}});
    for(int i=0;i<9;++i) {
        const float y=64.f+118*i;
        Jewel(g,13,y,6,17,0xffd1aa65,0xffaa7534);
        Jewel(g,13,y,3,9,0xff175552,0xff102b29);
    }
    // Tall and short plumes interlock at the foot of each rail.
    Plume(g,348,1126,12,443,95);
    Plume(g,335,1100,-7,296,73);
    Plume(g,350,1098,29,326,89);
    Plume(g,346,1106,52,237,78);
    Plume(g,355,1118,-36,263,81);
    for(int i=0;i<6;++i) Plume(g,150,1118,-65.f+i*26,168-i%2*24.f,53);
    LinearGradientBrush shadow(Point(0,759),Point(0,1035),0x00092325,0x00092325);
    Ramp(shadow,{{0,0x00092325},{.22f,0xaf092325},{.76f,0x86092325},{1,0x00092325}});
    g.FillRectangle(&shadow,0,759,362,276);
    Pen brass(0xccecc882,1.8f);
    for(int i=0;i<3;++i) g.DrawEllipse(&brass,257+i*8,1006+i*8,160-i*16,160-i*16);
    for(int i=0;i<28;++i) {
        const float a=.112f*i;
        const float c=std::cos(a),s=std::sin(a);
        Stroke(g,0xb5fff1bc,1.3f,{{337+54*c,1086-54*s},{337+62*c,1086-62*s}});
    }
}

void Plaque(Graphics& g,Part part) {
    const bool hot=part==Part::Hover, danger=part==Part::Danger;
    const bool mission=part==Part::Mission, info=part==Part::Info;
    const float w=mission?float(Scene::bannerWidth):340.f,h=part==Part::Slider?72.f:56.f;
    PointF shape[]={{2,10},{8,10},{8,5},{15,5},{15,2},{w-15,2},{w-15,5},{w-8,5},{w-8,10},
                    {w-2,10},{w-2,h-10},{w-8,h-10},{w-8,h-5},{w-15,h-5},{w-15,h-2},
                    {15,h-2},{15,h-5},{8,h-5},{8,h-10},{2,h-10}};
    LinearGradientBrush base(PointF(0,0),PointF(w,h),0xff0d3e38,0xff061d21);
    if(hot) Ramp(base,{{0,0xffdda966},{.31f,0xffffedbe},{.54f,0xfff7d391},
                       {.76f,0xffffe8b2},{1,0xffd4a35f}});
    else if(danger) Ramp(base,{{0,0xe96e3436},{.51f,0xdc47232c},{1,0xed281c24}});
    else if(info) Ramp(base,{{0,0xda0b2426},{.4f,0xbb0c2728},{1,0x96102729}});
    else Ramp(base,{{0,0xf21c5a51},{.24f,0xe30f3b38},{.72f,0xea0b2a2b},{1,0xf50e2023}});
    g.FillPolygon(&base,shape,_countof(shape));
    LinearGradientBrush metal(PointF(0,0),PointF(w,0),0xffecba64,0xffb18949);
    Ramp(metal,{{0,0xffd4a15b},{.15f,0xffffeab2},{.44f,0xffb7894a},{.79f,0xffffe8ad},{1,0xffaf793c}});
    Pen rim(&metal,hot||mission?1.65f:1.05f);
    if(!hot&&!mission) rim.SetColor(danger?0x95eb9c74:info?0x6485b593:0x9ecda365);
    g.DrawPolygon(&rim,shape,_countof(shape));
    const auto trim=hot?0xff744827:danger?0xfff5b189:0xfff4d294;
    const auto dark=hot?0xffae713a:danger?0xffbf6552:0xffb58c4c;
    for(int side=0;side<2;++side) {
        auto state=g.Save();
        if(side) { g.TranslateTransform(w,0); g.ScaleTransform(-1,1); }
        const float mid=h*.5f;
        Stroke(g,trim,1.15f,{{6,mid-6},{6,12},{11,12},{11,8},{23,8}});
        Stroke(g,dark,1.15f,{{6,mid+6},{6,h-12},{11,h-12},{11,h-8},{23,h-8}});
        Jewel(g,6,mid,3.3f,5,trim,dark);
        if(hot||mission) {
            Stroke(g,0x8a834921,1,{{23,6},{w*.5f-7,6}});
            Stroke(g,0x8a834921,1,{{23,h-6},{w*.5f-7,h-6}});
        }
        g.Restore(state);
    }
}

void Wing(Graphics& g) {
    PointF shape[]={{1,42},{38,39},{38,35},{70,32},{70,27},{100,24},{100,19},{128,16},
                    {128,11},{153,8},{153,4},{180,1},{180,48},{26,48}};
    LinearGradientBrush jade(Point(0,0),Point(0,48),0xff3f8e70,0xff092729);
    g.FillPolygon(&jade,shape,_countof(shape));
    Pen rim(0xfff4cf88,1.4f);
    g.DrawLines(&rim,shape,_countof(shape));
    for(int i=0;i<5;++i) {
        const float x=40.f+28*i,y=38.f-7*i;
        Stroke(g,0xe3dab671,1,{{x,y},{x+39,47}});
        Stroke(g,0xa4a7d6a5,1.1f,{{x+7,y},{x+53,47}});
    }
    Jewel(g,23,43,7,3,0xfffbe3a4,0xffc08e47);
}

void Diadem(Graphics& g) {
    for(int i=-2;i<=2;++i) Plume(g,40,133,10.f*i,116.f-9*std::abs(i),20);
    Oval(g,0xff08272b,40,101,35,35);
    Pen rim(0xffe5bd71,1.7f);
    g.DrawEllipse(&rim,5,66,70,70);
    g.DrawEllipse(&rim,10,71,60,60);
    for(int i=-7;i<=7;++i) {
        const float x=std::sin(i*.206f),y=-std::cos(i*.206f);
        Stroke(g,0xffc29351,1.35f,{{40+37*x,101+37*y},{40+42*x,101+42*y}});
    }
    // Inlaid bird in profile. The neck and its negative space share a curve.
    GraphicsPath head;
    head.AddBezier(25,125,25,116,30,110,36,105);
    head.AddBezier(36,105,45,98,41,92,32,96);
    head.AddBezier(32,96,36,84,56,86,52,102);
    head.AddBezier(52,102,49,111,54,118,58,125);
    head.CloseFigure();
    LinearGradientBrush gold(Point(38,89),Point(46,124),0xffffeabe,0xffc68c48);
    g.FillPath(&gold,&head);
    Facet(g,0xfff4ce87,{{31,94},{24,101},{36,96}});
    Oval(g,0xff102b2c,40,92.5f,1.65f,1.65f);
    for(int i=-1;i<=1;++i) {
        auto x=46.f+i*7;
        Stroke(g,0xffecbc67,1,{{45,90},{x,81.f+std::abs(i)}});
        Jewel(g,x,80.f+std::abs(i),1.9f,3,0xffffeca7,0xffeac170);
    }
}

void Star(Graphics& g) {
    for(int i=10;i>0;--i) Oval(g,0x0afce3a3,24,24,i*2.f,i*2.f);
    Facet(g,0xfffff0b8,{{24,0},{26,21},{45,24},{26,26},{24,48},{22,26},{3,24},{22,21}});
    Oval(g,0xffffffff,24,24,3.5f,3.5f);
}
} // namespace

void Regalia(Gdiplus::Graphics& g,Part part) {
    using namespace ink;
    switch(part) {
    case Part::Row: case Part::Hover: case Part::Danger: case Part::Slider:
    case Part::Info: case Part::Mission: Plaque(g,part); break;
    case Part::Shade: Curtain(g); break;
    case Part::Wing: Wing(g); break;
    case Part::Motif: Diadem(g); break;
    case Part::Spark: Star(g); break;
    case Part::Emblem:
        for(int i=-2;i<=2;++i) Plume(g,22,39,i*29.f,34.f-std::abs(i)*6,11);
        Jewel(g,22,35,6,7,0xffffe5a1,0xffc28541);
        break;
    case Part::Fill: case Part::Track: {
        const bool fill=part==Part::Fill;
        LinearGradientBrush rail(Point(0,0),Point(304,0),fill?0xffe0af65:0xad041316,fill?0xffffe7ac:0xab408178);
        g.FillRectangle(&rail,0,4,304,4);
        Stroke(g,fill?0xfff4cd83:0x6775ae97,1,{{0,9},{304,9}});
        break;
    }
    case Part::Thumb:
        Jewel(g,10,11,9,11,0xffffeeaa,0xffc98b40);
        Jewel(g,10,11,5,7,0xff0b3237,0xff12675e);
        break;
    case Part::Glint:
        Facet(g,0x88fffde2,{{33,32},{69,0},{109,0},{73,32}});
        Facet(g,0xb9fff9e1,{{19,32},{55,0},{61,0},{25,32}});
        break;
    case Part::Count: break;
    }
}

void RegaliaScene(const Scene& s) {
    if (s.moving) {
        // Counterpoint to the center cascade: catch one pair of enamel
        // jewels as the light reaches the outside of the frame.
        const float u=std::fmod(s.seconds,3.f)-1.22f;
        if(u>0.f&&u<1.3f) {
            const float light=std::sin(2.41661f*u);
            const int r=int(7+light*16),a=int(197*light);
            s.place(Part::Spark,418-r,792-r,2*r,2*r,a,false);
            s.place(Part::Spark,1502-r,792-r,2*r,2*r,a,false);
        }
    }
    if (!s.resume) return;
    const int inset=int(25*(1-s.open));
    s.place(Part::Wing,746+inset,917,180,48,255,false);
    s.place(Part::Wing,994-inset,917,180,48,255,true);
    s.place(Part::Motif,920,833+inset,80,172,255,false);
    if (!s.moving) return;
    // A highlight travels down the gold ribs in a brief cascade, then rests.
    for(int i=0;i<6;++i) {
        const float u=std::fmod(s.seconds+6.f-.13f*i,3.f);
        if (u>=.75f) continue;
        const float light=std::sin(4.18879f*u);
        const int r=int(5+light*17),a=int(232*light);
        const int x=i?928-i*30:960, y=i?917+i*7:899;
        s.place(Part::Spark,x-r,y-r,2*r,2*r,a,false);
        if (i) s.place(Part::Spark,1920-x-r,y-r,2*r,2*r,a,false);
    }
}
} // namespace skesc::art
