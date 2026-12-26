#include "ui_main/art/skeeto_mainui_illustration.h"

namespace skmainart::bloom {
using namespace illustration;

namespace {
constexpr unsigned plum=0x291737, rose=0xff98bc, blossom=0xffd6e2, silk=0xfff4e1;

void Petal(Graphics& g,int alpha,unsigned tip,unsigned foot) {
    GraphicsPath p;
    p.AddBezier(0,0,-8,-6,-8,-15,-2,-16);
    p.AddLine(-2,-16,0,-13);
    p.AddLine(0,-13,2,-16);
    p.AddBezier(2,-16,8,-15,8,-6,0,0);
    LinearGradientBrush fade(Point(0,-16),Point(0,0),Ink(tip,alpha),Ink(foot,alpha));
    g.FillPath(&fade,&p);
    Line(g,Ink(0xeb5d93,alpha/2),.5f,0,-2,-2,-9);
    Line(g,Ink(0xeb5d93,alpha/2),.5f,0,-2,2,-8);
}

void Flower(Graphics& g,float x,float y,float r,float angle,int alpha=255,bool light=false) {
    auto state=g.Save();
    g.TranslateTransform(x,y);
    g.RotateTransform(angle);
    g.ScaleTransform(r/16,r/16);
    for(int i=0;i<5;++i) {
        Petal(g,alpha,light?silk:blossom,light?0xfc88af:0xc44472);
        g.RotateTransform(72);
    }
    Dot(g,Ink(light?0xff718c:0xc72e63,alpha),0,0,2);
    if(r>5) {
        for(int i=0;i<10;++i) {
            float yy=i%2?-6.f:-4.f;
            Line(g,Ink(0xffddb0,alpha),.6f,0,0,0,yy);
            Dot(g,Ink(silk,alpha),0,yy,.8f);
            g.RotateTransform(36);
        }
    }
    g.Restore(state);
}

// Ink branches, small buds, and fully open blossoms sit at different depths.
void Bough(Graphics& g) {
    GraphicsPath stem;
    stem.AddBezier(751,23,705,33,679,10,639,16);
    stem.AddBezier(639,16,611,20,605,36,552,38);
    stem.AddBezier(552,38,605,31,604,17,640,10);
    stem.AddBezier(640,10,696,2,727,33,743,1);
    stem.CloseFigure();
    SolidBrush ink(Ink(0x45203e));
    g.FillPath(&ink,&stem);
    Pen limb(Ink(0x5a2640),2.35f);
    Pen twig(Ink(0x88354a),1.15f);
    Pen bark(Ink(0xfc9777,163),.84f);
    g.DrawBezier(&limb,747,17,685,50,700,30,647,51);
    g.DrawBezier(&limb,696,35,692,58,671,46,664,67);
    g.DrawBezier(&limb,709,20,690,20,663,45,627,29);
    g.DrawBezier(&limb,625,16,599,27,598,11,578,15);
    g.DrawBezier(&twig,680,34,661,33,662,55,630,57);
    g.DrawBezier(&twig,612,22,649,30,609,30,635,51);
    g.DrawBezier(&twig,646,12,662,20,649,27,676,29);
    g.DrawBezier(&twig,599,30,568,23,575,32,553,21);
    g.DrawBezier(&twig,596,32,593,46,573,40,571,52);
    g.DrawBezier(&bark,746,23,697,33,681,10,648,14);
    g.DrawBezier(&bark,682,39,715,37,701,35,739,23);
    const PointF clusters[]={{731,35},{696,23},{717,13},{661,9},{627,20},{605,25},{561,35},
        {678,50},{647,48},{592,35},{657,31},{564,25},{571,49},{668,64},{702,31},{741,7}};
    for(int i=0;i<int(_countof(clusters));++i) {
        auto [x,y]=clusters[i];
        for(int j=0;j<13;++j) {
            float angle=3.77f*j+i*.73f;
            float radius=(i<6?3.f:1.7f)+j*.46f;
            float u=x+radius*std::cos(angle),v=y+radius*.67f*std::sin(angle);
            Dot(g,Ink(j%3?0xcb4980:0xff93aa,207),u,v,1.7f+(j%4)*.3f);
        }
        Flower(g,x+2,y+1,i<7?8.f:4.f,23.f*i,246,i%3==0);
    }
    Flower(g,728,32,17,8,255,true);
    Flower(g,707,9,10,12);
    Flower(g,640,12,14,16,255,true);
    Flower(g,616,24,10,-37,243,true);
    Flower(g,677,48,11,-8,248,true);
    Flower(g,716,49,8,22);
    Flower(g,569,34,6,-5,245,true);
    Flower(g,738,15,14,42);
}

void Hills(Graphics& g,float x,float y,float h,unsigned c) {
    GraphicsPath p;
    p.AddBezier(x,y,x+65,y+h,x+109,y-h*.7f,x+154,y+h*.2f);
    p.AddBezier(x+154,y+h*.2f,x+207,y+h*.6f,x+231,y-h,x+267,y-h*.53f);
    p.AddBezier(x+267,y-h*.53f,x+308,y,x+379,y+h*.6f,x+450,y-h*.31f);
    p.AddLine(x+450,y-h*.31f,x+450,95.f);
    p.AddLine(x+450,95.f,x,95.f);
    p.CloseFigure();
    SolidBrush ink(Ink(c,215));
    g.FillPath(&ink,&p);
}

void Pagoda(Graphics& g,float x,float y,float scale) {
    auto state=g.Save();
    g.TranslateTransform(x,y);
    g.ScaleTransform(scale,scale);
    Line(g,Ink(plum),1.4f,0,-49,0,0);
    for(int i=0;i<4;++i) {
        float w=17.f-i*2,top=-8.f-i*9;
        Fill(g,Ink(0x47284e),-w*.6f,top,w*1.2f,8);
        Polygon(g,Ink(0x321d44),{{-w-2,top-3},{-w+2,top-2},{-4,top-6},
                                  {0,top-11},{4,top-6},{w-2,top-2},{w+2,top-3},{w-1,top},{-w+1,top}});
        Line(g,Ink(0xf9baa9),.8f,-w,top,-w*.25f,top-3);
        for(float u=-w*.43f;u<=w*.49f;u+=3.5f)Fill(g,Ink(0xffc398),u,top+.3f,.98f,2);
    }
    g.Restore(state);
}

void Plate(Graphics& g,Part part,int w,int h) {
    const bool panel=part==Part::Panel,hot=part==Part::Focus,mode=part==Part::Mode;
    const bool feature=part==Part::Feature,utility=part==Part::Utility,danger=part==Part::Danger;
    // The silhouette follows a folded silk ribbon with two opposing soft corners.
    GraphicsPath p;
    p.AddBezier(1,15,1,5,6,1,15,1);
    p.AddLine(15,1,w-4,1);
    p.AddBezier(w-4,1,w-1,1,w-1,3,w-1,6);
    p.AddLine(w-1,6,w-1,h-15);
    p.AddBezier(w-1,h-15,w-1,h-6,w-6,h-1,w-15,h-1);
    p.AddLine(w-15,h-1,5,h-1);
    p.AddBezier(5,h-1,1,h-1,1,h-3,1,h-6);
    p.CloseFigure();
    unsigned tint=feature?0x945177:utility?0x644a85:danger?0x822e54:0x603c6e;
    const int alpha=panel?242:mode?151:209;
    PaintShape(g,p,hot?Ink(0xffffec):Ink(tint,alpha),hot?Ink(0xffb7d3):Ink(plum,alpha+12),
               float(h),hot?Ink(0xffebc7):Ink(0xffc8d7,feature?167:mode?48:99),1.f);
    if(panel)return;
    auto state=g.Save();
    g.SetClip(&p,CombineModeIntersect);
    Pen strand(Ink(hot?0x984576:0xffc6eb,hot?94:55),.7f);
    g.DrawBezier(&strand,0,h-8,92,h+17,w-46,h-17,w,h-11);
    g.DrawBezier(&strand,w-72,h,w-45,h-6,w-25,h,w+4,11);
    SolidBrush gauze(Ink(0xffe1fa,hot?71:19));
    g.FillEllipse(&gauze,-40,-19,206,30);
    if(hot||feature||utility) {
        Flower(g,w-16.f,6,10,28,hot?109:115,feature);
        Flower(g,w-27.f,12,5,7,93);
        Dot(g,Ink(silk,145),w-35.f,18,1);
    } else {
        g.TranslateTransform(w-26.f,3);
        g.RotateTransform(-108);
        g.ScaleTransform(.61f,.61f);
        Petal(g,119,0xf6c9e4,0xee73a7);
    }
    g.Restore(state);
}

} // namespace

void Panorama(Graphics& g) {
    Wash(g,Ink(0x5c447b),Ink(0xffacb1),0,0,744,98);
    Halo(g,0xffd2af,247,486,60,173,90);
    Dot(g,Ink(0xffedd0),490,39,28);
    Halo(g,0xffedbd,140,490,39,45,44);
    for(int i=0;i<26;++i) {
        float x=315.f+(137*i)%424,y=6.f+(11*i)%55,w=33.f+i%7*6;
        Halo(g,0xffd9ce,113,x,y,w,3);
        Line(g,Ink(0xffefd5,136),.8f,x-w*.84f,y+2,x+w*.33f,y+2);
    }
    Hills(g,313,58,17,0xc7839d);
    Hills(g,332,62,13,0x905f93);
    Hills(g,298,70,21,0x6a487d);
    Wash(g,Ink(0xf5afbc),Ink(0x674c83),311,73,435,26);
    Halo(g,0xffdf96,206,490,81,55,18);
    for(int i=0;i<65;++i) {
        float x=393.f+(i*79)%343,y=73.f+(i*47)%25;
        Line(g,Ink(i%2?0xffdfc1:0xa996cd,140),.75f,x,y,x+8+i%3*6,y);
        Line(g,Ink(0xffeed3,183),1,477.f+i*79%21,y,492.f+i*31%23,y);
    }
    Pagoda(g,425,73,.92f);
    Pagoda(g,587,74,.49f);
    // Torii standing in the water.
    for(float x:{519.f,538.f}) {
        Line(g,Ink(0x492442),3,x,54,x,81);
        Line(g,Ink(0x71375a,146),2.2f,x,83,x,95);
    }
    Pen beam(Ink(0x41203e),3.2f);
    g.DrawBezier(&beam,510,50,518,53,540,53,547,50);
    Line(g,Ink(0x662849),2,512,55,545,55);
    Line(g,Ink(0x662849),2,515,60,542,60);
    Line(g,Ink(0x662849),2,528,54,528,60);
    for(int i=0;i<5;++i) {
        float x=451.f+i*14,y=25.f+(i*17)%13;
        Pen bird(Ink(0x72334e,180),.8f);
        g.DrawBezier(&bird,x-3,y-2,x-1,y-1,x-1,y-1,x,y+1);
        g.DrawBezier(&bird,x,y+1,x+.5f,y-1,x+2,y-2,x+4,y-1);
    }
    Polygon(g,Ink(0x43284c),{{566,96},{590,85},{609,85},{636,73},{686,72},{721,65},{744,53},{744,98},{553,98}});
    for(int i=0;i<38;++i) {
        float x=591+i*4.f,y=85-(x-590)*.17f+(i*3)%7;
        Dot(g,Ink(i%3?0x643461:0xa54874,205),x,y,5);
    }
    Bough(g);
    Fill(g,Ink(0x361942),0,0,333,98);
    Wash(g,Ink(0x361942),Ink(0x361942,0),333,0,92,98,true);
    Pen glimmer(Ink(0xf9bcc7,121),.8f);
    g.DrawBezier(&glimmer,225,100,310,77,373,116,457,87);
    g.DrawBezier(&glimmer,264,98,315,96,370,100,442,82);
}

void Mark(Graphics& g) {
    Halo(g,0x631844,215,54,50,50,41);
    Flower(g,40,45,39,-5,255,true);
    Flower(g,85,27,18,14);
    Flower(g,76,70,17,29,255,true);

    // Continuous, pressure-shaped brush strokes. Keep the counters of the
    // two e's open at small editor-preview sizes.
    GraphicsPath s;
    s.AddBezier(185,33,209,9,163,7,134,21);
    s.AddBezier(134,21,108,34,206,37,195,61);
    s.AddBezier(195,61,185,90,83,85,104,61);
    s.AddBezier(104,61,110,55,129,54,142,60);
    s.AddBezier(142,60,116,54,98,72,129,74);
    s.AddBezier(129,74,172,79,202,62,164,54);
    s.AddBezier(164,54,134,48,100,37,121,19);
    s.AddBezier(121,19,149,-1,224,5,203,29);
    s.AddBezier(203,29,191,44,180,39,185,33);
    GraphicsPath k(FillModeWinding);
    k.AddBezier(202,71,213,49,227,20,244,6);
    k.AddBezier(244,6,249,3,256,5,252,12);
    k.AddBezier(252,12,237,34,223,61,214,75);
    k.AddBezier(214,75,210,81,198,78,202,71);
    k.StartFigure();
    k.AddBezier(218,53,238,44,253,27,267,31);
    k.AddBezier(267,31,278,38,253,49,234,54);
    k.AddBezier(234,54,249,80,258,69,278,55);
    k.AddBezier(278,55,252,91,238,80,222,57);
    k.CloseFigure();
    GraphicsPath e[2];
    for(int i=0;i<2;++i) {
        auto& p=e[i];
        p.AddBezier(280,60,277,80,313,67,335,49);
        p.AddBezier(335,49,306,84,253,91,267,58);
        p.AddBezier(267,58,279,28,330,26,313,47);
        p.AddBezier(313,47,303,58,291,59,280,60);
        p.StartFigure();
        p.AddBezier(282,54,295,33,316,32,299,47);
        p.AddBezier(299,47,294,51,287,53,282,54);
        Matrix shift;
        shift.Translate(55.f*i,0);
        p.Transform(&shift);
    }
    GraphicsPath t(FillModeWinding);
    t.AddBezier(386,65,397,38,410,21,420,9);
    t.AddBezier(420,9,426,3,436,6,432,12);
    t.AddBezier(432,12,416,37,406,47,400,66);
    t.AddBezier(400,66,398,77,432,61,446,49);
    t.AddBezier(446,49,408,83,379,86,386,65);
    t.StartFigure();
    t.AddBezier(373,36,394,26,460,24,476,29);
    t.AddBezier(476,29,439,28,399,35,385,38);
    t.AddBezier(385,38,373,43,369,40,373,36);
    GraphicsPath o;
    o.AddBezier(434,55,453,24,511,29,482,63);
    o.AddBezier(482,63,465,84,415,84,434,55);
    o.StartFigure();
    o.AddBezier(448,58,459,37,493,32,470,60);
    o.AddBezier(470,60,459,74,440,78,448,58);
    GraphicsPath swash;
    swash.AddBezier(178,90,246,78,422,82,507,88);
    swash.AddBezier(507,88,397,89,263,84,180,95);
    swash.CloseFigure();
    LinearGradientBrush milk(Point(0,3),Point(0,90),Ink(0xfff8ef),Ink(0xffc5d7));
    for(auto* p:{&s,&k,&e[0],&e[1],&t,&o,&swash})Lift(g,*p,Ink(0x3d153e,221),5.2f);
    for(auto* p:{&s,&k,&e[0],&e[1],&t,&o,&swash})g.FillPath(&milk,p);
    Flower(g,526,42,19,-15,255,true);
    Flower(g,503,64,10,23);
}

bool Finish(Graphics& g,Part part,int w,int h) {
    if(part>=Part::Row&&part<=Part::Panel) {
        Plate(g,part,w,h);
    } else if(part==Part::Rail) {
        Wash(g,Ink(0x311e49,243),Ink(0x381b51,0),0,0,float(w),float(h),true);
        Halo(g,0xda5a99,133,9,34,100,97);
        Halo(g,0x8766de,147,6,316,135,133);
        for(int i=0;i<53;++i) {
            float x=(i*71)%107+.4f,y=(i*17)%388+.4f;
            Dot(g,Ink(0xffd8df,102),x,y,i%4?.4f:1.1f);
        }
        for(int i=0;i<3;++i) {
            Pen silkThread(Ink(blossom,62),.55f);
            g.DrawBezier(&silkThread,0,86+i*4,17,52,53,104-i*7,129,1);
        }
    } else if(part==Part::Inlay) {
        g.TranslateTransform(-1,81);
        g.ScaleTransform(-1.11f,-1.03f);
        g.TranslateTransform(-744,0);
        Bough(g);
        Flower(g,545,47,4,38,222,true);
        Flower(g,524,36,2.6f,-11,221);
    } else if(part==Part::Particle) {
        g.TranslateTransform(59,14);
        g.RotateTransform(-126);
        g.ScaleTransform(3.55f,3.85f);
        Petal(g,245,0xfff3dd,rose);
    } else if(part==Part::Beam) {
        Halo(g,0xfff2d6,166,48,15,48,15);
        Flower(g,58,14,14,18,174,true);
        Flower(g,29,22,7,28,149);
    } else if(part==Part::Cursor) {
        Polygon(g,Ink(plum),{{0,0},{17,12},{10,15},{5,21}});
        Polygon(g,Ink(silk),{{1,1},{14,12},{8,13},{5,17}});
        Flower(g,12,14,5,13);
    } else return false;
    return true;
}

void Animate(const skmain::Motion& m) {
    if(m.layer==Part::Focus) {
        float t=m.shine,k=4*t*(1-t);
        m.Stamp(Part::Beam,102+49*t,1,84,33,.77f*k);
        m.Stamp(Part::Particle,206-40*t,19-12*t,23,16,k);
        return;
    }
    const bool banner=m.layer==Part::Horizon;
    for(int i=0;i<(banner?9:6);++i) {
        // Each petal has a different period, phase and tumble axis.
        float t=m.phase((banner?3400:6800)+283*i)+i*.62f;
        t-=std::floor(t);
        float wind=std::sin(t*7+i*3.f),turn=std::cos(t*12+i*.47f);
        float x=banner?603+23*i-170*t+27*wind:33+(i*41)%105-70*t+15*wind;
        float y=t*(banner?112:401)-11;
        float size=(i%3+2)*(banner?3.8f:2.8f);
        m.Stamp(Part::Particle,x,y,size*(.26f+.74f*std::abs(turn)),size*.86f,
                (banner?.96f:.53f)*std::min(1.f,6*t*(1-t)),turn<0);
    }
}
} // namespace skmainart::bloom
