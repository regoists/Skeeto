#include "panels/art/skeeto_panel_illustration.h"

namespace panel_art {
namespace tsuki {
using namespace Gdiplus;
constexpr unsigned ink = 0x241934, gold = 0xf9cc85, pearl = 0xfff7df, vermilion = 0xed465b;

// Two joined strokes form a tapered shape. The return stroke controls its weight.
void Brushstroke(Graphics& g, unsigned rgb, Point a, Point b, Point c, Point d, Point e, Point f) {
    GraphicsPath path;
    path.AddBezier(a,b,c,d);
    path.AddBezier(d,e,f,a);
    SolidBrush tint(Pigment(rgb));
    g.FillPath(&tint,&path);
}

void Moonrise(Graphics& g) {
    Penwork p{g};
    LinearGradientBrush dusk(Point(0,-5),Point(0,147),Pigment(0x342349,124),Pigment(0x85547d,217));
    g.FillRectangle(&dusk,0,0,641,145);
    // Elongated ribbons of cloud cross a halo of moonlight.
    for (int i=0;i<4;++i) {
        p.curve({-25,33+i*8},{100,6+i*4},{164,86+i*9},{291,47+i*3},1.f,gold,70);
        p.curve({291,47+i*3},{398,14-i*3},{349,127+i*4},{522,80+i*7},1.f,gold,70);
    }
    p.disc(391,71,72,0xffb374,21);
    p.ring(391,71,66,1.1f,gold,128);
    p.disc(391,71,61,gold,65);
    LinearGradientBrush moon(Point(0,10),Point(0,135),Pigment(0xffecaf),Pigment(0xe78b63));
    g.FillEllipse(&moon,333,13,116,116);
    p.arc(391,71,58,113.f,161.f,1.8f,0xffefbd);
    p.arc(391,71,54,305.f,85.f,1.f,pearl,131);
    for (Point m : {Point(364,30),Point(356,39),Point(399,89),Point(419,90),Point(370,100),
                    Point(401,93),Point(385,105),Point(391,106),Point(357,82),Point(384,26)}) {
        p.disc(m.X,m.Y,3,0xffe6ac,69);
        p.disc(m.X+5,m.Y-3,1,0xffefbe,150);
    }
    p.curve({264,87},{299,88},{318,84},{367,84},2.f,0xfed897,183);
    p.ray(315,90,376,90,1.15f,0xffde9f);
    p.ray(324,95,345,95,1.4f,0xffde9f);
    p.ray(411,103,487,103,1.45f,0xfddc91);
    p.ray(430,107,460,107,1.1f,0xfddc91);

    // Floating ink washes with a pair of gold lines just above the nearest ridge.
    p.wash({0,84},{0,144},0x5f406a,0x453152,{{-3,105},{81,80},{126,97},{158,94},{168,101},
           {203,85},{229,92},{255,80},{276,93},{287,88},{309,101},{339,102},{368,114},{422,114},
           {476,99},{497,106},{526,80},{549,94},{572,82},{641,100},{641,147},{-3,146}},200);
    p.wash({0,94},{0,146},0x3c2951,ink,{{-3,96},{126,105},{138,97},{150,99},{194,112},{212,106},
           {245,122},{287,113},{302,118},{326,109},{361,125},{429,124},{458,111},{475,113},{496,107},
           {539,118},{580,85},{645,120},{645,146},{-3,146}},240);
    for (int i : {0,5}) {
        p.curve({28,148},{278,48+i},{332,188+i},{505,104+i},1.4f,gold,139);
        p.curve({505,104+i},{591,66+i},{593,136+i},{659,112+i},1.2f,gold,139);
    }
    p.curve({244,143},{366,104},{435,151},{598,139},1.f,0xffdda8,121);
    for (Point m : {Point(192,44),Point(268,73),Point(310,25),Point(256,94),Point(295,118),
                    Point(358,130),Point(439,115),Point(497,99),Point(540,56),Point(552,84),Point(626,119)}) {
        p.star(m.X,m.Y,3,gold);
        p.disc(m.X-5,m.Y+3,1,gold,185);
        p.disc(m.X+6,m.Y-4,1,gold,167);
    }
}

// The far wing folds away into shadow, the lower edge silhouetted against the moon.
void FarWing(Graphics& g) {
    Brushstroke(g,0x4d3656,{435,83},{400,55},{425,10},{357,5},{414,32},{353,38});
    Brushstroke(g,ink,{413,62},{377,43},{367,29},{348,15},{372,19},{397,35});
    Brushstroke(g,ink,{395,52},{377,37},{359,31},{346,23},{355,42},{382,44});
    Brushstroke(g,ink,{392,53},{367,43},{363,42},{349,35},{358,49},{381,50});
    Brushstroke(g,0xd0b7c0,{426,78},{405,33},{406,20},{362,6},{383,21},{376,41});
    Brushstroke(g,0xd0b7c0,{406,50},{388,32},{365,28},{358,10},{386,17},{394,24});
    Brushstroke(g,0xfbe9db,{411,52},{403,33},{403,17},{365,7},{391,21},{399,32});
    Brushstroke(g,0x96748f,{422,73},{400,54},{395,40},{375,30},{379,50},{393,55});
    Brushstroke(g,0xd6bbc2,{417,69},{407,55},{381,46},{371,35},{376,54},{402,63});
}

void Crane(Graphics& g) {
    Penwork p{g};
    auto saved = g.Save();
    g.TranslateTransform(423.f,63.f);
    g.ScaleTransform(.78f,.94f);
    g.TranslateTransform(-423.f,-63.f);
    FarWing(g);
    g.Restore(saved);
    // Legs trail in two different planes, emerging from under the black tail feathers.
    p.curve({460,77},{490,78},{503,86},{538,87},2.2f,ink);
    p.curve({457,80},{479,84},{503,92},{528,94},1.9f,ink);
    p.poly(ink,{{532,86},{550,87},{539,88},{543,90}});
    p.poly(ink,{{522,93},{540,95},{529,95},{531,97}});
    p.ray(488,80,509,84,.9f,gold,166);
    Brushstroke(g,ink,{428,75},{460,67},{480,77},{507,80},{487,84},{457,88});
    Brushstroke(g,ink,{436,82},{458,70},{476,88},{490,93},{468,94},{447,86});
    Brushstroke(g,0xbc94ac,{434,84},{460,79},{476,82},{496,85},{476,89},{450,88});
    Brushstroke(g,pearl,{395,69},{412,58},{456,64},{488,78},{452,81},{417,97});
    Brushstroke(g,0xe0bdc1,{408,81},{436,84},{451,78},{477,81},{456,88},{424,93});
    Brushstroke(g,0xffeed2,{421,75},{446,76},{449,83},{465,87},{447,91},{431,84});

    // Black neck, slim ivory nape, scarlet crown and long brass bill.
    Brushstroke(g,ink,{338,55},{379,45},{385,73},{420,65},{389,98},{388,58});
    Brushstroke(g,pearl,{338,54},{379,43},{382,68},{415,64},{383,74},{376,48});
    p.curve({342,54},{377,43},{385,69},{411,65},2.3f,pearl);
    Brushstroke(g,pearl,{382,59},{391,65},{397,68},{427,62},{412,76},{399,75});
    p.poly(0xd38b5c,{{292,57},{337,52},{341,57}});
    p.poly(gold,{{292,57},{335,51},{341,54}});
    Brushstroke(g,ink,{333,54},{339,44},{351,49},{360,55},{351,55},{347,65});
    Brushstroke(g,pearl,{337,50},{343,42},{358,47},{370,54},{358,52},{350,52});
    Brushstroke(g,vermilion,{334,52},{338,43},{348,43},{352,49},{345,49},{340,49});
    p.disc(342,53,2,gold);
    p.disc(342,53,1,ink);

    // Swept near wing: black primaries, warm under-feathers and pale overlapping coverts.
    Brushstroke(g,ink,{416,68},{424,36},{487,41},{537,4},{514,35},{486,68});
    Brushstroke(g,ink,{430,61},{483,45},{503,39},{536,19},{522,47},{473,61});
    Brushstroke(g,ink,{435,63},{485,49},{516,44},{532,32},{506,61},{470,62});
    Brushstroke(g,ink,{427,69},{471,63},{509,56},{526,45},{503,67},{469,69});
    Brushstroke(g,ink,{433,69},{461,65},{488,70},{513,59},{496,78},{461,75});
    Brushstroke(g,0xa581a1,{427,67},{450,49},{496,42},{530,14},{499,46},{470,52});
    Brushstroke(g,0xd8b2b6,{431,64},{470,45},{502,41},{519,31},{508,47},{479,48});
    Brushstroke(g,0xe1b9bb,{438,65},{464,48},{495,53},{516,44},{498,57},{476,54});
    Brushstroke(g,0xd5adbb,{426,73},{465,63},{489,66},{505,57},{490,69},{464,65});
    Brushstroke(g,0xd5adbb,{412,73},{432,31},{487,32},{519,10},{483,55},{467,80});
    Brushstroke(g,pearl,{402,71},{426,21},{491,38},{539,2},{506,42},{446,54});
    Brushstroke(g,pearl,{408,68},{435,39},{488,41},{511,26},{493,44},{466,47});
    Brushstroke(g,pearl,{414,66},{441,48},{481,50},{497,40},{474,58},{447,54});
    Brushstroke(g,pearl,{413,69},{432,49},{459,61},{486,49},{472,64},{443,58});
    Brushstroke(g,pearl,{411,69},{436,59},{458,67},{474,60},{457,75},{437,62});
    Brushstroke(g,0xffedd3,{403,71},{428,43},{434,59},{449,56},{430,64},{430,77});
    Brushstroke(g,pearl,{399,68},{419,57},{437,68},{445,66},{440,77},{422,83});
    Brushstroke(g,0xeec1ba,{425,61},{451,42},{474,49},{509,25},{477,51},{450,45});
    Brushstroke(g,0xf3d1be,{410,68},{425,40},{450,44},{470,33},{449,47},{430,39});
    Brushstroke(g,0xeec1ba,{429,62},{444,51},{472,59},{483,51},{474,60},{451,55});
    p.curve({413,54},{445,27},{494,35},{532,7},1.1f,0xffefac);
}

void Raceme(Graphics& g, int x, int y, float scale, float tilt) {
    auto saved = g.Save();
    g.TranslateTransform((float)x,(float)y);
    g.ScaleTransform(scale,scale);
    g.RotateTransform(tilt);
    Penwork p{g};
    p.curve({0,-3},{-11,31},{8,38},{-3,78},1.45f,gold,185);
    for (int i=0;i<9;++i) {
        int h=i*8, w=17-i*2, c=i<3 ? -4 : (i<7 ? 1 : -1);
        int sign=(i+x)%2 ? -1 : 1;
        int l=c-w+sign*2, r=c+w+sign*2;
        Brushstroke(g,i<3 ? 0x664483 : 0xaf6ca7,{c,h},{l,h-3},{l-4,h+4},{l+1,h+11},
                    {c-9,h+5},{c,h+12});
        Brushstroke(g,i<3 ? 0xa06fb2 : 0xe29ac4,{c,h+2},{r,h-7},{r+4,h+5},{r,h+10},
                    {c+10,h+6},{c,h+9});
        Brushstroke(g,i<5 ? 0xcd8bc1 : 0xf6bbcd,{c,h},{c+9*sign,h-5},{c+8*sign,h+7},
                    {c+3*sign,h+12},{c+sign,h+7},{c-sign,h+7});
        p.ray(c,h+2,c+3*sign,h+6,1.3f,pearl,192);
        p.disc(c,h+2,1,pearl);
    }
    Brushstroke(g,0xfdd3d2,{-2,70},{6,74},{1,81},{-4,86},{-5,80},{-9,75});
    g.Restore(saved);
}

void Wisteria(Graphics& g) {
    Brushstroke(g,ink,{458,-2},{539,4},{623,18},{656,48},{624,2},{515,-8});
    Brushstroke(g,ink,{542,11},{589,23},{626,0},{653,-7},{599,-6},{599,14});
    Brushstroke(g,ink,{583,22},{569,24},{561,45},{554,56},{579,48},{583,42});
    Brushstroke(g,ink,{610,22},{633,46},{627,59},{649,82},{623,70},{602,56});
    Raceme(g,553,10,.67f,11.f);
    Raceme(g,576,16,1.08f,8.f);
    Raceme(g,632,22,1.27f,11.f);
    Raceme(g,602,20,.88f,4.f);
    Brushstroke(g,0x493257,{570,17},{567,7},{544,0},{527,2},{535,11},{554,19});
    Brushstroke(g,0x704572,{582,14},{560,12},{549,15},{538,28},{555,29},{573,25});
    Brushstroke(g,0x452845,{606,24},{602,5},{577,9},{561,-3},{570,8},{582,23});
    Brushstroke(g,0x704572,{622,26},{631,27},{639,24},{648,13},{639,10},{625,13});
    Brushstroke(g,ink,{562,10},{545,13},{536,6},{524,-3},{542,-3},{548,7});
    Penwork p{g};
    p.curve({501,-2},{574,15},{603,6},{641,39},1.7f,gold,193);
    p.curve({576,14},{558,16},{553,21},{542,26},.9f,gold,151);
    p.curve({613,23},{601,9},{574,13},{562,-2},1.f,gold,133);
}

void Crest(Graphics& g) {
    Penwork p{g};
    p.disc(49,47,42,0x3d294f);
    p.arc(49,47,42,119.f,220.f,2.2f,gold);
    p.disc(45,43,33,gold);
    p.disc(55,35,31,0x3d294f);
    Brushstroke(g,ink,{13,53},{48,42},{39,76},{85,63},{54,86},{43,56});
    Brushstroke(g,pearl,{18,51},{46,36},{40,69},{87,57},{53,77},{44,52});
    Brushstroke(g,pearl,{47,58},{52,30},{68,42},{88,11},{81,39},{61,55});
    Brushstroke(g,pearl,{51,60},{65,45},{77,43},{85,32},{77,52},{63,52});
    Brushstroke(g,pearl,{48,59},{66,52},{73,55},{79,46},{73,59},{63,62});
    Brushstroke(g,pearl,{45,55},{38,31},{29,36},{22,19},{25,37},{33,45});
    p.poly(ink,{{5,53},{26,47},{35,50}});
    p.disc(25,47,4,vermilion);
    p.star(72,78,10,gold);
}

void Petals(Graphics& g) {
    Brushstroke(g,0xf0a2c5,{42,3},{18,10},{8,25},{17,35},{30,38},{39,26});
    Brushstroke(g,0xffd9d3,{42,3},{31,17},{19,20},{17,35},{12,28},{14,15});
    Brushstroke(g,0xc980c7,{3,15},{4,29},{8,43},{24,45},{22,38},{10,26});
    Brushstroke(g,0xf5bfda,{3,15},{5,29},{10,37},{24,45},{9,45},{2,28});
}
} // namespace tsuki

void Tsuki(Gdiplus::Graphics& g, Motif part) {
    switch (part) {
        case Motif::Banner:
            tsuki::Moonrise(g);
            tsuki::Crane(g);
            tsuki::Wisteria(g);
            break;
        case Motif::Crest: tsuki::Crest(g); break;
        case Motif::Fleck: tsuki::Petals(g); break;
    }
}
} // namespace panel_art
