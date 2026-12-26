#include "panels/art/skeeto_panel_illustration.h"

namespace panel_art {
namespace tide {
using namespace Gdiplus;
constexpr unsigned deep = 0x062238, surf = 0x96f7f3, foam = 0xe3ffef, coral = 0xff7051;

// A gull's near wing crosses the body. Mirroring the far wing would read as a checkmark.
void Gull(Graphics& g) {
    GraphicsPath wing;
    wing.AddBezier(1, 25, 9, 18, 16, 17, 23, 23);
    wing.AddBezier(23, 23, 27, 11, 33, 6, 47, 6);
    wing.AddBezier(47, 6, 33, 12, 32, 19, 28, 29);
    wing.AddLine(28, 29, 36, 36);
    wing.AddLine(36, 36, 31, 35);
    wing.AddLine(31, 35, 29, 39);
    wing.AddBezier(29, 39, 15, 25, 20, 21, 1, 25);
    SolidBrush white(Pigment(foam));
    g.FillPath(&white, &wing);
    Penwork p{g};
    p.poly(0x38b9d3, {{19,26},{28,29},{36,36},{30,34},{29,39}});
    p.poly(foam, {{10,30},{14,26},{21,26},{26,32},{16,30}});
    p.poly(coral, {{6,31},{13,28},{13,31}});
}

void Sky(Graphics& g) {
    Penwork p{g};
    LinearGradientBrush night(Point(0,-3), Point(0,96), Pigment(0x04264c,178), Pigment(0x1789a2));
    g.FillRectangle(&night, 0, 0, 640, 96);
    // Fine bathymetric curves, plotted course and the fixes on the chart.
    for (int i=0; i<9; ++i) {
        p.curve({22+i*16,-6}, {198+i*20,22}, {38+i*25,61}, {338+i*6,96}, .8f, 0x55e3e1, 60);
        p.curve({554+i*10,-5}, {551+i*15,42}, {589+i*10,17}, {669,51+i*6}, .85f, surf, 45);
    }
    Pen route(Pigment(surf,112),1.f);
    route.SetDashStyle(DashStyleDash);
    g.DrawBezier(&route, 56, 72, 195, 82, 192, 16, 321, 37);
    for (Point m : {Point(117,69), Point(202,48), Point(321,37)}) {
        p.disc(m.X,m.Y,4,deep);
        p.disc(m.X,m.Y,2,surf);
    }

    // Shaded orange disk reflected between the offshore rocks.
    p.disc(442,72,57,coral,28);
    p.disc(442,72,50,coral,44);
    LinearGradientBrush sun(Point(0,24),Point(0,113),Pigment(0xff634d),Pigment(0xffd098));
    g.FillEllipse(&sun,399,29,86,86);
    p.poly(0xffb478, {{329,60},{407,56},{431,57},{437,59},{464,60},{378,62}}, 206);
    p.poly(0x216485, {{422,49},{501,45},{545,48},{446,50}}, 129);
    p.poly(0xffbd80, {{372,69},{400,67},{430,69},{373,70}}, 180);
    p.poly(0x236388, {{0,90},{67,69},{125,78},{171,69},{213,72},{248,58},{294,79},{326,68},
                      {339,73},{349,71},{382,85},{410,80},{432,89},{466,83},{500,91},{541,73},
                      {553,77},{592,61},{624,77},{650,71},{650,100},{0,100}});
    p.poly(0x0e435f, {{69,95},{174,77},{198,82},{258,64},{280,73},{296,72},{324,84},{356,78},
                      {362,81},{373,79},{420,95},{520,97},{606,71},{644,78},{644,101},{75,100}});
    p.wash({0,90},{0,148},0x29baca,0x073552,{{0,91},{641,91},{641,145},{0,145}});
    p.poly(0xffad74, {{391,91},{473,91},{459,94},{430,94},{406,95}});
    p.poly(0xffdc9c, {{407,97},{463,96},{444,99},{420,101}});
    p.ray(382,96,400,96,1.f,0xffbd87);
    for (Point m : {Point(223,23), Point(279,48), Point(362,25), Point(578,23), Point(608,55)})
        p.star(m.X,m.Y,3,foam,194);
    for (Point m : {Point(357,45), Point(379,36), Point(373,54)}) {
        p.curve({m.X-10,m.Y-3},{m.X-6,m.Y-5},{m.X,m.Y},{m.X,m.Y+2},1.6f,deep);
        p.curve({m.X,m.Y+2},{m.X+1,m.Y-3},{m.X+4,m.Y-6},{m.X+10,m.Y-6},1.6f,deep);
    }
}

void Beacon(Graphics& g) {
    Penwork p{g};
    // The lighthouse stands on a basalt headland. Use the lit edge of the rocks for scale.
    p.poly(deep, {{426,111},{468,94},{475,89},{487,90},{495,85},{514,84},{537,71},{555,74},
                  {571,68},{579,69},{604,53},{641,51},{641,129},{405,130}});
    p.poly(0x19809a, {{455,99},{476,88},{500,84},{484,94},{470,95}});
    p.poly(0x17617a, {{510,92},{534,73},{551,75},{540,82},{544,80},{520,95},{529,86}});
    p.poly(0x155a72, {{548,90},{566,70},{578,69},{603,53},{630,51},{595,59},{576,84},{581,71}});
    p.poly(0x0f405f, {{555,104},{592,77},{621,59},{601,84},{637,74},{655,90},{645,98}});
    p.poly(0xffa575, {{455,99},{475,88},{490,88},{474,90}});
    p.poly(0xff9a6d, {{517,82},{537,71},{549,73},{538,74}});

    p.poly(0xc3e7e3, {{486,42},{505,42},{512,87},{503,90},{479,88}});
    p.poly(0xfff1d4, {{486,42},{495,43},{491,88},{479,87}});
    p.poly(0x226083, {{500,42},{505,42},{512,87},{503,90}});
    p.poly(coral, {{484,53},{507,57},{509,69},{482,65}});
    p.poly(0xc33f48, {{501,56},{507,57},{509,69},{502,68}});
    p.poly(coral, {{480,77},{510,82},{512,88},{504,90},{479,87}});
    p.poly(0x6b3245, {{503,81},{510,82},{512,88},{504,90}});
    p.poly(deep, {{477,88},{490,89},{503,89},{513,86},{513,90},{502,93},{477,90}});
    p.poly(deep, {{492,88},{493,80},{498,80},{499,89}});
    p.ray(494,68,494,73,2.5f,deep);
    p.ray(495,49,495,53,2.5f,deep);

    p.poly(deep, {{479,36},{512,36},{505,45},{486,45}});
    p.ray(495,6,495,15,1.9f,coral);
    p.disc(495,6,2,0xffcf88);
    p.poly(deep, {{481,23},{495,11},{510,23},{505,23},{506,36},{485,36},{485,23}});
    p.poly(coral, {{481,22},{495,11},{490,21},{503,22}});
    p.poly(0xffcf72, {{488,24},{503,24},{503,34},{488,34}});
    p.ray(479,37,511,37,2.f,coral);
    for (int x : {480, 485, 505, 510})
        p.ray(x,32,x,37,1.f,deep);
    p.ray(480,32,510,32,1.f,deep);
    for (int direction : {-1,1}) {
        int end = direction < 0 ? 216 : 650;
        Point beam[] = {{495,28},{end, direction < 0 ? -18 : -1},{end, direction < 0 ? 42 : 30}};
        LinearGradientBrush light(Point(495,28),Point(end,28),Pigment(0xffefab,222),Pigment(0x74f1eb,0));
        g.FillPolygon(&light,beam,3);
    }
    p.disc(495,28,16,0xffb65a,42);
    p.disc(495,28,9,0xffd176,96);
    p.star(495,28,13,0xfff4bf);
    p.disc(495,28,4,0xfffee1);
}

// A pair of long, softer ridges behind the breaking surf.
void Offshore(Graphics& g) {
    Penwork p{g};
    GraphicsPath chop;
    chop.AddBezier(-2,103,128,130,171,66,246,99);
    chop.AddBezier(246,99,296,119,285,86,333,89);
    chop.AddBezier(333,89,303,90,328,127,409,104);
    chop.AddBezier(409,104,537,72,576,119,642,89);
    chop.AddLine(642,89,642,151);
    chop.AddLine(642,151,-2,151);
    LinearGradientBrush bay(Point(0,86),Point(0,148),Pigment(0x168faa),Pigment(0x07446c));
    g.FillPath(&bay,&chop);
    p.curve({-2,103},{128,130},{171,66},{246,99},1.6f,surf,152);
    p.curve({246,99},{296,119},{285,86},{333,89},2.f,surf);
    p.curve({333,89},{303,90},{328,127},{409,104},1.6f,surf);
    p.curve({409,104},{537,72},{576,119},{642,89},1.5f,surf,152);
    p.curve({286,122},{326,99},{301,87},{331,89},2.f,surf,126);
    p.curve({216,100},{295,131},{274,96},{316,97},1.f,surf,142);
    p.curve({365,131},{429,101},{486,95},{557,104},1.5f,surf,166);
    p.poly(surf, {{285,102},{298,90},{297,95},{306,88},{312,89},{318,84},{315,88},{332,88},
                  {322,92},{319,98},{316,93},{306,99},{307,95},{298,97}});
    p.poly(surf, {{221,98},{255,104},{211,105},{168,113}});
    p.poly(0xffcd95, {{404,105},{421,100},{457,98},{421,102}});
    p.poly(foam, {{435,112},{467,105},{482,106}});
    for (Point m : {Point(325,82),Point(336,85),Point(347,95),Point(339,100),Point(287,88)})
        p.disc(m.X,m.Y,2,foam,230);
}

// Layered swells with narrow foam ridges and a dark cut under the crest.
void Swell(Graphics& g, int x, int y, float width, float height, unsigned body, unsigned rim) {
    Penwork p{g};
    const auto saved = g.Save();
    g.TranslateTransform((float)x,(float)y);
    g.ScaleTransform(width,height);
    GraphicsPath wave;
    wave.AddBezier(-121,43,-56,39,-33,-19,4,3);
    wave.AddBezier(4,3,12,5,16,12,15,17);
    wave.AddBezier(15,17,7,6,-4,14,4,20);
    wave.AddBezier(4,20,30,40,74,23,144,36);
    wave.AddLine(144,36,144,112);
    wave.AddLine(144,112,-121,112);
    SolidBrush water(Pigment(body));
    g.FillPath(&water,&wave);
    p.curve({-121,43},{-56,39},{-33,-19},{4,3},3.4f,rim);
    p.curve({4,3},{12,5},{16,12},{15,17},2.9f,rim);
    p.curve({15,17},{7,6},{-4,14},{4,20},1.8f,rim);
    p.curve({4,20},{30,40},{74,23},{130,35},1.7f,rim);
    p.curve({-97,45},{-44,40},{-14,-12},{10,13},1.5f,rim,143);
    p.curve({-70,47},{-29,36},{-14,13},{-9,18},1.2f,rim,131);
    p.curve({-22,27},{-3,13},{-11,34},{35,35},1.3f,rim,121);
    p.poly(rim, {{-52,16},{-30,4},{-21,-3},{-21,0},{-11,-3},{-6,0},{3,1},{10,6},{2,5},
                 {-1,10},{-4,5},{-15,11},{-11,6},{-30,11},{-25,7}});
    for (Point m : {Point(-6,-7),Point(-24,-7),Point(-39,2),Point(9,-2),Point(19,9)})
        p.disc(m.X,m.Y,2,rim);
    g.Restore(saved);
}

void Crest(Graphics& g) {
    Penwork p{g};
    p.disc(48,48,45,deep);
    Pen ring(Pigment(0x37c6d5),2.8f);
    g.DrawArc(&ring,4,4,88,88,-82,152);
    g.DrawArc(&ring,4,4,88,88,110,152);
    p.poly(0xffda87, {{41,29},{10,20},{14,38}});
    p.poly(0xffda87, {{55,29},{86,20},{82,38}});
    p.poly(coral, {{33,22},{48,10},{63,22}});
    p.poly(foam, {{40,25},{56,25},{56,33},{40,33}});
    p.poly(foam, {{34,36},{62,36},{57,42},{61,62},{35,62},{39,42}});
    p.poly(coral, {{38,44},{58,48},{60,56},{36,52}});
    p.curve({13,65},{36,49},{58,81},{82,60},6.f,0x3ed4ea);
    p.curve({25,74},{45,67},{55,86},{74,71},4.5f,foam);
}
} // namespace tide

void Tide(Gdiplus::Graphics& g, Motif part) {
    switch (part) {
        case Motif::Banner:
            tide::Sky(g);
            tide::Beacon(g);
            tide::Offshore(g);
            tide::Swell(g,160,104,1.5f,1.1f,0x0f5e80,0x249aad);
            tide::Swell(g,501,98,-1.08f,1.42f,0x0a6a8e,0x45d7db);
            tide::Swell(g,244,122,1.8f,1.4f,0x093658,0x16b9cb);
            tide::Swell(g,374,113,1.39f,.91f,0x0b4769,0x80f0e7);
            tide::Swell(g,610,89,1.6f,1.85f,0x083450,0x95f8e9);
            break;
        case Motif::Crest: tide::Crest(g); break;
        case Motif::Fleck: tide::Gull(g); break;
    }
}
} // namespace panel_art
