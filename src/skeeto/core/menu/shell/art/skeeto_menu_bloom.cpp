#include "menu/shell/art/skeeto_menu_illustration.h"

namespace skmenuart {
namespace {
using namespace illustration;
constexpr unsigned peach=0xffdfa6,pink=0xffa3cb,lilac=0xd6b5f4,plum=0x2e183e;

void Petal(Graphics& g,Color edge,Color base) {
    GraphicsPath cup;
    cup.AddBezier(0,0,-3,-2,-8,-10,-2,-11);
    cup.AddLine(-2,-11,0,-9);
    cup.AddBezier(0,-9,4,-14,7,-5,0,0);
    LinearGradientBrush dye(Point(0,-11),Point(0,0),edge,base);
    dye.SetWrapMode(WrapModeTileFlipXY);
    g.FillPath(&dye,&cup);
}

void Flower(Graphics& g,int x,int y,float size,float angle,bool light=true) {
    auto s=g.Save();
    g.TranslateTransform(float(x),float(y));
    g.ScaleTransform(size,size);
    g.RotateTransform(angle);
    for (int i=0;i<5;++i) {
        Petal(g,Ink(light?0xfff9e9:0xffc6dd),Ink(light?0xff8ab6:0xb34384));
        g.RotateTransform(72);
    }
    Oval(g,Ink(0xb33476,160),-2.8f,-2.8f,5.6f,5.6f);
    for (int i=0;i<5;++i) {
        Line(g,Ink(peach),.7f,{{0,0},{0,-4}});
        Oval(g,Ink(0xfffbc9),-.75f,-5,1.5f,1.5f);
        g.RotateTransform(72);
    }
    g.Restore(s);
}

void Bough(Graphics& g) {
    const Color bark=Ink(0x341734),twig=Ink(0x572043);
    GraphicsPath stem;
    stem.AddBezier(607,-4,581,-3,554,19,541,27);
    stem.AddBezier(541,27,524,38,530,31,508,42);
    stem.AddBezier(508,42,531,35,540,42,556,29);
    stem.AddBezier(556,29,574,17,585,13,605,12);
    FillPath(g,bark,stem);
    Shape(g,twig,{{600,1},{565,15},{543,32},{570,19},{600,8}});
    Pen twigs(twig,2.2f),stipples(bark,1.4f);
    twigs.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    g.DrawBezier(&twigs,556,23,531,9,509,13,478,10);
    g.DrawBezier(&twigs,572,14,570,34,543,51,512,54);
    g.DrawBezier(&twigs,585,13,576,42,587,53,563,64);
    g.DrawBezier(&stipples,528,15,518,21,501,25,482,22);
    g.DrawBezier(&stipples,539,48,543,56,539,63,525,64);
    g.DrawBezier(&stipples,550,24,545,13,546,5,531,2);
    g.DrawBezier(&stipples,574,34,589,45,592,40,604,42);
    for (int i=0;i<17;++i) {
        const int x=487+53*i%112,y=i<9?10+i*i%8:7+i*13%25;
        Oval(g,Ink(i%2?0xef739e:0xffcfe0),float(x),float(y),4,3);
    }
    Flower(g,518,14,.78f,19,false);
    Flower(g,495,11,.56f,-10);
    Flower(g,502,23,.45f,35);
    Flower(g,537,12,.96f,15);
    Flower(g,524,36,.85f,51,false);
    Flower(g,511,41,.58f,5);
    Flower(g,549,33,1.22f,50);
    Flower(g,577,8,1.62f,33,false);
    Flower(g,589,23,.68f,16);
    Flower(g,564,20,.9f,45);
    Flower(g,596,2,1.56f,-8);
    Flower(g,531,49,.53f,50);
    Flower(g,519,54,.42f,7,false);
    Flower(g,569,58,.77f,12,false);
    Flower(g,578,48,1.19f,52);
    Flower(g,598,44,.84f,39,false);
    Flower(g,530,64,.42f,39);
}

void Shore(Graphics& g) {
    Shape(g,Ink(0x976392),{{326,64},{369,50},{395,43},{420,53},{433,49},{451,58},
          {468,46},{484,41},{495,45},{517,41},{542,53},{564,43},{601,53},{600,80},{330,80}});
    Shape(g,Ink(0x69467f),{{329,51},{365,39},{393,49},{414,46},{446,60},
          {479,54},{521,49},{548,52},{580,45},{600,54},{600,80},{330,80}});
    Wash(g,Ink(0xbe7da1),Ink(0x422846),370,61,230,19,true);
    for (int i=0;i<23;++i) {
        const int y=61+i%16,x=418+(i*47)%37;
        RectFill(g,Ink(peach,157-6*(i%16)),x,y,2+i*5%24,1);
    }
    const auto dark=Ink(plum);
    Shape(g,dark,{{449,64},{466,58},{478,60},{497,55},{528,57},
          {534,62},{570,54},{600,56},{600,80},{541,80},{514,71},{490,69},{474,65}});
    // Tucked between the moon and the flowering bough.
    Line(g,dark,1.5f,{{479,19},{479,61}});
    Oval(g,dark,477.5f,22,3,3);
    for (int i=0;i<3;++i) {
        const int y=33+9*i,w=10+3*i;
        Shape(g,dark,{{479-w,y-2},{475,y-3},{479,y-8},{483,y-3},{479+w,y-2},
            {483+i,y+1},{483+i,y+10},{475-i,y+10},{475-i,y+1}});
        for (int x:{476,479,482}) RectFill(g,Ink(peach),x,y+1,1,3);
    }
    for (int i=0;i<10;++i) {
        const int x=487+11*i,y=36+(13*i)%24;
        Shape(g,dark,{{x,y},{x+3,y+6},{x+1,y+5},{x+5,y+12},{x+3,y+11},{x+8,y+24},
                      {x-8,y+24},{x-3,y+11},{x-5,y+12},{x-1,y+5},{x-3,y+6}});
    }
}

void DuskSky(Graphics& g) {
    Wash(g,Ink(0x705399),Ink(0xffb29c),325,0,275,63,true);
    Halo(g,Ink(0xffedbe,145),376,-33,134,123);
    Oval(g,Ink(0xfff6d4),422,9,42,42);
    for (int i=0;i<6;++i) {
        const int x=i%2?439+i*4:369+i*9,y=13+i*6;
        Shape(g,Ink(0xffc6b8,173),{{x,y},{x+21,y-2},{x+28,y-2},{x+45,y+1},{x+19,y+1}});
    }
    Shore(g);
    LinearGradientBrush cover(Point(0,0),Point(438,0),Ink(plum),Ink(plum,0));
    Color colors[]={Ink(0x241934),Ink(0x352148),Ink(0x352148),Ink(0x352148,0)};
    REAL stops[]={0,.73f,.86f,1};
    cover.SetInterpolationColors(colors,stops,4);
    cover.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&cover,0,0,438,80);
    Halo(g,Ink(0xda82af,84),-40,-48,196,186);
    Bough(g);
    for (int i=0;i<22;++i) {
        const float x=float(33+i*137%420),y=float(6+i*37%66);
        if (x>61 && x<387 && y>17 && y<63) continue;
        Oval(g,Ink(peach,146),x,y,1.6f,1.6f);
    }
    Pen gold(Ink(peach,150),1.f);
    g.DrawBezier(&gold,0,68,125,91,277,55,394,79);
    g.DrawBezier(&gold,0,75,117,90,245,56,349,79);
    Flower(g,198,70,.61f,33);
    Flower(g,212,68,.33f,11,false);
}

void Hand(Graphics& g,Tile t) {
    if (t==logo) {
        Halo(g,Ink(0xff9ad8,139),0,0,40,40);
        Flower(g,20,20,1.78f,0);
    } else if (t==wordmark) {
        // One hand-lettered title with gently slanting ascenders.
        Pen stem(Ink(0xffffff),3.6f),join(Ink(0xffffff),2.3f);
        for (auto p:{&stem,&join}) p->SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        Matrix italic(1,0,-.19f,1,4,0);
        g.MultiplyTransform(&italic);
        g.DrawBezier(&stem,21,7,19,-1,4,3,5,9);
        g.DrawBezier(&stem,5,9,6,14,22,13,22,19);
        g.DrawBezier(&stem,22,19,22,27,5,27,3,20);
        g.DrawLine(&stem,29,3,29,24);
        g.DrawBezier(&stem,30,18,35,17,38,12,40,10);
        g.DrawBezier(&stem,34,16,38,16,40,27,46,23);
        for (int x:{46,64}) {
            g.DrawBezier(&stem,x+1,18,x+14,18,x+15,10,x+9,10);
            g.DrawBezier(&stem,x+9,10,x+1,10,x-1,18,x+2,22);
            g.DrawBezier(&join,x+2,22,x+6,27,x+14,24,x+18,18);
        }
        g.DrawBezier(&stem,88,4,88,14,84,31,97,22);
        g.DrawLine(&join,82,10,96,9);
        g.DrawBezier(&stem,105,10,95,14,98,29,108,24);
        g.DrawBezier(&stem,108,24,116,20,112,9,105,10);
        g.DrawBezier(&join,103,12,107,18,115,18,119,11);
        Oval(g,Ink(0xffffff),114,3,4,4);
    } else if (t==spark) {
        g.TranslateTransform(21,22);
        g.RotateTransform(-42);
        g.ScaleTransform(1.8f,2.f);
        Petal(g,Ink(0xffefd9),Ink(0xff6faa));
    } else if (t==trail) {
        Halo(g,Ink(0xffaece,143),0,0,88,26);
        Flower(g,44,13,1.08f,16);
    }
}

void Settings(Graphics& g,Tile t) {
    const Color white=Ink(0xffffff);
    if (t==cap || t==keyWide || t==pressed || t==switchRail) {
        const int w=t.w-2,h=t.h-2,r=t==keyWide?16:h;
        GraphicsPath ring;
        ring.AddArc(1,1,r,h,90,180);
        ring.AddArc(w-r+1,1,r,h,270,180);
        ring.CloseFigure();
        FillPath(g,t==pressed?white:Ink(0xffffff,29),ring);
        Pen trim(Ink(0xffffff,201),t==switchRail?1.8f:1.25f);
        g.DrawPath(&trim,&ring);
    } else if (t==dot) {
        Oval(g,white,0,0,12,12);
    } else if (t==next) {
        GraphicsPath pair;
        pair.AddBezier(18,12,13,12,8,10,6,3);
        pair.AddBezier(6,3,14,4,16,6,18,12);
        pair.AddBezier(18,12,13,12,8,14,6,21);
        pair.AddBezier(6,21,14,20,16,18,18,12);
        FillPath(g,white,pair);
        Oval(g,white,5,10,4,4);
    } else if (t==arrow) {
        Pen pen(white,2.2f);
        pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawBezier(&pen,5,13,9,10,13,12,19,12);
        g.DrawBezier(&pen,13,7,15,10,17,11,19,12);
        g.DrawBezier(&pen,13,17,15,14,17,13,19,12);
    } else Hand(g,t);
}

void Silk(Graphics& g,Tile t) {
    if (t==grain) {
        Pen water(Ink(0xffffff,140),1.6f);
        for (int row=0;row<3;++row) for (int x=141;x<426;x+=66) {
            const int cx=x+(row%2)*33,cy=56+22*row-(x-141)/6;
            for (int r=8;r<=32;r+=6) g.DrawArc(&water,cx-r,cy-r,r*2,r*2,180,180);
        }
    } else if (t==deck) {
        Wash(g,Ink(0x5d3864,233),Ink(0x392750,237),0,0,600,48);
        Pen wave(Ink(peach,126),1.f);
        g.DrawBezier(&wave,0,3,90,-7,211,17,300,5);
        g.DrawBezier(&wave,300,5,421,19,496,-9,600,4);
        g.DrawBezier(&wave,190,48,245,39,258,28,294,32);
        g.DrawBezier(&wave,306,32,349,17,358,44,404,48);
        Flower(g,300,31,1.32f,8);
        Flower(g,318,21,.67f,18,false);
        Flower(g,281,35,.44f,39);
    } else if (t==focus) {
        Wash(g,Ink(0xe277a7,129),Ink(0x9b5ca6,77),0,0,600,32);
        Pen wave(Ink(peach,171),1.f);
        g.DrawBezier(&wave,0,31,127,26,188,35,307,30);
        Flower(g,4,16,.48f,8);
        Flower(g,596,16,.48f,41);
    } else {
        const bool hot=t==searchBand;
        const int h=t.h-3;
        GraphicsPath silk;
        silk.AddArc(1,3,38,h-3,90,180);
        silk.AddBezier(20,3,240,3,405,1,580,3);
        silk.AddArc(561,3,38,h-3,270,180);
        silk.CloseFigure();
        LinearGradientBrush dusk(Point(0,0),Point(600,0),
            Ink(hot?0x98456b:0x633b64,hot?213:174),Ink(hot?0x7c467a:0x403059,166));
        g.FillPath(&dusk,&silk);
        Pen edge(Ink(hot?peach:lilac,hot?160:51),1.f);
        g.DrawPath(&edge,&silk);
        g.DrawBezier(&edge,38,h,57,37,54,2,83,3);
        g.DrawBezier(&edge,74,h,101,38,92,7,116,3);
        g.DrawBezier(&edge,385,h,495,38,501,6,570,3);
        g.DrawBezier(&edge,466,h,527,34,514,20,554,16);
        Oval(g,Ink(hot?peach:pink,117),552,14,4,4);
        Oval(g,Ink(hot?peach:pink,172),539,21,3,3);
        if (!hot) Flower(g,523,19,.6f,24,false);
    }
}
} // namespace

void Bloom(Gdiplus::Graphics& g,Tile t) {
    if (t==skyline) DuskSky(g);
    else if (t==band || t==searchBand || t==focus || t==deck || t==grain) Silk(g,t);
    else Settings(g,t);
}

void BloomMotion(const Motion& m) {
    if (m.place==Motion::Header) {
        for (int i=0;i<6;++i) {
            const float p=m.Cycle(4300+271*i,1137*i);
            const float bend=std::sin(8.f*p+i*2.f);
            const float size=6.f+(i%3)*3.f;
            const float x=526+(i*29)%60-p*113+11*bend;
            const float y=7+66*p;
            m.Draw(spark,x,y,size*(.42f+.58f*std::abs(bend)),size,
                   int(243*std::min(1.f,3.5f*Beat(p))),bend<0);
        }
    } else if (m.place==Motion::Entrance) {
        const float p=m.EntranceProgress();
        m.Draw(spark,525-43*p,9+23*p,9+5*Beat(p),13,int(250*Beat(p)));
    } else if (m.place==Motion::Search) {
        const float p=Beat(m.Cycle(3300));
        m.Draw(trail,523,19,68+17*p,20+5*p,201+int(53*p));
    } else {
        const float p=m.elapsed<720?m.elapsed/720.f:(m.elapsed-720)%3500/3500.f;
        m.Draw(spark,305-82*p,7+18*p,12,12,int(182*Beat(p)),true);
    }
}
} // namespace skmenuart
