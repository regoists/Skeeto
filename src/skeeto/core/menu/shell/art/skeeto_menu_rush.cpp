#include "menu/shell/art/skeeto_menu_illustration.h"

namespace skmenuart {
namespace {
using namespace illustration;

constexpr unsigned acid=0xd5ff21,blue=0x306bff,ice=0x7ce6ff,night=0x04091b;

void Flag(Graphics& g,Color ink,int x,int y,int size,int columns,int rows) {
    for (int j=0;j<rows;++j) {
        for (int i=j&1;i<columns;i+=2) {
            const int xx=x+i*size-size*j/2,yy=y+j*size;
            const int dx=size*(j+1)/2-size*j/2;
            Shape(g,ink,{{xx,yy},{xx+size,yy},{xx+size-dx,yy+size},{xx-dx,yy+size}});
        }
    }
}

void Wheel(Graphics& g,int x) {
    const auto s=g.Save();
    g.TranslateTransform(float(x),56);
    Oval(g,Ink(night),-16,-16,32,32);
    Pen rubber(Ink(0x344766),2.f),rim(Ink(0xe8ffb2),1.5f);
    g.DrawEllipse(&rubber,-14,-14,28,28);
    g.DrawEllipse(&rim,-10,-10,20,20);
    Oval(g,Ink(0xec5937),-6,-7,5,13);
    for (int i=0;i<7;++i) {
        Shape(g,Ink(0x97bad5),{{-1,-1},{-3,-10},{-1,-10},{2,-1}});
        g.RotateTransform(360.f/7);
    }
    Oval(g,Ink(night),-4,-4,8,8);
    Oval(g,Ink(acid),-2,-2,4,4);
    g.Restore(s);
}

// Low-slung silhouette lit from the upper left. Keep the nose and wheels
// clear of the streaks so the body still reads at 720p.
void Prototype(Graphics& g) {
    const Color lime=Ink(acid),black=Ink(night),pale=Ink(0xfcfff4);
    Pen edge(pale,1.1f);
    Oval(g,Ink(night,224),399,64,191,10);
    // Carbon wing, pylons, and the flat undertray.
    Shape(g,black,{{550,15},{594,15},{587,26},{576,26},{581,38},{567,38},{564,24},{551,23}});
    Shape(g,lime,{{552,15},{594,15},{590,19},{563,19}});
    Shape(g,Ink(0x347bff),{{574,18},{594,18},{588,24},{577,24}});
    Shape(g,black,{{396,64},{406,60},{430,56},{507,61},{575,50},{590,57},{575,67},{396,69}});
    GraphicsPath body;
    body.AddBezier(400,61,407,41,421,37,448,35);
    body.AddBezier(448,35,470,33,475,12,513,17);
    body.AddLine(513,17,529,19);
    body.AddLine(529,19,555,29);
    body.AddLine(555,29,580,32);
    body.AddLine(580,32,588,48);
    body.AddLine(588,48,578,56);
    body.AddLine(578,56,507,64);
    body.AddLine(507,64,399,64);
    body.CloseFigure();
    LinearGradientBrush skin(Point(0,20),Point(0,66),Ink(0xf7fff0),Ink(0x16338c));
    Color colors[]={Ink(0xf1fffc),Ink(0x75c4fb),Ink(0x2360ff),Ink(0x102491)};
    REAL stops[]={0,.39f,.45f,1};
    skin.SetInterpolationColors(colors,stops,4);
    g.FillPath(&skin,&body);
    g.DrawPath(&edge,&body);
    // Windscreen and canopy. Split reflections follow the A-pillar.
    Shape(g,black,{{456,36},{482,22},{503,18},{525,20},{549,30},{532,34},{462,38}});
    Shape(g,Ink(0x67bceb),{{460,35},{483,22},{493,21},{473,35}});
    Shape(g,Ink(0xdafdff),{{465,34},{489,21},{477,30}});
    Shape(g,Ink(0x135a95),{{486,32},{502,21},{519,21},{525,31}});
    Shape(g,Ink(0x07162f),{{487,35},{506,24},{512,24},{503,34}});
    Shape(g,Ink(0x78dcf6),{{523,22},{537,28},{526,28}});
    // Broad fluorescent stripes, cooling ducts and a stencilled race number.
    Shape(g,lime,{{401,59},{418,44},{438,39},{470,36},{455,49},{427,60}});
    Shape(g,black,{{460,62},{476,41},{506,40},{541,31},{525,54},{515,63}});
    Shape(g,lime,{{460,63},{485,36},{509,35},{492,60},{513,46},{536,41},{515,62}});
    Shape(g,Ink(0xe4ffad),{{485,36},{517,34},{485,42},{462,63}});
    Shape(g,black,{{480,45},{484,41},{492,41},{484,55},{477,55},{479,51},{482,51},{486,44},{484,44},{480,51},{477,51}});
    Shape(g,black,{{493,41},{503,41},{501,45},{491,55},{487,55},{497,45},{491,45}});
    Shape(g,Ink(0x143172),{{507,43},{523,36},{518,44},{498,52}});
    Line(g,Ink(ice),1.5f,{{467,58},{511,58},{523,55}});
    Shape(g,lime,{{518,37},{545,29},{572,31},{581,36},{576,40},{550,34}});
    Shape(g,black,{{553,38},{582,37},{585,44},{574,48},{555,41}});
    Shape(g,Ink(0xff5955),{{565,39},{583,39},{584,42},{573,42}});
    Shape(g,lime,{{457,61},{532,60},{522,64},{454,65}});
    // Mirror, headlights, splitter. Preserve a dark boundary on bright skies.
    Shape(g,black,{{470,38},{472,33},{469,30},{481,30},{480,34},{475,34},{474,37}});
    Shape(g,lime,{{468,31},{469,29},{480,29},{478,31}});
    Shape(g,black,{{402,57},{418,48},{431,46},{425,60},{404,64}});
    Shape(g,pale,{{410,49},{431,43},{423,49},{405,54}});
    Shape(g,Ink(ice),{{414,54},{425,51},{422,54},{408,57}});
    Shape(g,lime,{{397,64},{425,61},{419,65},{396,67}});
    for (int x:{443,550}) {
        Pen arch(pale,2.f);
        g.DrawArc(&arch,x-17,39,34,34,171,195);
        Wheel(g,x);
    }
    Halo(g,Ink(0xc6feff,195),386,41,45,21);
}

void Circuit(Graphics& g) {
    Wash(g,Ink(0x0c265c),Ink(0x070d20),0,0,600,80,true);
    Shape(g,Ink(blue,106),{{0,0},{118,0},{67,80},{0,80}});
    Shape(g,Ink(blue,113),{{52,80},{103,0},{219,0},{173,80}});
    Shape(g,Ink(0x143897),{{314,80},{421,0},{600,0},{600,80}});
    Shape(g,Ink(blue),{{362,80},{449,0},{600,0},{600,26},{389,80}});
    Shape(g,Ink(acid),{{385,34},{425,0},{471,0},{380,68},{409,36}});
    Shape(g,Ink(0xfaffbb),{{366,25},{401,0},{421,0}});
    Flag(g,Ink(0xb4daff,128),464,-1,14,12,5);
    for (int i=0;i<18;++i) {
        const int y=5+i*19%69,x=379+(i*71)%174;
        RectFill(g,Ink(i%3?ice:acid,150),x,y,17+i*i%63,i%3?1:2);
    }
    for (int x=18;x<355;x+=8) {
        if (x>=214 && x<278) continue;
        Shape(g,Ink(0xe1ff88,x<142?172:66),{{x,9},{x+4,2},{x+6,2},{x+2,9}});
    }
    RectFill(g,Ink(ice,94),217,5,59,1);
    Shape(g,Ink(night),{{353,80},{432,56},{600,47},{600,80}});
    Shape(g,Ink(blue),{{256,80},{437,66},{600,63},{600,80}});
    Shape(g,Ink(acid),{{303,80},{529,73},{600,76},{600,80}});
    Prototype(g);
    RectFill(g,Ink(acid),0,77,185,3);
    for (int i=0;i<3;++i) {
        const int x=178+i*9;
        Shape(g,Ink(acid),{{x,80},{x+5,72},{x+11,72},{x+6,80}});
    }
}

void RacingType(Graphics& g,Tile t) {
    if (t==logo) {
        Shape(g,Ink(acid),{{1,22},{17,4},{40,4},{32,12},{17,12},{9,22}});
        Shape(g,Ink(0xe9fdff),{{11,22},{17,15},{36,15},{18,36},{0,36},{7,28},{17,28},{22,22}});
        Shape(g,Ink(ice),{{23,36},{36,21},{34,30},{29,36}});
    } else if (t==wordmark) {
        Matrix rake(1,0,-.26f,1,7,2);
        g.MultiplyTransform(&rake);
        const Color white=Ink(0xffffff);
        Shape(g,white,{{-1,23},{-1,18},{12,18},{12,14},{0,14},{0,5},{5,0},{18,0},
                       {18,5},{6,5},{6,9},{18,9},{18,18},{13,23}});
        Shape(g,white,{{21,0},{27,0},{27,9},{34,0},{41,0},{32,11},{39,23},{32,23},{27,14},{27,23},{21,23}});
        for (int x:{41,60}) {
            Shape(g,white,{{x,0},{x+17,0},{x+17,5},{x+6,5},{x+6,9},{x+15,9},
                {x+15,14},{x+6,14},{x+6,18},{x+17,18},{x+17,23},{x,23}});
        }
        Shape(g,white,{{79,0},{97,0},{97,5},{91,5},{91,23},{85,23},{85,5},{79,5}});
        GraphicsPath loop(FillModeAlternate);
        Point corner[]={{99,5},{104,0},{116,0},{116,18},{111,23},{99,23}};
        loop.AddPolygon(corner,6);
        loop.AddRectangle(Rect(105,5,5,13));
        FillPath(g,white,loop);
    } else if (t==spark) {
        Shape(g,Ink(acid),{{0,24},{14,2},{26,2},{12,24}});
    } else if (t==trail) {
        Halo(g,Ink(0x66bfff,209),0,4,88,18);
        Shape(g,Ink(0xcafffc),{{1,13},{78,11},{87,13},{78,15}});
    }
}

void Switches(Graphics& g,Tile t) {
    const Color white=Ink(0xffffff);
    if (t==cap || t==keyWide || t==pressed || t==switchRail) {
        const int w=t.w-1,h=t.h-1;
        const int n=t==switchRail?3:5;
        Points tag={{1,n+1},{n+1,1},{w,1},{w,h-n},{w-n,h},{1,h},{1,n+1}};
        Shape(g,t==pressed?white:Ink(0xffffff,38),tag);
        Line(g,Ink(0xffffff,t==cap?195:234),1.5f,tag);
        if (t!=switchRail) Shape(g,white,{{w-8,h},{w,h-8},{w,h}});
    } else if (t==dot) Shape(g,white,{{0,12},{0,3},{3,0},{12,0},{12,9},{9,12}});
    else if (t==next) {
        for (int x:{2,11})
            Shape(g,Ink(0xffffff,x==2?152:255),{{x,4},{x+5,4},{x+11,12},{x+5,20},{x,20},{x+6,12}});
    } else if (t==arrow)
        Shape(g,white,{{4,10},{14,10},{11,6},{15,6},{21,12},{15,18},{11,18},{14,14},{4,14}});
    else RacingType(g,t);
}

void Lane(Graphics& g,Tile t) {
    if (t==grain) {
        Flag(g,Ink(0xffffff,139),212,0,16,15,5);
        Shape(g,Ink(0xffffff,130),{{12,80},{242,15},{183,80}});
    } else if (t==deck) {
        Wash(g,Ink(0x254fbe,191),Ink(0x0a1b46,241),0,0,600,48);
        Shape(g,Ink(0x031331),{{245,48},{270,0},{600,0},{600,48}});
        Flag(g,Ink(0x4c87fe,108),284,0,12,6,4);
        Shape(g,Ink(acid),{{241,48},{266,0},{271,0},{246,48}});
        RectFill(g,Ink(blue),242,0,358,2);
        RectFill(g,Ink(acid),0,0,268,2);
    } else if (t==focus) {
        Wash(g,Ink(0x2454dd,230),Ink(0x073579,175),0,0,600,32);
        Shape(g,Ink(acid),{{0,0},{7,0},{0,29}});
        Shape(g,Ink(acid),{{600,32},{593,32},{600,3}});
        Line(g,Ink(ice,182),1.f,{{0,31},{260,31},{268,28}});
    } else {
        const bool hot=t==searchBand;
        const int h=t.h-2;
        LinearGradientBrush lane(Point(0,0),Point(600,0),
            Ink(hot?0x1659f2:0x183777,229),Ink(hot?0x133c93:0x13295e,138));
        Point border[]={{2,h},{2,12},{12,2},{598,2},{598,h-10},{588,h}};
        g.FillPolygon(&lane,border,int(_countof(border)));
        Shape(g,Ink(0x071129,179),{{2,h},{2,12},{12,2},{68,2},{45,h}});
        Shape(g,Ink(hot?ice:blue,196),{{49,h},{71,2},{101,2},{79,h}});
        Shape(g,Ink(0x0b1b3a),{{54,h},{75,2},{105,2},{83,h}});
        Shape(g,Ink(hot?ice:acid),{{91,h},{112,2},{115,2},{94,h}});
        Shape(g,Ink(0x090d23,164),{{465,h},{520,2},{598,2},{598,h-10},{588,h}});
        Flag(g,Ink(hot?ice:0x5593ff,hot?187:52),496,4,9,6,4);
        Shape(g,Ink(hot?ice:blue,184),{{542,h},{563,2},{566,2},{545,h}});
        if (hot) {
            Line(g,Ink(ice),1.4f,{{2,h},{2,12},{12,2},{463,2}});
            Line(g,Ink(ice),1.4f,{{135,h},{588,h},{598,h-10},{598,2}});
        } else
            RectFill(g,Ink(0x5994ff,129),117,h,163,1);
    }
}
} // namespace

void Rush(Gdiplus::Graphics& g,Tile t) {
    if (t==skyline) Circuit(g);
    else if (t==band || t==searchBand || t==focus || t==deck || t==grain) Lane(g,t);
    else Switches(g,t);
}

void RushMotion(const Motion& m) {
    if (m.place==Motion::Header) {
        const float start=m.Cycle(1900);
        if (start<.45f) {
            const float u=start/.45f;
            m.Draw(trail,407+149*u,74,75,9,int(220*Beat(u)));
            m.Draw(trail,415+151*u,11,58,6,int(222*Beat(u)));
        }
        for (int i=0;i<3;++i) {
            const float p=m.Cycle(2850,i*75);
            if (p<.35f) m.Draw(spark,14+920*p,6,10,9,int(238*Beat(p/.35f)));
        }
    } else if (m.place==Motion::Entrance) {
        const float p=m.EntranceProgress();
        m.Draw(trail,418+132*p,33,84,9,int(251*Beat(p)));
    } else if (m.place==Motion::Search) {
        for (int i=0;i<3;++i) {
            const float p=m.Cycle(1870,i*135);
            if (p<.45f) m.Draw(spark,393+207*p,22,20,26,int(228*Beat(p/.45f)));
        }
    } else {
        const float p=std::min(1.f,m.Cycle(2220)*5.5f);
        m.Draw(trail,48+505*p,28,80,8,int(220*Beat(p)));
    }
}
} // namespace skmenuart
