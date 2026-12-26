#include "ui_main/art/skeeto_mainui_illustration.h"

namespace skmainart::rush {
using namespace illustration;

namespace {
constexpr unsigned asphalt=0x060e27, cobalt=0x1943ff, volt=0xdcff2f, sky=0x71c7ff;

// Sheared, rippling flag with lighter folds on the crest.
void Flag(Graphics& g,float x,float y,float d,int across,int down,unsigned rgb,int alpha) {
    auto vertex=[&](int i,int j) {
        float t=i*.66f+j*.16f;
        return PointF(x+(i-j*.56f)*d,y+(j+.55f*std::sin(t))*d);
    };
    for(int i=0;i<across;++i)for(int j=i%2;j<down;j+=2) {
        float k=.77f+.23f*std::cos(i*.66f+j*.16f);
        Polygon(g,Ink(rgb,int(alpha*k)),{vertex(i,j),vertex(i+1,j),vertex(i+1,j+1),vertex(i,j+1)});
    }
}

void Wheel(Graphics& g,float x,float y,float rx,float ry) {
    auto state=g.Save();
    g.TranslateTransform(x,y);
    g.ScaleTransform(rx/20,ry/20);
    Dot(g,Ink(0x020413),0,0,20);
    Ring(g,Ink(0x5d7bcc),1.1f,0,0,18);
    Pen tyre(Ink(volt),1.6f);
    for(int i=0;i<3;++i) {
        g.DrawArc(&tyre,-17,-17,34,34,14,55);
        g.RotateTransform(120);
    }
    Dot(g,Ink(0x243565),0,0,13);
    Ring(g,Ink(0x8cbbff),1,0,0,13);
    Ring(g,Ink(0x0b1228),2,0,0,9);
    Fill(g,Ink(0xf24742),-10,-4,4,9);
    for(int i=0;i<8;++i) {
        Polygon(g,Ink(0x13193e),{{-2,1},{0,-12},{3,-13},{1,1}});
        Line(g,Ink(0xbbdafc),.86f,-1,0,0,-12);
        g.RotateTransform(45);
    }
    Dot(g,Ink(0x05071c),0,0,4);
    Dot(g,Ink(volt),0,0,2);
    g.Restore(state);
}

void Racer(Graphics& g) {
    auto state=g.Save();
    g.TranslateTransform(432,1);
    // Split rear wing, uprights, far wheels and undercarriage.
    Polygon(g,Ink(0x03091d),{{202,19},{252,10},{261,10},{256,18},{236,20},{234,33},{224,31},
        {226,21},{219,22},{218,30},{213,31},{214,22},{202,23}});
    Polygon(g,Ink(volt),{{243,12},{264,8},{259,18},{245,19}});
    Line(g,Ink(0xffffff),1,203,19,254,10);
    Dot(g,Ink(0x040719),38,73,16);
    Polygon(g,Ink(0x01061b),{{6,79},{112,91},{219,75},{252,61},{241,43},{26,55}});
    Halo(g,0x4c81ff,177,119,90,132,6);
    // Body silhouette, including both wheel wells.
    GraphicsPath shell;
    shell.AddBezier(6,64,9,51,15,48,72,38);
    shell.AddBezier(72,38,101,16,111,15,144,13);
    shell.AddBezier(144,13,190,9,197,26,234,26);
    shell.AddLine(234,26,251,32);
    shell.AddLine(251,32,249,61);
    shell.AddLine(249,61,235,66);
    shell.AddBezier(235,66,237,29,199,27,199,70);
    shell.AddLine(199,70,132,85);
    shell.AddBezier(132,85,136,36,89,37,91,85);
    shell.AddLine(91,85,4,77);
    shell.CloseFigure();
    PaintShape(g,shell,Ink(0x72ccff),Ink(0x0821ad),74,Ink(0x88cdff),1.2f);
    // Canopy. A separate blue reflection cuts across both pieces of glass.
    Polygon(g,Ink(0x071533),{{77,38},{106,20},{124,17},{168,15},{191,24},
        {198,29},{141,39},{136,37},{104,38}});
    Polygon(g,Ink(0x4479c4),{{78,38},{106,20},{124,18},{155,17},{117,25}});
    Polygon(g,Ink(0x24447b),{{85,36},{136,22},{128,29}});
    Polygon(g,Ink(0x80eaff),{{93,26},{112,17},{171,14},{163,17},{111,20}});
    Polygon(g,Ink(0x4993d3),{{147,31},{164,16},{187,23},{160,22}});
    Polygon(g,Ink(0x0b4cd8),{{132,39},{158,15},{165,15},{141,39}});
    Polygon(g,Ink(0x0f3396),{{166,36},{170,17},{176,19},{174,34}});
    Polygon(g,Ink(0x061444),{{198,27},{178,17},{220,27},{205,33}});
    Polygon(g,Ink(0xf7feff),{{153,15},{174,14},{199,25},{190,23},{174,17}});
    // Faceted hood and a paired racing stripe, following the foreshortened hood.
    Polygon(g,Ink(0x0632cf),{{13,51},{75,38},{143,38},{89,53},{76,61},{11,56}});
    Polygon(g,Ink(0x3f81fe),{{12,53},{72,39},{101,38},{75,46},{50,57}});
    Polygon(g,Ink(0x093691),{{51,57},{91,44},{122,40},{75,59}});
    Polygon(g,Ink(0x072264),{{37,48},{73,45},{62,50},{34,51}});
    Polygon(g,Ink(volt),{{15,53},{36,48},{81,38},{97,38},{44,52},{37,57}});
    Polygon(g,Ink(volt),{{44,57},{54,52},{102,38},{109,38},{58,54},{51,58}});
    Line(g,Ink(0xc5eeff),1,9,55,64,58);
    Polygon(g,Ink(0x161f48),{{6,60},{17,65},{68,67},{81,62},{88,65},{86,79},{44,80},
                              {5,75},{4,71}});
    Polygon(g,Ink(0x020418),{{21,63},{60,65},{56,77},{16,73}});
    Polygon(g,Ink(0x010316),{{69,68},{86,65},{82,77},{65,76}});
    for(int i=0;i<3;++i)Line(g,Ink(0x33447e),.7f,20,66+i*3.f,56,68+i*3.f);
    Polygon(g,Ink(0x010422),{{5,77},{60,81},{96,82},{91,88},{0,81}});
    Line(g,Ink(volt),1.8f,1,79,91,86);
    // Doors, side skirt and the giant cut numeral.
    Polygon(g,Ink(0x063bcd),{{115,48},{172,36},{224,30},{197,44},{190,69},{133,77}});
    Polygon(g,Ink(0x081643),{{134,68},{195,46},{216,33},{193,64},{137,80}});
    Polygon(g,Ink(0x2867ff),{{136,72},{191,52},{188,60},{157,69}});
    Polygon(g,Ink(volt),{{124,47},{218,29},{186,47},{201,36},{132,54}});
    Polygon(g,Ink(volt),{{131,81},{171,65},{146,78},{201,61},{197,70},{132,86}});
    Line(g,Ink(0x97eaff),.9f,132,86,202,71);
    Polygon(g,Ink(0x121e4d),{{141,44},{178,37},{186,66},{139,72}});
    Polygon(g,Ink(0xf9ffff),{{144,51},{148,47},{158,45},{160,48},{157,63},{154,66},{144,68},{142,65}});
    Polygon(g,Ink(0x132c57),{{149,51},{155,50},{152,62},{147,63}});
    Polygon(g,Ink(0xf3ffff),{{162,45},{180,42},{179,46},{167,64},{161,65},{174,48},{161,50}});
    Line(g,Ink(0xd3fcff),1,181,42,185,61);
    Polygon(g,Ink(0xe62250),{{231,32},{251,34},{250,39},{239,37}});
    Polygon(g,Ink(0x07134d),{{241,46},{251,42},{249,57},{238,61}});
    Polygon(g,Ink(0x020d38),{{139,35},{135,28},{126,31},{129,37},{143,39}});
    Polygon(g,Ink(volt),{{126,31},{136,27},{138,31},{129,34}});
    // Headlamps and near wheels.
    Polygon(g,Ink(0x071429),{{59,58},{69,54},{104,47},{87,61},{72,64}});
    Polygon(g,Ink(0x9eefff),{{61,58},{99,49},{84,60},{68,61}});
    Polygon(g,Ink(0xffffff),{{65,58},{92,52},{81,58},{68,60}});
    Line(g,Ink(0xffffff),2,9,54,16,59);
    Line(g,Ink(volt),1.6f,66,64,81,63);
    Halo(g,0xc6faff,162,77,57,31,9);
    Wheel(g,111,71,18,22);
    Wheel(g,217,58,15,18);
    g.Restore(state);
}

void Plate(Graphics& g,Part part,int w,int h) {
    const bool hot=part==Part::Focus,feature=part==Part::Feature;
    const bool panel=part==Part::Panel,danger=part==Part::Danger,mode=part==Part::Mode;
    GraphicsPath p;
    Point points[]={{10,1},{w-1,1},{w-1,h-12},{w-11,h-1},{1,h-1},{1,12}};
    p.AddPolygon(points,6);
    int alpha=mode?172:panel?244:223;
    unsigned base=feature?0x164eee:danger?0x722743:part==Part::Utility?0x1c3a7b:0x142d68;
    PaintShape(g,p,hot?Ink(0xf7ff94):Ink(base,alpha),hot?Ink(volt):Ink(feature?0x0d2690:asphalt,alpha+7),
               float(h),Ink(hot?0xf6ffcf:danger?0xfa5861:0x698dfd,hot?255:mode?59:131),1.f);
    auto state=g.Save();
    g.SetClip(&p,CombineModeIntersect);
    if(feature||hot||part==Part::Utility) {
        Flag(g,w-38.f,-7,8,8,6,hot?0x4f7040:0xcfefff,hot?72:42);
    } else if(!panel) {
        for(int i=0;i<3;++i) {
            float x=w-7.f-5*i;
            Polygon(g,Ink(0x6ebaff,mode?42:87),{{x,2},{x+3,2},{x-2,8},{x-5,8}});
        }
    }
    g.Restore(state);
    unsigned trim=hot?0x132975:danger?0xff6e54:feature?volt:0x6598ff;
    if(!panel) {
        Polygon(g,Ink(trim),{{1,12},{10,1},{14,1},{1,17}});
        Line(g,Ink(trim,193),1.1f,w-11.f,h-2.f,w-1.f,h-13.f);
    }
    Line(g,Ink(trim,181),1.2f,2,h-2.f,hot?93.f:26.f,h-2.f);
}
} // namespace

void Panorama(Graphics& g) {
    Wash(g,Ink(0x0c1c55),Ink(0x1556ff),0,0,744,98);
    for(int i=0;i<24;++i) {
        float x=i*16.f+366,y=(i*19)%49+7.f;
        Fill(g,Ink(0x16347a,221),x,y,11.f+i%11,62-y);
    }
    Flag(g,584,-27,16,15,6,0xefffff,181);
    for(int i=0;i<32;++i) {
        float x=264.f+i*71%481,y=6.f+i*37%61;
        Line(g,Ink(i%6?sky:volt,i%4?82:210),i%3?.8f:2.8f,x-165,y+5,x+124,y-5);
    }
    Polygon(g,Ink(0x122d71),{{0,77},{744,48},{744,98},{0,98}});
    Polygon(g,Ink(0x061032),{{415,98},{744,57},{744,98}});
    Line(g,Ink(volt),2.4f,305,83,744,50);
    Line(g,Ink(0x80d8ff),1.4f,520,98,744,62);
    Line(g,Ink(volt),.7f,584,96,744,67);
    for(int i=0;i<17;++i) {
        float x=360.f+i*24,y=98.f-std::max(0.f,(x-499)*.17f);
        Polygon(g,Ink(0x5b8dff,135),{{x,y},{x+12,y-3},{x+74,y-8},{x+61,y-6}});
    }
    Racer(g);
    Polygon(g,Ink(volt),{{711,98},{744,60},{744,73},{723,98}});
    Polygon(g,Ink(0xe4fdff),{{729,98},{744,80},{744,84},{732,98}});
}

void Mark(Graphics& g) {
    Flag(g,21,14,14,6,5,0xddeaff,191);
    Polygon(g,Ink(cobalt),{{5,85},{65,16},{92,16},{37,85}});
    Polygon(g,Ink(volt),{{40,85},{98,16},{110,16},{54,85}});
    // Squared letterforms lean into the same vanishing direction as the wing.
    auto state=g.Save();
    g.TranslateTransform(87,14);
    Matrix rake(1,0,-.28f,1,19,0);
    g.MultiplyTransform(&rake);
    GraphicsPath type;
    auto letter=[&](std::initializer_list<PointF> p){type.AddPolygon(p.begin(),int(p.size()));};
    letter({{0,13},{12,0},{75,0},{72,16},{20,16},{19,26},{62,26},{71,34},{71,55},
            {59,68},{0,68},{2,52},{52,52},{52,42},{10,42},{0,32}});
    letter({{80,0},{102,0},{102,26},{109,26},{130,0},{156,0},{125,34},
            {150,68},{123,68},{107,42},{102,42},{102,68},{80,68}});
    for(float x:{157.f,232.f}) {
        letter({{x,0},{x+68,0},{x+68,16},{x+21,16},{x+21,26},{x+61,26},
                {x+61,41},{x+21,41},{x+21,52},{x+68,52},{x+68,68},{x,68}});
    }
    letter({{307,0},{375,0},{375,16},{352,16},{352,68},{330,68},{330,16},{307,16}});
    letter({{377,14},{391,0},{437,0},{450,12},{450,54},{436,68},{390,68},{377,56}});
    letter({{398,21},{403,16},{428,16},{428,46},{423,52},{398,52}});
    Lift(g,type,Ink(0x010929,236),5);
    SolidBrush white(Ink(0xf3f8ff));
    g.FillPath(&white,&type);
    Polygon(g,Ink(volt),{{402,43},{424,20},{424,30},{406,48},{402,48}});
    g.Restore(state);
    Polygon(g,Ink(volt),{{75,88},{460,88},{456,91},{72,91}});
}

bool Finish(Graphics& g,Part part,int w,int h) {
    if(part>=Part::Row&&part<=Part::Panel) {
        Plate(g,part,w,h);
    } else if(part==Part::Rail) {
        Wash(g,Ink(0x061133,250),Ink(0x071853,0),0,0,float(w),float(h),true);
        Halo(g,0x153bd4,180,48,94,127,152);
        Flag(g,0,0,11,12,8,0x4672ff,68);
        for(int i=0;i<16;++i) {
            float y=80.f+i*21;
            Polygon(g,Ink(i%5?cobalt:volt,i%5?61:90),{{0,y},{23,y-66},{25,y-66},{0,y+12}});
        }
        Polygon(g,Ink(volt,211),{{1,306},{1,374},{3,368},{3,301}});
    } else if(part==Part::Inlay) {
        Flag(g,31,36,13,13,5,0x698aff,71);
        Polygon(g,Ink(volt,159),{{198,68},{241,67},{233,73},{188,74}});
        Polygon(g,Ink(0x4376ff,195),{{178,69},{192,68},{184,74},{170,74}});
    } else if(part==Part::Beam) {
        for(int i=0;i<3;++i) {
            float x=36.f+i*17;
            Polygon(g,Ink(0xffffff,201-i*38),{{x,0},{x+13,0},{x-11,30},{x-24,30}});
        }
    } else if(part==Part::Particle) {
        Halo(g,0x51d7ff,218,32,32,32,24);
        Halo(g,0xedfdff,255,32,32,20,11);
        Polygon(g,Ink(0xf8ffff),{{0,32},{32,30},{64,32},{32,34}});
    } else if(part==Part::Cursor) {
        Polygon(g,Ink(asphalt),{{0,0},{17,12},{10,14},{6,22}});
        Polygon(g,Ink(volt),{{1,1},{14,11},{8,13},{6,17}});
        Polygon(g,Ink(cobalt),{{4,5},{11,11},{8,12}});
    } else return false;
    return true;
}

void Animate(const skmain::Motion& m) {
    if(m.layer==Part::Focus) {
        float f=1-(1-m.shine)*(1-m.shine);
        m.Stamp(Part::Beam,281*f-79,2,87,32,1-m.shine*m.shine);
    } else if(m.layer==Part::Horizon) {
        for(int i=0;i<5;++i) {
            float k=m.phase(650+i*102);
            float x=i%2?754-k*99:510-237*k;
            m.Stamp(Part::Particle,x,5+i*20+k*5,48+i*13.f,4+float(i%3),2.6f*k*(1-k));
        }
        float angle=6.283185f*m.phase(604);
        float c=std::cos(angle),s=std::sin(angle);
        m.Stamp(Part::Particle,533+11*c,68+14*s,20,8,.8f);
        m.Stamp(Part::Particle,641-9*s,56+12*c,16,6,.72f);
        float lamp=.58f+.28f*std::sin(6.283185f*m.phase(3300));
        m.Stamp(Part::Particle,433,48,151,20,lamp);
        m.Stamp(Part::Particle,408,52,70,11,lamp*.72f);
    } else {
        for(int i=0;i<3;++i) {
            float k=m.phase(980+i*150);
            m.Stamp(Part::Beam,6-k*13,398*k-12,10,23,1.6f*k*(1-k));
        }
    }
}
} // namespace skmainart::rush
