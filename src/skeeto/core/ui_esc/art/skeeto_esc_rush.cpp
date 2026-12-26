#include "ui_esc/art/skeeto_esc_paint.h"

namespace skesc::art {
namespace {
using namespace ink;

// The flag follows the airflow: shared wave samples keep adjacent squares
// registered along the bends. Only baked on an atlas change.
void Flag(Graphics& g) {
    for(int col=-1;col<14;++col) {
        const float x=col*46.f, u=x+46.f;
        auto wave=[](float p){return 980-.18f*p+23*std::sin(.015f*p);};
        for(int row=-1;row<=5;++row) {
            const float y=wave(x)+row*38, v=wave(u)+row*38;
            const float a=x-15*row, b=u-15*row;
            const bool bright=(row+col)%2==0;
            const int glow=int(96+55*std::cos(col*.63f+1.2f));
            Facet(g,bright?Color(BYTE(glow),50,115,255):Color(177,6,13,41),
                  {{a,y},{b,v},{b-15,v+38},{a-15,y+38}});
            if(bright) Stroke(g,0x5b94c7ff,1.3f,{{a,y+1},{b,v+1}});
        }
    }
}

void Lane(Graphics& g) {
    LinearGradientBrush night(Point(0,0),Point(565,0),0xfe060b1f,0x000b205a);
    Ramp(night,{{0,0xef04113d},{.19f,0xea080f29},{.5f,0xd008112d},
                {.69f,0xc3123082},{.84f,0x5c063dc0},{1,0x00043195}});
    g.FillRectangle(&night,0,0,565,1080);
    Facet(g,0x9e004aff,{{0,0},{358,0},{79,341},{0,387}});
    Facet(g,0xc4152a99,{{0,0},{161,0},{0,197}});
    Facet(g,0xe6d4ff2b,{{0,0},{23,0},{0,186}});
    Facet(g,0x982441ec,{{0,891},{458,353},{567,313},{0,989}});
    Facet(g,0xa4165afa,{{0,912},{380,506},{534,448},{0,1038}});
    for(int i=0;i<26;++i) {
        const float y=155.f+std::fmod(i*87.f,762.f),x=112.f+std::fmod(i*27.f,330.f);
        Stroke(g,Color(BYTE(38+7*(i%7)),94,154,255),1.6f,{{x-96,y+116},{x+68,y-84}});
    }
    for(int i=0;i<16;++i) {
        const float y=152.f+i*41;
        const auto tint=i>=12?0xc5d8ff2d:0xc93782ff;
        Facet(g,tint,{{2,y+12},{16,y},{16,y+23},{2,y+35}});
    }
    // Gills and the contrasting return at the tip of the sidepod.
    Facet(g,0x880026b4,{{365,670},{478,357},{550,246},{536,522},{380,864}});
    for(int i=0;i<7;++i) {
        const float x=375.f+i*13,y=656.f-i*34;
        Facet(g,i==6?0xf6d3ff31:0xbe2085ff,{{x,y},{x+61,y-37},{x+54,y-19},{x-7,y+18}});
    }
    Facet(g,0xfa2756ff,{{0,989},{320,920},{527,743},{570,932},{0,1129}});
    Flag(g);
    Facet(g,0xefa9f21e,{{0,1074},{224,1047},{409,1018},{248,1057},{153,1080},{0,1080}});
    Facet(g,0xffe8ff52,{{0,1057},{373,1025},{129,1065},{0,1078}});
    Facet(g,0xff2587ff,{{378,970},{453,815},{541,734},{539,819}});
    Facet(g,0xffcaff29,{{381,940},{455,801},{527,742},{468,816}});
    Stroke(g,0xfff1ffab,2,{{397,902},{452,799},{520,744}});
}

void Chassis(Graphics& g,Part part) {
    const bool hot=part==Part::Hover, danger=part==Part::Danger;
    const bool banner=part==Part::Mission, info=part==Part::Info;
    const float w=banner?float(Scene::bannerWidth):340.f,h=part==Part::Slider?72.f:56.f;
    const float lean=info?8.f:14.f;
    PointF plate[]={{1,h-2},{lean+1,2},{w-1,2},{w-1-lean,h-2}};
    LinearGradientBrush base(PointF(0,0),PointF(w,0),0xff1749ee,0xff060a1c);
    if(hot) Ramp(base,{{0,0xffe9ff78},{.64f,0xffd1ff27},{1,0xffadf41e}});
    else if(danger) Ramp(base,{{0,0xed60213e},{.32f,0xe93c1736},{1,0xd70e1022}});
    else if(info) Ramp(base,{{0,0xe51b3383},{.4f,0xbe07143d},{1,0xa7050d29}});
    else Ramp(base,{{0,0xfb164cd1},{.17f,0xf218338a},{.42f,0xe512204e},
                    {.82f,0xe70a1131},{1,0xf5102778}});
    g.FillPolygon(&base,plate,_countof(plate));
    const auto edge=hot?0xff1e41cc:danger?0xffff6651:0xff388aff;
    const auto rim=hot?0xffefff8f:danger?0xe0fc394d:0xd14e7eff;
    Stroke(g,rim,1.5f,{{lean+1,2},{w-1,2}});
    if (hot||banner) {
        Facet(g,hot?0x45fbffbd:0x401978ff,{{62,2},{w-65,2},{w-135,12},{39,6}});
        Facet(g,hot?0x575eb500:0x5c0c4df6,{{55,h-2},{w-147,h-14},{w-79,h-2}});
        for(int i=0;i<6;++i) {
            const float x=w-23-i*9.f;
            for(int j=0;j<5;++j) {
                const float y=3+j*10.f,u=x-2.6f*j;
                if((i+j)%2==0) Facet(g,hot?0x388cb712:0x383c81ff,
                    {{u,y},{u+9,y},{u+6.4f,y+10},{u-2.6f,y+10}});
            }
        }
    }
    if(!info) {
        Facet(g,edge,{{0,h-1},{lean,1},{lean+7,1},{7,h-1}});
        Stroke(g,hot?0xff08163a:0xffe5ff50,2,{{lean+4,4},{lean-1,22}});
        Facet(g,hot?0xff101832:danger?0xffed546a:0xff396cfa,
              {{w-11,2},{w-1,2},{w-5,18},{w-12,25},{w-15,25}});
    }
    Facet(g,edge,{{w-12,h-2},{w-4,h-11},{w-6,h-2}});
    Stroke(g,rim,1.7f,{{8,h-2},{hot||banner?w-18:81,h-2}});
}

void Badge(Graphics& g) {
    Facet(g,0xff124bfb,{{19,3},{43,3},{24,41},{0,41}});
    for(int i=0;i<4;++i) for(int j=0;j<4;++j) {
        const float x=19.f+6*i-4.75f*j,y=3.f+j*9.5f;
        if ((i+j)%2==0) Facet(g,0xffe4ff38,{{x,y},{x+6,y},{x+1.25f,y+9.5f},{x-4.75f,y+9.5f}});
    }
    Facet(g,0xffffffff,{{4,3},{14,3},{10,11},{0,11}});
    Facet(g,0xff4d95ff,{{7,16},{2,16},{0,20},{5,20}});
}

void Spoiler(Graphics& g) {
    Facet(g,0xf41230ae,{{0,29},{10,16},{178,0},{163,47},{47,41}});
    Facet(g,0xff1660ff,{{11,16},{174,0},{121,14},{0,30}});
    for(int row=0;row<3;++row) for(int col=0;col<7;++col) {
        const float x=87.f+13*col-row*5,y=8.f-col+row*13;
        if((row+col)%2==0) Facet(g,0xffedffff,{{x,y},{x+13,y-1},{x+8,y+11},{x-5,y+12}});
    }
    Facet(g,0xffddff36,{{0,29},{103,19},{63,28},{5,32}});
    Facet(g,0xff0b195e,{{7,32},{120,36},{156,48},{48,46}});
    Facet(g,0xfb2b76ff,{{14,33},{76,34},{97,40},{45,42}});
}

void Lamp(Graphics& g,float x,float y,Color fill,Color rim) {
    Facet(g,fill,{{x,y},{x+37,y-22},{x+32,y-6},{x-2,y+14}});
    Stroke(g,rim,1.3f,{{x,y+1},{x+33,y-18}});
}

void Gills(Graphics& g) {
    for(int i=0;i<6;++i) {
        const float x=2.f+i*7,y=152.f-i*24;
        const auto blue=i%2==0?0xfa1d52fc:0xd84298ff;
        Lamp(g,x,y,blue,0xb897d9ff);
    }
}
} // namespace

void Rush(Gdiplus::Graphics& g,Part part) {
    using namespace ink;
    switch(part) {
    case Part::Row: case Part::Hover: case Part::Danger: case Part::Slider:
    case Part::Info: case Part::Mission: Chassis(g,part); break;
    case Part::Shade: Lane(g); break;
    case Part::Emblem: Badge(g); break;
    case Part::Wing: Spoiler(g); break;
    case Part::Motif: Gills(g); break;
    case Part::Spark:
        Facet(g,0x66aaff22,{{4,27},{46,2},{40,23},{1,46}});
        Lamp(g,6,28,0xffd9ff24,0xfff7ffcb);
        break;
    case Part::Thumb:
        Facet(g,0xff061034,{{0,21},{6,1},{20,1},{14,21}});
        Facet(g,0xffd7ff2a,{{3,20},{8,2},{17,2},{12,20}});
        Facet(g,0xfff5ffb1,{{8,2},{17,2},{15,7},{7,7}});
        break;
    case Part::Fill: case Part::Track: {
        const bool filled=part==Part::Fill;
        const auto color=filled?0xffdaff41:0x914076ff;
        for(int i=0;i<19;++i) {
            const float x=i*16.f;
            Facet(g,color,{{x,10},{x+2,3},{x+16,3},{x+14,10}});
        }
        break;
    }
    case Part::Glint:
        for(int i=0;i<5;++i) {
            const float x=i*21.f;
            Facet(g,0xb2fbffc4,{{x,29},{x+12,2},{x+24,2},{x+12,29}});
        }
        break;
    case Part::Count: break;
    }
}

void RushScene(const Scene& s) {
    const float cycle=s.moving?std::fmod(s.seconds,2.5f):0.f;
    const int slide=int(66*(1-s.open));
    for (bool right:{false,true}) {
        if(s.resume) s.place(Part::Wing,right?1095+slide:645-slide,970,180,48,255,right);
        s.place(Part::Motif,right?1448:392,610,80,172,235,right);
        // Keep the timing strip illuminated at rest. On throttle each pair of
        // lamps lights faster than the last, followed by a short hold.
        for(int i=0;i<6;++i) {
            const float time=cycle-(.26f-.018f*i)*i;
            if (s.moving&&(time<0||time>.6f)) continue;
            const int alpha=s.moving?int(255*std::min(1.f,(.6f-time)*3)):i<3?245:0;
            if(!alpha) continue;
            const int x=388+i*7;
            s.place(Part::Spark,right?1920-x-48:x,734-i*24,48,48,alpha,right);
        }
    }
}
} // namespace skesc::art
