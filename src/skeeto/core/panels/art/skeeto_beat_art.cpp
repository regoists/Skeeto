#include "panels/art/skeeto_panel_illustration.h"

namespace panel_art {
namespace beat {
using namespace Gdiplus;
constexpr unsigned black = 0x110c1d, acid = 0xe6fe35, white = 0xfffdec, grape = 0x8848ff;

// A fading screen-print patch. Staggered rows give diagonal dots without a rotated clip.
void Screen(Graphics& g, int x, int y, unsigned rgb, float scale) {
    GraphicsPath ink;
    for (int row=0; row<8; ++row) {
        for (int col=0; col<16-row; ++col) {
            float d = (16-row-col)*.35f*scale;
            float u = x + (col*8 + (row%2)*4)*scale;
            float v = y + (row*8 - col*2)*scale;
            ink.AddEllipse(u-d/2, v-d/2, d, d);
        }
    }
    SolidBrush dots(Pigment(rgb,193));
    g.FillPath(&dots,&ink);
}

void Poster(Graphics& g) {
    Penwork p{g};
    Screen(g,96,54,grape,1.45f);
    p.poly(0x5422ac, {{0,115},{334,16},{296,32},{395,-3},{524,-8},{414,57},{595,23},
                     {306,144},{140,152},{205,114},{80,137},{143,94}});
    p.poly(grape, {{105,114},{345,29},{289,57},{397,18},{380,37},{529,-12},{660,0},
                   {645,151},{341,157},{406,116},{316,124},{339,106},{215,145},{316,89},{179,116}});
    p.poly(black, {{231,92},{326,40},{298,64},{402,12},{381,31},{512,-8},{391,65},
                   {296,95},{356,60}});
    p.poly(acid, {{279,92},{359,59},{340,72},{390,57},{302,98},{315,85}});
    p.poly(black, {{510,137},{547,122},{513,131},{639,71},{659,83},{656,153},{479,160}});
    p.poly(acid, {{569,25},{649,-7},{653,34},{619,37},{645,38},{611,45},{585,43},{519,62}});
    p.poly(0xff5f8a, {{499,118},{615,80},{592,98},{651,78},{586,110},{607,97},{521,133}});
    p.ray(86,74,308,10,1.4f,grape);
    p.ray(195,48,279,24,4.f,grape);
    p.ray(143,126,270,85,3.5f,black);
    p.ray(108,125,239,83,1.5f,grape);
    p.ray(197,117,298,79,1.5f,acid);
    p.ray(151,135,207,116,3.5f,acid);
    p.ray(555,127,651,90,1.9f,grape);
    p.ray(584,123,650,99,4.3f,grape);
    Screen(g,238,128,black,1.2f);
    Screen(g,552,12,black,.92f);
    Screen(g,559,127,acid,.82f);

    // Partly torn edge on the top sheet with exposed white backing and ink spatter.
    p.poly(white, {{178,0},{385,0},{368,6},{371,9},{353,11},{347,17},{337,16},{325,19},
                   {319,19},{301,26},{299,24},{269,34},{276,28},{262,29},{269,24},{229,16},{244,9}});
    p.poly(black, {{156,-5},{387,-6},{369,3},{351,6},{350,10},{332,11},{331,15},{313,14},
                   {288,23},{297,18},{260,25},{259,21},{243,25},{229,20},{181,30},{172,14}});
    p.poly(grape, {{41,43},{288,2},{209,19},{225,19},{158,35},{209,20}});
    p.poly(acid, {{304,17},{306,9},{312,12},{328,7},{315,16},{320,17},{313,19},
                  {306,32},{305,20},{291,25}});
    for (Point m : {Point(275,59), Point(328,110), Point(366,21), Point(322,38),
                    Point(403,126), Point(549,19), Point(575,114), Point(565,130)}) {
        p.disc(m.X,m.Y,3,acid);
        p.disc(m.X+3,m.Y-6,1,acid);
        p.disc(m.X-7,m.Y+1,1,white);
    }
    for (int k=0;k<3;++k) {
        int x=218+k*17;
        p.poly(white,{{x,81-k*6},{x+20,55-k*6},{x+30,52-k*6},{x+10,78-k*6}});
    }
}

// The lacquer gets two opposing bands of reflected colour; each cut crosses the same highlight.
void Record(Graphics& g) {
    Penwork p{g};
    p.disc(490,78,69,black);
    p.disc(486,72,69,acid);
    p.disc(486,72,66,black);
    p.ring(486,72,63,1.5f,0x535174);
    for (float a : {19.f,199.f}) {
        SolidBrush broad(Pigment(0x372970));
        SolidBrush shine(Pigment(0x655297));
        g.FillPie(&broad,424,10,124,124,a,43);
        g.FillPie(&shine,424,10,124,124,a+12,13);
        g.FillPie(&shine,424,10,124,124,a+29,4);
    }
    for (int r=27;r<=61;r+=3) {
        p.ring(486,72,r,1.05f,0x7252d2,133);
        p.arc(486,72,r,31.f,15.f,1.f,0xffede2,137);
        p.arc(486,72,r,223.f,11.f,1.f,0xe2c3ff,157);
    }
    for (int r : {35,49,57})
        p.ring(486,72,r,1.5f,black);
    p.arc(486,72,62,278.f,44.f,2.1f,white);
    p.arc(486,72,47,96.f,45.f,1.8f,grape);
    p.arc(486,72,57,148.f,20.f,1.5f,0xe8c0ff);
    p.disc(486,72,25,black);
    p.disc(486,72,22,acid);
    p.arc(486,72,19,144.f,118.f,1.5f,black);
    p.arc(486,72,19,320.f,100.f,1.5f,black);
    p.ray(474,68,484,57,2.3f,black);
    p.ray(474,72,485,61,1.f,black);
    p.ray(488,86,499,75,2.3f,black);
    p.ray(488,82,499,71,1.f,black);
    p.disc(486,72,7,black);
    p.disc(486,72,3,white);
    p.star(450,29,14,white);
    p.star(462,22,4,white);
    p.star(502,118,7,0xc790ff);
}

void Tonearm(Graphics& g) {
    Penwork p{g};
    // Bent chrome tube, joint and cartridge. Keep its silhouette readable at thirty percent.
    auto tube = [&](int dy, float width, unsigned color) {
        p.ray(611,8+dy,565,73+dy,width,color);
        p.ray(565,73+dy,528,89+dy,width,color);
    };
    tube(0,16.f,black);
    tube(0,8.f,0x9892c3);
    tube(-2,3.f,white);
    p.disc(607,13,23,black);
    p.ring(607,13,18,2.5f,white);
    p.disc(607,13,13,grape);
    p.disc(607,13,6,black);
    p.ray(603,16,610,11,1.8f,white);
    p.poly(black,{{505,89},{539,74},{548,93},{512,110}});
    p.poly(white,{{508,89},{536,76},{543,91},{515,103}});
    p.poly(acid,{{508,89},{518,84},{525,99},{515,103}});
    p.poly(0x6f45b0,{{516,98},{541,86},{543,91},{515,103}});
    p.ray(522,91,563,88,4.f,black);
    p.ray(522,89,562,86,2.f,acid);
    p.disc(523,88,3,black);
    p.disc(532,84,2,black);
}

void Bolt(Graphics& g) {
    Penwork p{g};
    p.poly(black, {{373,58},{461,-6},{373,86},{417,72},{346,141},{373,101},{313,121}});
    p.poly(white, {{367,56},{452,-8},{419,43},{389,68},{428,58},{322,141},{365,86},{302,113}});
    p.poly(acid, {{367,56},{450,-8},{412,37},{415,36},{371,75},{422,60},{336,126},
                  {349,106},{380,81},{307,109}});
    p.poly(0xfffeca, {{307,109},{370,54},{352,75},{362,70}});
    p.poly(black, {{377,57},{423,17},{383,55},{392,50},{365,72}});
    p.poly(black, {{312,94},{356,56},{336,81},{342,79},{317,98}});
    p.poly(acid, {{298,101},{355,54},{323,88}});
    p.star(394,106,12,white);
}

void Crest(Graphics& g) {
    Penwork p{g};
    p.disc(52,50,42,grape);
    p.disc(50,47,41,black);
    p.ring(50,47,39,3.f,acid);
    p.arc(50,47,31,200.f,49.f,3.f,grape);
    p.arc(50,47,31,5.f,93.f,3.f,white);
    p.arc(50,47,24,30.f,39.f,2.5f,grape);
    p.disc(50,47,14,acid);
    p.disc(50,47,5,black);
    p.poly(black,{{47,7},{23,53},{40,48},{7,91},{18,61},{0,62}});
    p.poly(acid,{{52,3},{19,54},{38,49},{5,90},{17,59},{1,59}});
    p.star(77,20,14,white);
}

void Shard(Graphics& g) {
    Penwork p{g};
    p.poly(grape,{{16,24},{45,3},{29,26},{44,23},{7,48},{19,30},{4,31}});
    p.poly(acid,{{14,20},{44,0},{24,22},{39,18},{5,45},{14,26},{1,28}});
    p.poly(white,{{3,28},{14,20},{44,0},{12,24}});
}
} // namespace beat

void Beat(Gdiplus::Graphics& g, Motif part) {
    switch (part) {
        case Motif::Banner:
            beat::Poster(g);
            beat::Record(g);
            beat::Tonearm(g);
            beat::Bolt(g);
            break;
        case Motif::Crest: beat::Crest(g); break;
        case Motif::Fleck: beat::Shard(g); break;
    }
}
} // namespace panel_art
