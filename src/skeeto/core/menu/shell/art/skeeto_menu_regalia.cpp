#include "menu/shell/art/skeeto_menu_illustration.h"

namespace skmenuart {
namespace {
using namespace illustration;

const unsigned metal=0xffd48b, shell=0xffefbe, jade=0x65e1c0;

void Lozenge(Graphics& g,Color tint,int x,int y,int rx,int ry) {
    Shape(g,tint,{{x-rx,y},{x,y-ry},{x+rx,y},{x,y+ry}});
}

void Plume(Graphics& g,float length) {
    const auto s=g.Save();
    g.ScaleTransform(length/96.f,length/96.f);
    GraphicsPath feather;
    feather.AddBezier(0,0,-2,-40,-19,-83,0,-96);
    feather.AddBezier(0,-96,19,-83,2,-40,0,0);
    LinearGradientBrush vane(Point(-10,0),Point(10,0),Ink(0x07686c),Ink(0x011d28));
    Pen seam(Ink(metal,178),1.f);
    g.FillPath(&vane,&feather);
    g.DrawPath(&seam,&feather);
    Line(g,Ink(0x89e2b9,136),.9f,{{0,0},{0,-69}});
    for (int i=0;i<6;++i) {
        const int d=5+i/2,y=-35-5*i;
        Line(g,Ink(jade,86),.8f,{{-d,y-6},{0,y},{d,y-6}});
    }
    GraphicsPath eye;
    eye.AddBezier(0,-65,-20,-88,0,-102,6,-84);
    eye.AddBezier(6,-84,8,-79,4,-71,0,-65);
    FillPath(g,Ink(metal),eye);
    Oval(g,Ink(0x00877b),-5.6f,-89,11.2f,15);
    Oval(g,Ink(0x0c1835),-4,-86,8,10);
    Lozenge(g,Ink(0xacffe0),0,-82,2,3);
    g.Restore(s);
}

void Peacock(Graphics& g) {
    for (int row=0;row<2;++row) {
        auto s=g.Save();
        g.TranslateTransform(487,94);
        g.RotateTransform(row?8.f:2.f);
        for (int i=0;i<8;++i) {
            Plume(g,(row?73.f:106.f)+i*3.f);
            g.RotateTransform(11.5f);
        }
        g.Restore(s);
    }

    // The neck crosses the sun and joins the sweeps of the folded wing.
    GraphicsPath neck;
    neck.AddBezier(453,37,455,24,475,22,480,35);
    neck.AddBezier(480,35,487,54,465,55,517,60);
    neck.AddLine(517,60,550,83);
    neck.AddLine(550,83,470,83);
    neck.AddBezier(470,83,451,64,478,53,469,41);
    neck.AddBezier(469,41,465,36,462,44,453,37);
    LinearGradientBrush silk(Point(460,45),Point(487,48),Ink(0x031725),Ink(0x099e95));
    Pen gilt(Ink(shell),1.2f);
    g.FillPath(&silk,&neck);
    g.DrawPath(&gilt,&neck);
    Shape(g,Ink(0x091524),{{443,42},{454,34},{459,39}});
    Shape(g,Ink(shell),{{455,35},{463,30},{473,32},{467,37},{461,37}});
    Oval(g,Ink(0x071722),460,31,5,5);
    Oval(g,Ink(0xffffff),461,32,1.8f,1.8f);
    for (int i=0;i<4;++i) {
        const int x=469+6*i,y=i==0?11:9+i*2;
        Line(g,Ink(0x071d24),1.1f,{{470,28},{x,y}});
        Lozenge(g,Ink(0x00363b),x,y,3,4);
        Lozenge(g,Ink(jade),x,y,1,2);
    }
    Pen pen(Ink(jade),1.2f);
    g.DrawBezier(&pen,469,30,490,41,459,60,473,72);
    for (int i=0;i<5;++i) {
        GraphicsPath sweep;
        sweep.AddBezier(473+i*3,84,478+i*3,48+i*4,513,48+i*6,555-i*5,85);
        FillPath(g,Ink(i%2?0x127372:0x092932),sweep);
        g.DrawPath(&gilt,&sweep);
    }
}

void Palace(Graphics& g) {
    Wash(g,Ink(0x051517),Ink(0x0e554e),0,0,600,80);
    Halo(g,Ink(0x5dc8a6,104),-53,-34,183,148);
    for (int edge:{5,75}) {
        const int dir=edge==5?1:-1;
        Line(g,Ink(metal,159),1.f,{{0,edge+dir*13},{11,edge+dir*13},{11,edge+dir*6},
            {18,edge+dir*6},{18,edge},{168,edge},{174,edge+dir*4},{277,edge+dir*4}});
        Lozenge(g,Ink(metal),282,edge+dir*4,3,3);
        Wash(g,Ink(metal,140),Ink(metal,0),288,edge+dir*4,100,1);
    }
    Halo(g,Ink(0xffbd58,182),364,-61,221,203);
    auto s=g.Save();
    g.TranslateTransform(468,36);
    for (int i=0;i<20;++i) {
        Shape(g,Ink(metal,52),{{0,0},{-5,-79},{5,-79}});
        g.RotateTransform(18.f);
    }
    g.Restore(s);
    for (int r:{31,36,52,55}) {
        Pen ring(Ink(metal,r<40?200:109),1.f);
        g.DrawEllipse(&ring,468-r,36-r,2*r,2*r);
    }
    LinearGradientBrush gold(Point(0,8),Point(0,66),Ink(0xfff5bd),Ink(0xe49235));
    g.FillEllipse(&gold,440,8,56,56);
    for (int i=0;i<11;++i) {
        const int x=370+i*9,y=32+(17*i*i+5*i)%35;
        RectFill(g,Ink(0x072c31),x,y,11,80-y);
        RectFill(g,Ink(0x072c31),x+3,y-6,5,7);
        Line(g,Ink(metal,128),1.f,{{x,y},{x+3,y},{x+3,y-6},{x+8,y-6}});
        for (int k=y+4;k<76;k+=5) RectFill(g,Ink(metal,130),x+3,k,3,1);
    }
    Wash(g,Ink(0x0a3836),Ink(0x0a3836,0),344,0,83,80);
    Peacock(g);
    Wash(g,Ink(0x072326,0),Ink(0x041e1e,170),0,70,600,10,true);
    Line(g,Ink(metal,137),1.f,{{0,79},{600,79}});
}

void Fountain(Graphics& g,int x,int y,int radius,Color c) {
    auto s=g.Save();
    g.TranslateTransform(float(x),float(y));
    g.RotateTransform(-72.f);
    for (int i=-4;i<=4;++i) {
        const int r=radius-std::abs(i)*radius/8;
        Shape(g,c,{{0,0},{-r/8,-r+3},{0,-r},{r/8,-r+3}});
        g.RotateTransform(18.f);
    }
    g.Restore(s);
}

void Device(Graphics& g,Tile t) {
    if (t==wordmark) {
        // Thin double stems, large open counters and diamond terminals.
        auto stroke=Ink(0xffffff);
        Pen pen(stroke,2.5f);
        g.DrawBezier(&pen,18,6,13,-2,1,3,4,10);
        g.DrawBezier(&pen,4,10,6,15,19,12,18,20);
        g.DrawBezier(&pen,18,20,17,26,6,28,2,21);
        for (int x:{24,44,63}) {
            RectFill(g,stroke,x,2,3,24);
            RectFill(g,stroke,x+5,2,1,24);
            if (x==24) Line(g,stroke,2.5f,{{39,2},{29,14},{39,26}});
            else for (int y:{3,14,25}) RectFill(g,stroke,x,y-1,y==14?12:15,2);
        }
        RectFill(g,stroke,81,2,19,2);
        RectFill(g,stroke,88,2,3,24);
        RectFill(g,stroke,93,2,1,24);
        g.DrawEllipse(&pen,104,2,17,24);
        Lozenge(g,stroke,112,14,2,4);
    } else if (t==logo) {
        Fountain(g,20,26,23,Ink(metal));
        Lozenge(g,Ink(0x0a2927),20,25,12,13);
        Lozenge(g,Ink(shell),20,25,8,13);
        Lozenge(g,Ink(0x073432),20,24,5,9);
        Lozenge(g,Ink(jade),20,23,3,6);
    } else if (t==spark) {
        Halo(g,Ink(0xffdb7e,118),0,0,26,26);
        Lozenge(g,Ink(shell),13,13,12,2);
        Lozenge(g,Ink(0xffffff),13,13,2,13);
    } else if (t==trail) {
        Halo(g,Ink(0xffed94,183),0,4,88,18);
        Lozenge(g,Ink(shell),44,13,44,1);
    }
}

void Settings(Graphics& g,Tile t) {
    const Color white=Ink(0xffffff);
    if (t==cap || t==keyWide || t==pressed || t==switchRail) {
        const int w=t.w-1,h=t.h-1;
        const int n=t==switchRail?6:4;
        Points rim={{1,n+1},{n+1,1},{w-n,1},{w,1+n},{w,h-n},{w-n,h},{n+1,h},{1,h-n},{1,n+1}};
        Shape(g,t==pressed?white:Ink(0xffffff,26),rim);
        Line(g,Ink(0xffffff,t==cap?194:233),t==switchRail?1.85f:1.2f,rim);
    } else if (t==dot) Lozenge(g,white,6,6,6,6);
    else if (t==next) {
        Lozenge(g,white,8,12,4,5);
        Line(g,white,2.f,{{10,4},{18,12},{10,20}});
    } else if (t==arrow) {
        Line(g,white,2.f,{{12,6},{19,12},{12,18}});
        Line(g,white,2.f,{{4,12},{18,12}});
        Lozenge(g,white,6,12,3,3);
    } else Device(g,t);
}

void Strip(Graphics& g,Tile t) {
    if (t==grain) {
        for (int x=56;x<450;x+=56) Fountain(g,x,97,73,Ink(0xffffff,x/2));
    } else if (t==deck) {
        Wash(g,Ink(0x0f4b47,214),Ink(0x042022,229),0,0,600,48,true);
        Fountain(g,300,47,42,Ink(metal,116));
        Lozenge(g,Ink(0x0b433f),300,44,15,21);
        Lozenge(g,Ink(shell),300,36,5,10);
        for (int i=0;i<2;++i) {
            const int x=i?600:0,d=i?-1:1;
            Line(g,Ink(metal,175),1.f,{{x,1},{x+d*249,1},{x+d*259,11},{x+d*268,11}});
            Lozenge(g,Ink(metal),x+d*272,11,3,3);
        }
    } else if (t==focus) {
        Wash(g,Ink(0xc88735,97),Ink(0xc88735,48),0,0,600,32);
        Lozenge(g,Ink(metal),3,16,3,15);
        Lozenge(g,Ink(metal),597,16,3,15);
        RectFill(g,Ink(metal,116),6,31,588,1);
    } else {
        const bool hot=t==searchBand;
        const Color foil=Ink(hot?jade:metal,hot?189:87);
        const int h=t.h-2;
        LinearGradientBrush base(Point(0,0),Point(600,0),Ink(hot?0x126561:0x16453f,hot?235:176),Ink(0x0c3235,125));
        Point inset[]={{2,11},{11,2},{586,2},{598,14},{598,h-12},{586,h},{11,h},{2,h-9}};
        g.FillPolygon(&base,inset,int(_countof(inset)));
        Line(g,foil,1.f,{{2,11},{11,2},{54,2},{65,13},{96,13},{107,2},{220,2}});
        Line(g,foil,1.f,{{2,h-9},{11,h},{54,h},{65,h-11},{96,h-11},{107,h},{220,h}});
        Lozenge(g,Ink(0x073333),75,22,26,21);
        Line(g,foil,1.f,{{51,22},{75,2},{99,22},{75,h},{51,22}});
        for (int i=0;i<3;++i) {
            const int d=i*10;
            Line(g,foil,1.f,{{497+d,h},{517+d,22},{497+d,2}});
        }
        Line(g,foil,1.f,{{516,2},{586,2},{598,14},{598,h-12},{586,h},{516,h}});
        Lozenge(g,foil,550,22,4,8);
        LinearGradientBrush gleam(Point(220,0),Point(350,0),foil,Ink(metal,0));
        Pen glint(&gleam,1.f);
        for (int y:{2,h}) g.DrawLine(&glint,220,y,350,y);
    }
}
} // namespace

void Regalia(Gdiplus::Graphics& g,Tile t) {
    if (t==skyline) Palace(g);
    else if (t==band || t==searchBand || t==focus || t==deck || t==grain) Strip(g,t);
    else Settings(g,t);
}

void RegaliaMotion(const Motion& m) {
    if (m.place==Motion::Header) {
        for (int i=0;i<3;++i) {
            const float p=Beat(m.Cycle(3100,900*i));
            const float r=5+14*p*p*p;
            m.Draw(spark,421.f+76*i,i==1?30.f:14.f,r,r,int(240*p*p));
        }
        const float p=m.Cycle(4800);
        if (p<.52f) m.Draw(trail,48+614*p,75,76,10,int(218*Beat(p/.52f)));
    } else if (m.place==Motion::Entrance) {
        const float p=m.EntranceProgress();
        m.Draw(spark,501+49*p,22,19,19,int(237*Beat(p)));
    } else if (m.place==Motion::Search) {
        const float p=Beat(m.Cycle(2300));
        m.Draw(spark,550,22,11+9*p,11+9*p,int(90+165*p));
    } else {
        const float p=m.elapsed<470?m.elapsed/470.f:(m.elapsed-470)%3000/3000.f;
        m.Draw(trail,44+512*p,29,86,6,int(230*Beat(p)));
    }
}
} // namespace skmenuart
