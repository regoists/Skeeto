#include "menu/shell/art/skeeto_menu_art.h"
#include <initializer_list>

namespace skmenuart {
namespace {
using namespace Gdiplus;

void Cut(Graphics& g, const Brush& brush, std::initializer_list<Point> points) {
    g.FillPolygon(&brush,points.begin(),static_cast<int>(points.size()));
}

void Dusk(Graphics& g) {
    LinearGradientBrush sky(Point(0,0),Point(0,80),Color::Black,Color::Black);
    Color bands[]={Color(15,43,55),Color(50,109,118),Color(240,159,91),Color(31,64,72)};
    REAL stops[]={0,.36f,.76f,1};
    sky.SetInterpolationColors(bands,stops,4);
    g.FillRectangle(&sky,0,0,600,80);

    GraphicsPath orbit;
    orbit.AddEllipse(388,-27,202,132);
    PathGradientBrush glow(&orbit);
    glow.SetCenterColor(Color(240,255,162,69));
    Color edge(0,255,155,58);
    int count=1;
    glow.SetSurroundColors(&edge,&count);
    g.FillPath(&glow,&orbit);
    LinearGradientBrush sun(Point(0,13),Point(0,59),Color(255,242,164),Color(255,139,47));
    g.FillEllipse(&sun,466,13,46,46);

    SolidBrush smoke(Color(125,45,74,80)),light(Color(168,255,222,149));
    Cut(g,smoke,{{342,33},{390,26},{411,27},{442,22},{464,23},{451,25},{478,25},{390,36}});
    Cut(g,smoke,{{495,39},{551,33},{539,35},{600,28},{600,37},{560,40},{566,38}});
    Cut(g,light,{{443,43},{463,39},{492,39},{480,41},{510,41},{486,43}});
    Cut(g,light,{{497,31},{534,27},{508,31}});
    Cut(g,light,{{403,37},{433,32},{449,32},{426,35}});

    // A sparse flock silhouetted against the clear part of the sky.
    SolidBrush ink(Color(15,36,44));
    Cut(g,ink,{{454,14},{459,15},{462,18},{464,15},{470,13},{465,17},{462,21},{458,17}});
    Cut(g,ink,{{472,24},{477,25},{479,27},{484,24},{480,28},{479,30},{476,27}});
    Cut(g,ink,{{438,12},{442,13},{444,15},{449,12},{444,17}});
}

void Rooftops(Graphics& g) {
    SolidBrush distant(Color(137,75,71,65)),middle(Color(33,64,70)),nearInk(Color(13,31,40));
    Cut(g,distant,{{346,63},{346,42},{387,42},{387,47},{424,47},{424,41},{442,41},{442,51},
        {452,51},{452,44},{460,44},{460,48},{472,48},{472,45},{478,45},{478,51},
        {489,51},{489,48},{496,48},{496,52},{507,52},{507,39},{516,39},{516,45},
        {525,45},{525,43},{571,43},{571,34},{594,34},{594,44},{600,44},{600,76},{346,76}});
    Cut(g,middle,{{360,69},{360,52},{409,52},{409,56},{435,56},{435,47},{444,47},{444,51},
        {451,51},{451,54},{462,54},{462,35},{467,35},{467,32},{471,32},{471,34},{475,34},
        {475,54},{484,54},{484,57},{496,57},{496,50},{504,50},{504,56},{520,56},{520,42},
        {529,42},{529,50},{542,50},{542,54},{581,54},{581,39},{600,39},{600,75},{360,75}});
    SolidBrush lamps(Color(238,255,202,113));
    g.FillRectangle(&middle,468,25,1,10);
    g.FillRectangle(&lamps,474,35,1,15);
    g.FillRectangle(&lamps,463,38,6,1);
    for (int x : {438,441,464,467,499,522,525})
        g.FillRectangle(&lamps,x,x<460?50:x<480?43:x<510?52:45,1,2);

    // The foreground silhouettes frame a gap in the skyline below the sun.
    Cut(g,nearInk,{{310,80},{310,43},{388,43},{388,48},{403,48},{403,56},{428,56},
        {428,49},{431,49},{431,56},{446,56},{446,63},{470,63},{470,68},{500,68},
        {500,62},{508,62},{508,58},{537,58},{537,51},{544,51},{544,48},{579,48},
        {579,52},{585,52},{585,31},{597,31},{597,28},{600,28},{600,80}});
    for (int x : {391,397,417,423,439,514,520,533,548,565,572,589})
        g.FillRectangle(&lamps,x,x<400?51:x<450?59:x<540?61:x<580?53:39,3,1);
}

void WaterTower(Graphics& g) {
    SolidBrush ink(Color(11,27,36)),rim(Color(255,186,87));
    Pen brace(Color(11,27,36),1.6f),wire(Color(11,27,36),1.05f);
    Cut(g,ink,{{535,16},{552,8},{571,16},{567,16},{567,32},{563,34},{542,34},{539,31},{539,16}});
    Cut(g,rim,{{536,16},{553,8},{541,16},{541,30},{539,26},{539,16}});
    g.FillRectangle(&ink,536,32,34,2);
    g.FillRectangle(&ink,552,5,1,5);
    for (int y : {18,29}) g.FillRectangle(&ink,538,y,30,1);
    for (int x : {542,563}) {
        g.DrawLine(&brace,x,33,x==542?540:565,51);
        g.DrawLine(&brace,x,34,x==542?564:541,48);
    }
    g.DrawLine(&wire,569,19,569,51);
    g.DrawLine(&wire,573,19,573,51);
    for (int y=20;y<49;y+=4) g.DrawLine(&wire,569,y,573,y);

    // Broken trestle at left. Two cables cross the sky at different tensions.
    Cut(g,ink,{{400,58},{404,20},{406,20},{404,58}});
    g.DrawLine(&brace,394,24,416,26);
    for (int x : {397,410,414}) g.DrawLine(&brace,x,21,x,25);
    g.DrawBezier(&wire,317,1,365,25,382,27,397,22);
    g.DrawBezier(&wire,410,22,464,53,548,29,600,3);
    g.DrawBezier(&wire,414,22,453,43,517,30,552,16);
}
} // namespace

void Masthead(Gdiplus::Graphics& g) {
    using namespace Gdiplus;
    Dusk(g);
    Rooftops(g);
    WaterTower(g);

    GraphicsPath dots;
    for (int row=0;row<9;row++) {
        const float radius=1.2f-.115f*row;
        for (int x=352;x<430-row*3;x+=5)
            dots.AddEllipse(x+(row%2)*2.5f-radius,3.f+row*4-radius,2*radius,2*radius);
    }
    SolidBrush screen(Color(90,124,213,205));
    g.FillPath(&screen,&dots);

    // Keep a clean title field, then dissolve the print into the menu body.
    LinearGradientBrush title(Point(0,0),Point(460,0),Color::Black,Color::Black);
    Color veil[]={Color(15,32,41),Color(18,40,47),Color(14,33,42),Color(105,13,35,42),Color(0,13,35,42)};
    REAL stops[]={0,.45f,.74f,.88f,1};
    title.SetInterpolationColors(veil,stops,5);
    g.FillRectangle(&title,0,0,460,80);
    LinearGradientBrush foot(Point(0,54),Point(0,76),Color(0,13,23,30),Color(255,13,23,30));
    foot.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&foot,0,54,600,22);
    SolidBrush base(Color(13,23,30));
    g.FillRectangle(&base,0,76,600,4);
}
} // namespace skmenuart
