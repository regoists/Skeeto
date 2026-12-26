#include "ui_main/art/skeeto_mainui_illustration.h"

namespace skmainart::regalia {
using namespace illustration;

namespace {
constexpr unsigned bronze=0xb8783c, gold=0xf3bf6c, pearl=0xffefba, night=0x061d20;

void Star(Graphics& g,float x,float y,float r,Color c) {
    const float a=r*.14f,b=r*.68f;
    Polygon(g,c,{{x,y-r},{x+a,y-a},{x+b,y},{x+a,y+a},{x,y+r},{x-a,y+a},{x-b,y},{x-a,y-a}});
}

// A brass filigree fan. Each oculus is independently oriented on the
// corresponding quill. The crest uses only the inner set of feathers.
void Fan(Graphics& g,float x,float y,float radius,int count,int alpha) {
    auto state=g.Save();
    g.TranslateTransform(x,y);
    g.ScaleTransform(radius/100,radius/100);
    const float step=158.f/count;
    for(int i=0;i<count;++i) {
        auto saved=g.Save();
        g.RotateTransform(-79+step*(i+.5f));
        const float side=135.f/count;
        GraphicsPath plume;
        plume.AddBezier(0.f,0.f,-side*.45f,-57.f,-side*1.52f,-90.f,0.f,-100.f);
        plume.AddBezier(0.f,-100.f,side*1.52f,-90.f,side*.45f,-57.f,0.f,0.f);
        plume.CloseFigure();
        LinearGradientBrush body(Point(0,-100),Point(0,0),Ink(i%2?0x217d71:0x0c5a5a,alpha),Ink(0x02171d,alpha));
        g.FillPath(&body,&plume);
        Pen edge(Ink(gold,alpha*4/5),1.05f);
        g.DrawPath(&edge,&plume);
        Line(g,Ink(pearl,alpha*3/4),.75f,0,0,0,-72);
        if(count>10) {
            for(int n=0;n<6;++n)for(int sign:{-1,1}) {
                float yy=-29.f-6*n;
                Line(g,Ink(0x81cbb0,alpha/2),.65f,0,yy,sign*(2+n*.65f),yy-8);
            }
            SolidBrush rim(Ink(i%2?gold:pearl,alpha));
            SolidBrush ink(Ink(0x082435,alpha));
            g.FillEllipse(&rim,-side*.65f,-92.f,side*1.3f,21.f);
            g.FillEllipse(&ink,-side*.52f,-90.f,side*1.04f,16.f);
            Dot(g,Ink(0x2ab89b,alpha),0,-82,side*.44f);
            Dot(g,Ink(0x083456,alpha),0,-83,side*.32f);
            Dot(g,Ink(pearl,alpha),-1,-84,1);
        } else {
            Polygon(g,Ink(pearl,alpha),{{-6,-79},{0,-94},{6,-79},{0,-63}});
            Polygon(g,Ink(0x12625e,alpha),{{-4,-79},{0,-88},{4,-79},{0,-70}});
        }
        g.Restore(saved);
    }
    g.Restore(state);
}

void Peacock(Graphics& g) {
    Fan(g,624,118,116,19,243);
    Ring(g,Ink(gold,188),.8f,624,118,70);
    Ring(g,Ink(pearl,160),1.2f,624,118,64);
    Halo(g,0xd3bc69,171,604,57,45,45);
    Dot(g,Ink(0xfee1a0),604,49,24);
    Ring(g,Ink(pearl),1,604,49,27);
    // Crown, neck, and an elongated wing which continues out of the frame.
    for(int i=-2;i<=2;++i) {
        float x=613.f+i*4,y=14.f+i*i*.9f;
        Line(g,Ink(pearl),1.1f,604,37,x,y);
        Dot(g,Ink(gold),x,y,2);
        Dot(g,Ink(0x0d3635),x,y,1.2f);
    }
    GraphicsPath swan;
    swan.AddBezier(588,36,593,28,607,27,612,36);
    swan.AddBezier(612,36,620,50,597,64,618,68);
    swan.AddBezier(618,68,645,67,668,81,688,103);
    swan.AddLine(688,103,592,103);
    swan.AddBezier(592,103,561,77,618,47,589,44);
    swan.CloseFigure();
    PaintShape(g,swan,Ink(0x12606d),Ink(0x0b273c),108,Ink(0xffdb91),1.4f);
    Polygon(g,Ink(0xeea451),{{590,36},{578,43},{591,42}});
    Polygon(g,Ink(0xffedb4),{{578,43},{590,37},{590,39}});
    Polygon(g,Ink(0xfff0cf),{{588,38},{599,33},{609,34},{604,39},{599,42},{595,41}});
    Polygon(g,Ink(0x05151c),{{590,38},{599,36},{605,36},{599,40},{594,40}});
    Dot(g,Ink(0x091221),598,38,2.7f);
    Dot(g,Ink(0xfff7d9),597,37,1);
    Pen neck(Ink(0x5ee8ba,202),1.9f);
    g.DrawBezier(&neck,608,40,612,56,576,77,602,97);
    Pen inner(Ink(0x86d3c1,143),.9f);
    g.DrawBezier(&inner,610,41,609,58,590,72,610,96);
    for(int i=0;i<3;++i) {
        auto saved=g.Save();
        g.TranslateTransform(613.f-i*3,69.f+i*8);
        g.RotateTransform(6.f+i*4);
        GraphicsPath wing;
        wing.AddBezier(0,0,30,-12,73,26,92,30);
        wing.AddBezier(92,30,57,31,16,29,0,0);
        PaintShape(g,wing,Ink(i?0x198776:0x26998d),Ink(0x0a373b),20,Ink(gold),1);
        Pen rib(Ink(pearl,172),.7f);
        g.DrawBezier(&rib,5,1,31,8,41,23,85,29);
        g.Restore(saved);
    }
}

void Tower(Graphics& g,float x,float ground,float w,float h) {
    const float y=ground-h;
    Fill(g,Ink(0x082f31),x-w*.5f,y+8,w,h);
    Fill(g,Ink(0x0e4140),x-w*.32f,y+3,w*.64f,h);
    Fill(g,Ink(0x15504c),x-w*.18f,y,w*.36f,h);
    Line(g,Ink(gold,170),.85f,x,y+6,x,y-11);
    Dot(g,Ink(pearl),x,y-11,1);
    for(int s:{-1,1}) {
        float dx=x+s*.32f*w;
        Line(g,Ink(gold,173),.8f,dx,y+4,dx,ground);
        for(float y0=y+9;y0<ground;y0+=5)
            Fill(g,Ink(pearl,122),x+s*2.f-1,y0,1,2);
    }
    Line(g,Ink(gold),.7f,x-w*.32f,y+3,x+w*.32f,y+3);
}

void Plate(Graphics& g,Part part,int w,int h) {
    const bool hot=part==Part::Focus,feature=part==Part::Feature,mode=part==Part::Mode;
    const bool panel=part==Part::Panel,danger=part==Part::Danger;
    GraphicsPath p;
    Point cut[]={{9,1},{w-9,1},{w-9,4},{w-5,4},{w-5,8},{w-1,8},
        {w-1,h-8},{w-5,h-8},{w-5,h-4},{w-9,h-4},{w-9,h-1},{9,h-1},
        {9,h-4},{5,h-4},{5,h-8},{1,h-8},{1,8},{5,8},{5,4},{9,4}};
    p.AddPolygon(cut,int(_countof(cut)));
    unsigned accent=hot?0x744319:danger?0xe98d6b:gold;
    int edgeAlpha=mode?68:feature||panel?195:122;
    if(hot) {
        LinearGradientBrush enamel(Point(0,0),Point(0,h),Ink(pearl),Ink(gold));
        Color colors[]={Ink(0xfff6d0),Ink(0xffde93),Ink(0xeeb867),Ink(0xffebae)};
        REAL stops[]={0,.22f,.86f,1};
        enamel.SetInterpolationColors(colors,stops,4);
        g.FillPath(&enamel,&p);
        Pen wire(Ink(pearl),1.35f);
        g.DrawPath(&wire,&p);
    } else {
        auto shade=feature?0x125455:danger?0x512d2a:part==Part::Utility?0x19413f:0x0e3737;
        PaintShape(g,p,Ink(shade,mode?153:225),Ink(danger?0x2a1d20:night,mode?183:236),
                   float(h),Ink(accent,edgeAlpha),.8f);
    }
    for(int side:{0,1}) {
        auto saved=g.Save();
        if(side) {g.TranslateTransform(float(w),float(h));g.RotateTransform(180);}
        Line(g,Ink(accent,edgeAlpha),.85f,12,3,feature?55.f:28.f,3);
        Line(g,Ink(accent,edgeAlpha),.9f,9,5,5,9);
        if(!panel) {
            float y=h*.5f;
            Polygon(g,Ink(accent,mode?134:224),{{5,y-4},{7,y},{5,y+4},{3,y}});
        }
        g.Restore(saved);
    }
}
} // namespace

void Panorama(Graphics& g) {
    Wash(g,Ink(0x061f2a),Ink(0x18605a),0,0,744,98);
    Halo(g,0xe4ae57,187,457,80,148,104);
    for(int i=-9;i<12;++i) {
        float x=459+i*20.f;
        Polygon(g,Ink(gold,22),{{457,77},{x,0},{x+9,0}});
        Line(g,Ink(gold,64),.7f,456,75,x,0);
    }
    Dot(g,Ink(0xf8c77a),457,70,33);
    Ring(g,Ink(pearl,188),1.2f,457,70,36);
    Ring(g,Ink(gold,130),.8f,457,70,40);
    for(int i=0;i<29;++i) {
        float x=333.f+14*i,y=55.f+(i*7%23);
        Fill(g,Ink(0x185057,199),x,y,14,48);
        for(int j=0;j<5;++j)Fill(g,Ink(gold,115),x+2*j,y+3+(j*17+i)%12,1,2);
    }
    Tower(g,383,98,31,62);
    Tower(g,418,98,27,48);
    Tower(g,493,98,35,70);
    Tower(g,514,98,22,48);
    Tower(g,704,98,28,54);
    for(int i=0;i<22;++i) {
        float x=i*36.f;
        Line(g,Ink(gold,124),.7f,x,93,x+17,81);
        Line(g,Ink(gold,124),.7f,x+17,81,x+36,93);
    }
    for(int i=0;i<33;++i)Star(g,359.f+(i*83)%376,5.f+i*23%41,i%5?1.f:2.8f,Ink(pearl,181));
    Peacock(g);
    Line(g,Ink(gold,191),1.1f,0,2,744,2);
    Line(g,Ink(gold,155),1.1f,0,96,744,96);
}

void Mark(Graphics& g) {
    // Engraved fan seal and a hand-lettered high-contrast geometric alphabet.
    Halo(g,0x2d9b7b,128,48,47,47,47);
    Fan(g,49,69,56,7,255);
    Polygon(g,Ink(gold),{{36,64},{49,71},{62,64},{49,90}});
    Polygon(g,Ink(0x062d2e),{{42,71},{49,75},{56,71},{49,85}});
    Star(g,49,66,12,Ink(pearl));
    Line(g,Ink(gold),2,5,72,38,72);
    Line(g,Ink(gold),2,60,72,93,72);
    GraphicsPath letters(FillModeWinding);
    auto glyph=[&](std::initializer_list<PointF> shape){letters.AddPolygon(shape.begin(),int(shape.size()));};
    letters.AddBezier(167,32,158,14,129,10,125,28);
    letters.AddBezier(125,28,121,44,177,35,173,62);
    letters.AddBezier(173,62,170,84,138,87,116,75);
    letters.AddLine(116,75,116,61);
    letters.AddBezier(116,61,125,84,160,84,160,65);
    letters.AddBezier(160,65,160,49,107,58,113,31);
    letters.AddBezier(113,31,117,9,148,9,167,18);
    letters.CloseFigure();
    glyph({{185,15},{211,15},{205,20},{205,76},{211,81},{185,81},{191,76},{191,20}});
    glyph({{203,52},{235,20},{232,15},{254,15},{241,23},{220,42},{251,79},{256,81},
           {233,81},{234,77},{210,49},{203,56}});
    for(float x:{267.f,335.f}) {
        glyph({{x,15},{x+53,15},{x+53,29},{x+45,20},{x+18,20},{x+18,45},
               {x+38,45},{x+44,40},{x+44,55},{x+38,50},{x+18,50},{x+18,76},
               {x+46,76},{x+54,66},{x+54,81},{x,81},{x+5,76},{x+5,20}});
    }
    glyph({{401,15},{463,15},{463,31},{454,20},{439,20},{439,76},{446,81},
           {418,81},{425,76},{425,20},{410,20},{401,31}});
    // Separate the O's counter from the overlapping serif paths.
    GraphicsPath bowl;
    bowl.AddEllipse(474,13,72,70);
    bowl.AddEllipse(488,17,44,62);
    LinearGradientBrush metal(Point(0,12),Point(0,84),Ink(pearl),Ink(gold));
    Color colors[]={Ink(0xfff8de),Ink(0xffdb87),Ink(0xe8ae58),Ink(0xffedac)};
    REAL stops[]={0,.46f,.55f,1};
    metal.SetInterpolationColors(colors,stops,4);
    for(auto* path:{&letters,&bowl}) {
        Lift(g,*path,Ink(0x051a20,200),5);
        g.FillPath(&metal,path);
        Pen bright(Ink(pearl,213),.9f);
        g.DrawPath(&bright,path);
    }
    Star(g,510,48,13,Ink(pearl));
}

bool Finish(Graphics& g,Part part,int w,int h) {
    if(part>=Part::Row&&part<=Part::Panel) {
        Plate(g,part,w,h);
    } else if(part==Part::Rail) {
        Wash(g,Ink(0x051a1d,249),Ink(0x02191d,0),0,0,float(w),float(h),true);
        Halo(g,0x14564d,185,43,73,114,168);
        for(int j=0;j<2;++j)for(int i=0;i<5;++i) {
            float y=368.f-i*23.f;
            float x=j*23.f-6;
            Ring(g,Ink(gold,31),.5f,x,y,31);
            Ring(g,Ink(gold,18),.45f,x,y,28);
        }
        for(float x:{3.f,5.f})Line(g,Ink(gold,72),.6f,x,0,x,388);
        for(int i=0;i<7;++i)Star(g,4,52+i*55.f,3,Ink(pearl,147));
        Fan(g,42,92,69,9,49);
    } else if(part==Part::Inlay) {
        for(float x:{0.f,77.f,154.f}) {
            Fan(g,x,92,53,7,78);
            Ring(g,Ink(gold,86),.85f,x,92,56);
            Ring(g,Ink(gold,111),.6f,x,92,62);
            Star(g,x,33,5,Ink(pearl,161));
        }
    } else if(part==Part::Particle) {
        Halo(g,0xffcf76,181,32,32,31,31);
        Star(g,32,32,32,Ink(0xfff4c7));
        Dot(g,Ink(0xffffff),32,32,3.8f);
    } else if(part==Part::Cursor) {
        Polygon(g,Ink(0x092027),{{0,0},{17,14},{10,15},{5,22}});
        Polygon(g,Ink(gold),{{1,1},{15,13},{9,13},{5,19}});
        Polygon(g,Ink(pearl),{{1,1},{9,13},{15,13}});
    } else return false;
    return true;
}

void Animate(const skmain::Motion& m) {
    if(m.layer==Part::Focus) {
        float t=m.shine;
        m.Stamp(Part::Beam,245*t-74,3,86,30,3*t*(1-t));
        m.Stamp(Part::Particle,226*t-8,0,24,16,4*t*(1-t));
    } else if(m.layer==Part::Horizon) {
        // The gold-leaf engraving catches points of light on the crest in turn.
        const PointF glints[]={{418,39},{493,17},{576,25},{604,11},{648,17},{684,35},{705,33}};
        for(int i=0;i<int(_countof(glints));++i) {
            float u=m.phase(4550)*7-i;
            if(u<=0||u>=1)continue;
            float k=4*u*(1-u),r=15*k;
            m.Stamp(Part::Particle,glints[i].X-r,glints[i].Y-r,r*2,r*2,k);
        }
        float t=m.phase(3870);
        m.Stamp(Part::Particle,407+t*238,85,28,19,2.8f*t*(1-t));
    } else {
        for(int i=0;i<4;++i) {
            float f=m.phase(4100+i*390),y=382-362*f;
            m.Stamp(Part::Particle,1.5f+i%2*2,y,5,7,.8f*4*f*(1-f));
        }
    }
}
} // namespace skmainart::regalia
