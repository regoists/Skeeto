#include "ui_esc/art/skeeto_esc_paint.h"

namespace skesc::art {
namespace {
using namespace ink;

void Petal(GraphicsPath& path) {
    path.AddBezier(0,0,-6,-1,-17,-13,-8,-21);
    path.AddBezier(-8,-21,-4,-25,-1,-20,0,-18);
    path.AddBezier(0,-18,2,-22,5,-25,9,-20);
    path.AddBezier(9,-20,16,-11,6,-2,0,0);
    path.CloseFigure();
}

// Five individually folded petals. Far blossoms retain their silhouette
// but skip the veins and filaments that would be sub-pixel in the atlas.
void Blossom(Graphics& g,float x,float y,float radius,float angle,bool rose=false) {
    const auto state=g.Save();
    g.TranslateTransform(x,y);
    g.RotateTransform(angle);
    g.ScaleTransform(radius/23,radius/23);
    GraphicsPath petal;
    Petal(petal);
    LinearGradientBrush wash(Point(0,0),Point(0,-24),rose?0xffa72668:0xffda5a8e,rose?0xffffb6d0:0xfffff3ec);
    if(!rose) Ramp(wash,{{0,0xffdf5480},{.46f,0xffffc1d0},{.89f,0xffffefe2},{1,0xffffe8d9}});
    Pen edge(rose?0xb6f385ac:0xbfffecd9,1);
    Pen vein(rose?0x7cff99b7:0x89df638b,.86f);
    const bool detail=radius>=19;
    for(int i=0;i<5;++i) {
        g.FillPath(&wash,&petal);
        if(detail) {
            g.DrawPath(&edge,&petal);
            g.DrawBezier(&vein,0,0,-5,-6,-4,-12,-6,-15);
            g.DrawBezier(&vein,1,-1,5,-7,5,-10,6,-12);
        }
        g.RotateTransform(i%2?75.f:69.f);
    }
    Oval(g,0xffcd4679,0,0,4,4);
    if(detail) for(int i=0;i<7;++i) {
        Stroke(g,0xffffddbe,1.1f,{{0,0},{0,-6}});
        Oval(g,0xffffcd6b,0,-7,1.3f,1.4f);
        g.RotateTransform(51.43f);
    }
    Oval(g,0xffffe7aa,0,0,2.6f,2.6f);
    g.Restore(state);
}

void Leaf(Graphics& g,float x,float y,float angle,float scale) {
    const auto state=g.Save();
    g.TranslateTransform(x,y);
    g.RotateTransform(angle);
    g.ScaleTransform(scale,scale);
    GraphicsPath slip;
    slip.AddBezier(0,0,-10,-7,-6,-14,1,-27);
    slip.AddBezier(1,-27,4,-17,11,-9,0,0);
    SolidBrush purple(0xff8a5981);
    g.FillPath(&purple,&slip);
    Stroke(g,0xf3f4c897,1,{{0,0},{-1,-12},{1,-25}});
    g.Restore(state);
}

void Spray(Graphics& g,float x,float y,float angle,float scale) {
    const auto state=g.Save();
    g.TranslateTransform(x,y);
    g.RotateTransform(angle);
    g.ScaleTransform(scale,scale);
    Pen twig(0xff4a304f,2.5f);
    g.DrawBezier(&twig,-103,89,-78,38,-26,57,34,-44);
    g.DrawBezier(&twig,-41,39,-45,8,-60,-6,-37,-51);
    g.DrawBezier(&twig,-46,42,4,38,24,27,62,-5);
    g.DrawBezier(&twig,-21,23,-2,-10,16,-31,-5,-66);
    Leaf(g,-40,-20,-58,1);
    Leaf(g,21,-20,17,1.24f);
    Leaf(g,24,18,82,.92f);
    Leaf(g,-36,35,-96,1.1f);
    Blossom(g,-42,-44,13,33,true);
    Blossom(g,-44,-23,17,34);
    Blossom(g,-21,-21,11,33,true);
    Blossom(g,-1,-47,14,36);
    Blossom(g,30,-37,19,-32);
    Blossom(g,20,-21,14,11,true);
    Blossom(g,58,0,12,23,true);
    Blossom(g,-42,13,19,-8,true);
    Blossom(g,21,18,22,7);
    Blossom(g,-8,9,29,-18);
    Blossom(g,-40,45,17,47);
    Oval(g,0xffffa3bc,-5,-65,5,8);
    Oval(g,0xfff76092,44,13,6,4);
    g.Restore(state);
}

void Cloud(Graphics& g,float x,float y,float scale,Color tint) {
    auto state=g.Save();
    g.TranslateTransform(x,y);
    g.ScaleTransform(scale,scale);
    GraphicsPath p;
    p.AddBezier(0,0,60,0,70,-20,106,-19);
    p.AddBezier(106,-19,129,-44,196,-53,209,-19);
    p.AddBezier(209,-19,246,-26,261,-11,255,-7);
    p.AddBezier(255,-7,322,-12,321,4,268,6);
    p.AddLine(268,6,0,6);
    SolidBrush body(tint);
    g.FillPath(&body,&p);
    Stroke(g,tint,3,{{39,15},{216,15}});
    Stroke(g,tint,2,{{167,22},{265,22}});
    g.Restore(state);
}

void Twilight(Graphics& g) {
    LinearGradientBrush evening(Point(0,0),Point(565,0),0xff2b194b,0x002b194b);
    Ramp(evening,{{0,0xf82e1b44},{.25f,0xe640275b},{.63f,0xbd533463},
                  {.81f,0x9d775190},{1,0x00503569}});
    g.FillRectangle(&evening,0,0,565,1080);
    LinearGradientBrush dusk(Point(0,400),Point(0,1080),0x00342c67,0xa8ff98a6);
    g.FillRectangle(&dusk,0,400,506,680);
    for(int i=0;i<7;++i) Oval(g,0x1bffd6b6,393,714,158.f-i*13,158.f-i*13);
    Oval(g,0xfdfde9d5,393,714,79,79);
    Oval(g,0xffffeee2,393,697,74,60);
    Pen halo(0xc7ffd3b4,1.4f);
    g.DrawEllipse(&halo,296,617,194,194);
    g.DrawEllipse(&halo,292,613,202,202);
    Cloud(g,238,740,1.05f,0xd7fbb5c5);
    Cloud(g,193,636,.87f,0x94fdd8d0);
    Cloud(g,289,497,.85f,0x76f2c5d8);
    Cloud(g,124,311,1.35f,0x5ec497dd);
    // Distant ridges drift into warmer mist at their feet.
    Facet(g,0xd09f6b9a,{{0,784},{225,681},{334,771},{367,756},{427,788},
                         {519,712},{544,769},{547,923},{0,917}});
    Facet(g,0xd17d568c,{{0,811},{202,853},{294,777},{359,827},{402,814},
                         {450,858},{537,806},{542,977},{0,999}});
    Cloud(g,162,832,1.18f,0x92efbdd4);
    Facet(g,0xf450376b,{{0,863},{135,907},{212,888},{306,904},{386,867},
                         {480,911},{545,877},{545,1080},{0,1080}});
    for(int i=0;i<61;++i) {
        const float x=float((67*i+32)%501), y=float(60+(47*i)%796);
        const float d=i%7?1.5f:2.6f;
        Oval(g,0xbfffe3b2,x,y,d,d);
    }
    GraphicsPath branch;
    branch.AddBezier(-8,92,119,174,215,18,369,182);
    branch.AddBezier(369,182,395,209,445,211,463,259);
    branch.AddBezier(463,259,446,222,385,231,357,197);
    branch.AddBezier(357,197,212,69,96,251,-8,136);
    SolidBrush bark(0xf1322045);
    g.FillPath(&bark,&branch);
    Pen limbs(0xfc43284d,5);
    g.DrawBezier(&limbs,369,192,383,272,478,251,433,386);
    g.DrawBezier(&limbs,347,182,409,183,418,122,494,197);
    g.DrawBezier(&limbs,377,214,366,272,418,317,378,357);
    Spray(g,360,184,106,.93f);
    Spray(g,455,195,103,.82f);
    Spray(g,418,262,173,.84f);
    Spray(g,441,344,159,.77f);
    Spray(g,398,387,204,.55f);
    // Foreground branch turns up and catches the bottom edge of the moon.
    Facet(g,0xff281940,{{0,1012},{118,968},{266,1037},{346,992},{377,969},
                        {468,814},{404,961},{523,906},{355,1014},{350,1080},{0,1080}});
    Spray(g,407,933,-18,1.1f);
    Spray(g,452,848,1,.68f);
    Spray(g,278,1020,39,1.11f);
    Spray(g,75,1033,-4,1.34f);
}

void Ribbon(Graphics& g,Part part) {
    const bool hot=part==Part::Hover, danger=part==Part::Danger;
    const bool banner=part==Part::Mission, info=part==Part::Info;
    const float w=banner?float(Scene::bannerWidth):340.f,h=part==Part::Slider?72.f:56.f;
    GraphicsPath path;
    path.AddLine(21.f,2.f,w-6,2.f);
    path.AddBezier(w-6,2.f,w-3,2.f,w-2,4.f,w-2,7.f);
    path.AddLine(w-2,7.f,w-2,h-22);
    path.AddBezier(w-2,h-22,w-2,h-12,w-11,h-2,w-23,h-2);
    path.AddLine(w-23,h-2,8.f,h-2);
    path.AddBezier(8.f,h-2,4.f,h-2,2.f,h-4,2.f,h-9);
    path.AddLine(2.f,h-9,2.f,23.f);
    path.AddBezier(2.f,23.f,2.f,11.f,11.f,2.f,21.f,2.f);
    LinearGradientBrush paper(PointF(0,0),PointF(w,0),0xff5b3165,0xff2a1a42);
    if(hot) Ramp(paper,{{0,0xffffb9d3},{.26f,0xffffe7db},{.74f,0xffffd7e5},{1,0xffe8b9ff}});
    else if(danger) Ramp(paper,{{0,0xfb73254a},{.38f,0xef541938},{1,0xe93e1934}});
    else if(info) Ramp(paper,{{0,0xea53295d},{.6f,0xe433204a},{1,0xc528193f}});
    else Ramp(paper,{{0,0xf76c386b},{.27f,0xf2492853},{.72f,0xeb362048},{1,0xe74d3066}});
    g.FillPath(&paper,&path);
    Pen rim(hot?0xffffebcd:danger?0xaca85166:0x9eca89bf,1.2f);
    g.DrawPath(&rim,&path);
    const auto gold=hot?0xffb06784:0xffffd4a0;
    const auto pink=hot?0xffd06297:0xffffb4cd;
    Pen braid(gold,1.2f);
    g.DrawBezier(&braid,7,24,8,14,13,7,28,7);
    g.DrawBezier(&braid,w-7,h-24,w-8,h-14,w-13,h-7,w-28,h-7);
    Oval(g,pink,31,7,1.7f,1.7f);
    Oval(g,pink,w-31,h-7,1.7f,1.7f);
    if(hot||banner) {
        auto state=g.Save();
        g.SetClip(&path,CombineModeIntersect);
        Cloud(g,w-156,h-11,.5f,hot?0x388d5dbb:0x2cdca3e3);
        Blossom(g,w-16,14,13,23,true);
        Blossom(g,w-28,6,4,32);
        g.Restore(state);
    }
}

void Sprig(Graphics& g) {
    Pen wood(0xff462540,4);
    g.DrawBezier(&wood,189,30,151,23,110,46,1,11);
    Pen edge(0xffffdead,1.5f);
    g.DrawBezier(&edge,187,31,144,22,71,41,1,11);
    Leaf(g,40,22,-45,.95f);
    Leaf(g,49,24,-118,1.03f);
    Leaf(g,91,29,-62,1.2f);
    Blossom(g,56,17,14,55,true);
    Blossom(g,31,19,9,32);
    Blossom(g,87,32,13,21);
    Blossom(g,124,15,15,37,true);
    Blossom(g,153,23,22,-21);
    Blossom(g,174,13,12,19);
}

void Charm(Graphics& g) {
    Pen thread(0xffffe9b9,1.45f);
    g.DrawLine(&thread,41,13,41,165);
    g.DrawEllipse(&thread,16,51,50,50);
    g.DrawEllipse(&thread,12,47,58,58);
    Blossom(g,41,76,23,13);
    Oval(g,0xffffd195,41,110,3,3);
    Oval(g,0xffffd195,41,40,3,3);
    for(int i=-4;i<=4;++i) {
        const float x=41.f+i*2;
        Stroke(g,i%2?0xfff797ac:0xffffc2b6,1.8f,{{41,118},{x,169.f-2*std::abs(i)}});
    }
    Oval(g,0xffffdae3,41,118,5,5);
    Oval(g,0xffdf6889,41,117,4,3);
}
} // namespace

void Bloom(Gdiplus::Graphics& g,Part part) {
    using namespace ink;
    switch(part) {
    case Part::Row: case Part::Hover: case Part::Danger: case Part::Slider:
    case Part::Info: case Part::Mission: Ribbon(g,part); break;
    case Part::Shade: Twilight(g); break;
    case Part::Emblem: Blossom(g,22,22,21,18); break;
    case Part::Wing: Sprig(g); break;
    case Part::Motif: Charm(g); break;
    case Part::Spark: {
        g.TranslateTransform(13,40);
        g.RotateTransform(35);
        g.ScaleTransform(1.65f,1.86f);
        GraphicsPath petal;
        Petal(petal);
        LinearGradientBrush silk(Point(0,0),Point(0,-24),0xfff384ae,0xffffe5d7);
        g.FillPath(&silk,&petal);
        break;
    }
    case Part::Thumb: Blossom(g,10,11,10,1); break;
    case Part::Fill: case Part::Track: {
        const bool fill=part==Part::Fill;
        LinearGradientBrush silk(Point(0,0),Point(304,0),fill?0xffff8eb2:0x92322244,fill?0xffffdda8:0xacaa84c6);
        Pen rail(&silk,5);
        rail.SetLineCap(LineCapRound,LineCapRound,DashCapFlat);
        g.DrawLine(&rail,3,6,301,6);
        break;
    }
    case Part::Glint:
        for(int i=1;i<9;++i)
            Oval(g,0x1afffffc,64,16,i*7.f,i*2.f);
        break;
    case Part::Count: break;
    }
}

void BloomScene(const Scene& s) {
    if(s.resume) {
        const int lift=int((1-s.open)*17);
        s.place(Part::Wing,635,975+lift,180,48,255,false);
        s.place(Part::Wing,1105,975+lift,180,48,255,true);
    }
    const int wind=s.moving?int(3.5f*std::sin(s.seconds*1.570796f)):0;
    s.place(Part::Motif,395+wind,379,80,172,238,false);
    s.place(Part::Motif,1445+wind,379,80,172,238,true);
    if(!s.moving) return;
    // A light breeze carries the petals outwards. Each one turns edge-on
    // twice as it falls. Stagger launch times and fade before wrapping.
    for(int i=0;i<12;++i) {
        const bool right=i%2!=0;
        const float t=std::fmod(i*.381966f+s.seconds/(i%3==0?7.5f:10.f),1.f);
        const float wave=t*12.56637f+i*9;
        const int y=int(196+821*t+33*std::cos(wave));
        const int x=int(432+26*(i%5)+163*t+45*std::sin(wave));
        const int h=14+i%4*4, w=int(h*(.36f+.64f*std::abs(std::cos(wave))));
        const int alpha=int(235*std::min({1.f,t*5,(1-t)*6}));
        s.place(Part::Spark,right?1920-x:x,y,w,h,alpha,(i%4)<2);
    }
}
} // namespace skesc::art
