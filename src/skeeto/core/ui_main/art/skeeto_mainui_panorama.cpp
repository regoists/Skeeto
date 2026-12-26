#include "ui_main/art/skeeto_mainui_atlas.h"
#include <initializer_list>

// Wide title illustrations. The left third is quiet for the live greeting.
// Every shape is drawn once at double resolution and clipped by the atlas.
namespace skmainart {
namespace {
using namespace Gdiplus;
void Face(Graphics& g,Color color,std::initializer_list<Point> pts) {
    SolidBrush b(color);
    g.FillPolygon(&b,pts.begin(),int(pts.size()));
}
void Disk(Graphics& g,Color color,int x,int y,int radius) {
    SolidBrush b(color);
    g.FillEllipse(&b,x-radius,y-radius,2*radius,2*radius);
}
void Sky(Graphics& g,Color top,Color bottom) {
    LinearGradientBrush b(Point(0,0),Point(0,98),top,bottom);
    b.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&b,0,0,744,98);
}
void Stars(Graphics& g,Color c,int limit) {
    SolidBrush spark(c);
    for(int i=1;i<=limit;i++) {
        const int x=247+(i*317)%497,y=4+(i*i*31+i*17)%66;
        const float r=i%13?.9f:1.7f;
        g.FillEllipse(&spark,float(x),float(y),r,r);
        if (i%23==0) {
            g.FillRectangle(&spark,x-2,y,5,1);
            g.FillRectangle(&spark,x,y-2,1,5);
        }
    }
}
void Pine(Graphics& g,Color c,int x,int y,int h) {
    const int r=std::max(2,h/6);
    Face(g,c,{{x,y-h},{x+r*2/3,y-h*55/100},{x+r/4,y-h*6/10},{x+r,y-h/4},
        {x+r/2,y-h/3},{x+r+1,y},{x-r-1,y},{x-r/2,y-h/3},{x-r,y-h/4},
        {x-r/4,y-h*6/10},{x-r*2/3,y-h*55/100}});
}
void Birds(Graphics& g,Color c,int x,int y) {
    for (int i=0;i<7;i++) {
        const int bx=x+i*13,by=y+(i*17%12)-i*2,r=i%3+3;
        Face(g,c,{{bx-r-1,by-2},{bx-1,by-1},{bx,by+1},{bx+3,by-2},{bx+r+2,by-3},{bx,by+3}});
    }
}
} // namespace

void Alpine(Graphics& g) {
    Sky(g,Color(255,9,21,51),Color(255,96,160,193));
    // Aurora curtains follow a slow wave with a finer ripple inside it.
    for(int band=0;band<2;band++) for(int i=180;i<744;i+=2) {
        float t=float(i);
        float y=band*9+29+16*std::sin(.021f*t)+7*std::sin(.043f*t+.8f);
        float h=27+12*std::cos(.028f*t);
        BYTE alpha=BYTE((.66f+.33f*std::sin(.07f*t))*(band?123:174)*std::min(1.f,(t-180)/75.f));
        Color c=band?Color(alpha,114,152,255):Color(alpha,71,255,218);
        LinearGradientBrush light(PointF(t,y-h),PointF(t,y),Color(0,c.GetR(),c.GetG(),255),c);
        light.SetWrapMode(WrapModeTileFlipXY);
        Pen p(&light,2.6f);
        g.DrawLine(&p,t+18,y-h,t,y);
    }
    Stars(g,Color(179,209,249,255),91);
    for (int i=5;i>0;--i) Disk(g,Color(25,164,232,255),553,40,21+i*i);
    Disk(g,Color(245,223,249,255),553,40,20);
    Disk(g,Color(91,157,207,232),543,32,5);
    Disk(g,Color(69,157,207,232),550,37,3);
    Face(g,Color(255,83,128,176),{{218,88},{331,36},{383,63},{420,41},{455,52},{483,28},{556,66},{636,30},{744,68},{744,98},{140,98}});
    Face(g,Color(255,33,65,112),{{275,94},{375,64},{414,34},{448,59},{469,51},{514,71},{578,41},{617,15},{660,54},{679,46},{744,73},{744,98},{175,98}});
    const Color snow(246,202,240,251);
    Face(g,snow,{{518,71},{578,41},{617,15},{601,39},{589,43},{571,60},{574,52},{556,62},{550,60}});
    Face(g,Color(255,96,144,198),{{617,15},{659,54},{644,46},{625,48},{630,42},{613,39},{621,38}});
    Face(g,snow,{{375,64},{414,34},{404,47},{405,52},{395,50},{396,54}});
    Face(g,Color(255,16,42,79),{{250,53},{332,63},{410,78},{471,62},{532,90},{647,54},{744,49},{744,98},{160,98}});
    for(int i=0;i<53;i++) {
        int x=260+9*i;
        int y=93-int(19*std::cos(i*.127f));
        Pine(g,Color(255,14,35,60),x,y,8+i*13%18);
    }
    const Color slate(255,6,21,39);
    Face(g,slate,{{295,98},{431,79},{530,92},{647,73},{744,64},{744,98}});
    for(int i=0;i<24;i++) Pine(g,slate,640+i*5,89,13+i*17%54);
    for(int i=0;i<14;i++) Pine(g,slate,320+i*8,100,16+i*27%31);
    // An occupied fire lookout against the ridge.
    Pen strut(slate,1.9f);
    g.DrawLine(&strut,498,50,494,95); g.DrawLine(&strut,510,50,514,95);
    for(int y=57;y<88;y+=14) {
        g.DrawLine(&strut,497,y,512,y+14); g.DrawLine(&strut,511,y,496,y+14);
    }
    Face(g,slate,{{487,42},{503,34},{520,42},{514,42},{514,52},{520,52},{520,55},{488,55},{488,52},{493,52},{493,42}});
    SolidBrush lamp(Color(255,255,206,122));
    for(int x=495;x<512;x+=5)g.FillRectangle(&lamp,x,43,4,5);
    g.DrawLine(&strut,510,38,510,23);
    Disk(g,Color(255,255,171,96),510,23,1);
}

void Transmission(Graphics& g) {
    Sky(g,Color(255,4,28,39),Color(255,40,131,125));
    Pen mesh(Color(57,120,242,210),.65f);
    for(int x=200;x<760;x+=16)g.DrawLine(&mesh,x,0,x,98);
    for(int y=4;y<96;y+=16)g.DrawLine(&mesh,185,y,744,y);
    Disk(g,Color(45,254,206,99),576,44,47);
    Disk(g,Color(255,255,192,68),576,44,36);
    SolidBrush bands(Color(235,28,101,105));
    for(int i=0;i<8;i++)g.FillRectangle(&bands,537,33+i*6,77,1+i/2);
    for(int layer=0;layer<2;layer++){
        SolidBrush building(layer?Color(255,8,35,46):Color(255,27,79,82));
        SolidBrush window(layer?Color(191,113,238,213):Color(78,224,255,219));
        for(int i=0;i<38;i++){
            const int x=263+i*13+layer*8;
            const int y=37+layer*19+i*43%29-((i%6)==1?19:0);
            g.FillRectangle(&building,x,y,10+i%6,98-y);
            if(i%3==0) g.FillRectangle(&building,x+6,y-10,1,11);
            for(int j=0;j<6;j++)if((j+i)%4)g.FillRectangle(&window,x+2,y+3+4*j,i%3+2,1);
        }
    }
    Pen wire(Color(255,6,28,38),2.f);
    g.DrawLine(&wire,496,11,484,89);g.DrawLine(&wire,496,11,507,89);
    for(int y=31;y<80;y+=9) {
        int a=(y-12)/7;
        g.DrawLine(&wire,496-a,y,497+a,y+9);g.DrawLine(&wire,496+a,y,495-a,y+9);
    }
    for(int r : {7,13,19}){
        Pen wave(Color(241,100,255,209),1.4f);
        g.DrawArc(&wave,496-r,16-r,2*r,2*r,-45,90);
        g.DrawArc(&wave,496-r,16-r,2*r,2*r,135,90);
    }
    Disk(g,Color(255,255,204,76),496,16,3);
    Pen line(Color(245,103,255,203),1.7f);
    for(int i=0;i<153;i++) {
        float x=float(284+3*i);
        float h=1+std::fabs(std::sin(x*.174f))*(2+19*std::pow(.5f+.5f*std::cos(x*.049f),8.f));
        g.DrawLine(&line,x,73.f-h,x,73.f+h);
    }
    for(int x=699;x<748;x+=10) Face(g,Color(210,255,204,69),{{x,7},{x+5,7},{x-1,17},{x-6,17}});
}

void Exodus(Graphics& g) {
    Sky(g,Color(255,100,47,46),Color(255,255,189,76));
    Disk(g,Color(58,255,184,84),536,47,55);
    Disk(g,Color(245,255,219,131),536,47,37);
    for(int i=0;i<16;i++) {
        const int x=196+i*107%527,y=14+i*17%51;
        Face(g,Color(46,255,226,162),{{x,y+3},{x+88,y},{x+62,y+2},{x+110,y+3}});
    }
    const Color dark(255,33,26,26);
    for(int i=0;i<25;i++) {
        SolidBrush block(Color(184,82,51,43));
        int x=300+i*19,y=53+((i*109)%24);
        g.FillRectangle(&block,x,y,22,98-y);
        if(i%3==0)g.FillRectangle(&block,x+9,y-13,4,16);
    }
    Face(g,dark,{{200,98},{394,72},{468,82},{571,71},{707,50},{744,66},{744,98}});
    Pen p(dark,2.f);
    for(int i=0;i<4;i++) {
        int x=563+i*48,y=55-i*i*5;
        g.DrawLine(&p,x,y,x,94); g.DrawLine(&p,x-9-i*3,y+4,x+9+i*3,y+4);
        if(i==3)break;
        Pen cable(dark,.8f);
        for(int j : {-8,8})g.DrawBezier(&cable,x+j,y+4,x+j+11,y+15,x+j+35,y+8,x+j+48,y+4-(2*i+1)*5);
    }
    Face(g,dark,{{399,37},{423,25},{447,37},{442,37},{442,56},{436,62},{409,62},{403,56},{403,37}});
    for(int x:{406,423,440})g.DrawLine(&p,x,56,x,85);
    g.DrawLine(&p,406,60,440,79);g.DrawLine(&p,440,60,406,79);
    Birds(g,dark,464,29);
    Pen scratch(Color(90,245,195,133),.6f);
    for(int i=0;i<70;i++) {
        const int x=223+i*133%515,y=2+i*107%96;
        g.DrawLine(&scratch,x,y,x+1+i%11,y-i%3);
    }
}
} // namespace skmainart
