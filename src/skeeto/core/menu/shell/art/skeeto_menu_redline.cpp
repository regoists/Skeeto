#include "menu/shell/art/skeeto_menu_art.h"
#include <initializer_list>

namespace skmenuart {
namespace {
using namespace Gdiplus;

void Print(Graphics& g,Color color,std::initializer_list<Point> points) {
    SolidBrush ink(color);
    g.FillPolygon(&ink,points.begin(),int(points.size()));
}

// Staggered dots, printed as a single mask so the two plates stay in register.
void Screen(Graphics& g,Color color,int x,int y,int columns,int rows,bool reverse) {
    GraphicsPath dots;
    for (int i=0;i<columns;++i) {
        const float r=1.95f*(columns-i)/columns;
        if (r<.34f) break;
        for (int j=0;j<rows;++j) {
            const float cx=float(x+(reverse?-1:1)*(i*5+(j%2)*2));
            dots.AddEllipse(cx-r,y+4.f*j-r,2*r,2*r);
        }
    }
    SolidBrush ink(color);
    g.FillPath(&ink,&dots);
}

// Hand-cut two-plate skull. A dropped black key plate, exposed warm paper
// and the red star in one socket keep the face legible on a short banner.
void Head(Graphics& g) {
    const auto state=g.Save();
    g.TranslateTransform(507.f,39.f);
    g.RotateTransform(-9.f);
    const Color dark(25,19,21), red(243,59,45), bone(255,238,199), stain(209,145,104);
    Print(g,dark,{{-30,-19},{-21,-31},{-10,-36},{12,-36},{25,-28},{31,-16},
                  {32,0},{27,6},{29,14},{23,20},{17,21},{14,34},{5,38},{-8,37},
                  {-17,31},{-19,21},{-28,16},{-29,7},{-33,0}});
    Print(g,bone,{{-27,-19},{-19,-28},{-8,-32},{9,-33},{21,-27},{27,-17},
                  {28,-4},{23,5},{25,12},{14,16},{10,24},{-12,23},{-15,15},
                  {-25,11},{-23,4},{-28,-4}});
    Print(g,stain,{{12,-31},{21,-27},{27,-17},{28,-4},{23,5},{25,12},{14,16},
                   {20,10},{20,6},{23,-3},{21,-12},{25,-11},{21,-21}});
    Print(g,stain,{{-27,-19},{-19,-28},{-8,-32},{-17,-26},{-24,-16},{-25,-9}});
    // Broken crown and temple cuts.
    Print(g,dark,{{-6,-34},{2,-25},{-3,-25},{1,-16},{-8,-27},{-2,-27},{-10,-33}});
    Print(g,stain,{{-4,-25},{-13,-21},{-8,-25}});
    Print(g,dark,{{-28,-11},{-20,-9},{-27,-8}});
    Print(g,dark,{{28,-18},{19,-12},{28,-14}});
    Print(g,stain,{{-21,-12},{-5,-10},{-1,-4},{-12,-9}});
    Print(g,stain,{{22,-13},{6,-10},{2,-4},{15,-10}});
    // Sockets and nasal aperture.
    Print(g,dark,{{-22,-6},{-17,-9},{-4,-3},{-5,3},{-12,7},{-19,6},{-22,1}});
    Print(g,dark,{{3,-3},{17,-10},{22,-7},{21,1},{17,6},{9,7},{4,4}});
    Print(g,red,{{12,-9},{14,-3},{21,-2},{15,0},{13,7},{11,1},{5,0},{10,-3}});
    Print(g,bone,{{12,-4},{15,-1},{13,2},{10,0}});
    Print(g,dark,{{-1,3},{1,3},{5,13},{3,15},{0,13},{-3,15},{-5,13}});
    Print(g,dark,{{-25,9},{-14,11},{-10,16},{-17,13}});
    Print(g,dark,{{23,7},{18,13},{10,16},{14,11}});
    Print(g,stain,{{-12,8},{-5,5},{-8,10}});
    // The lower jaw and tooth gaps are separate from the surrounding seal.
    Print(g,bone,{{-15,19},{-11,26},{8,27},{15,19},{12,30},{4,34},{-6,33},{-13,29}});
    for (int x : {-9,-5,-1,3,7}) {
        const int y=17+((x*x)%7)/2;
        Print(g,dark,{{x-1,25},{x,y},{x+1,25}});
        Print(g,dark,{{x-1,26},{x+1,26},{x,30}});
    }
    Print(g,dark,{{4,34},{11,30},{8,34}});
    g.Restore(state);
}

void Poster(Graphics& g) {
    const Color base(27,23,23), coal(33,21,22), crimson(239,54,42), paper(255,226,182);
    SolidBrush field(base);
    g.FillRectangle(&field,0,0,600,80);
    // Torn red stock on the right. The irregular exposed paper edge runs
    // alongside the title without crossing its baseline.
    Print(g,Color(159,47,37),{{327,0},{477,0},{406,32},{374,14},{356,14},{368,11}});
    Print(g,paper,{{381,80},{406,60},{400,59},{429,31},{422,31},{429,22},
                   {417,24},{444,0},{461,0},{400,80}});
    Print(g,crimson,{{388,80},{412,60},{406,58},{438,30},{427,31},{448,15},
                     {431,18},{451,0},{600,0},{600,80}});
    Print(g,Color(181,27,25),{{538,0},{565,0},{532,39},{546,29},{522,60},{516,54}});
    Print(g,Color(195,31,26),{{430,80},{456,45},{445,49},{500,9},{456,80}});
    Screen(g,Color(170,230,59,46),421,1,18,12,true);
    Screen(g,Color(170,38,21,21),600,1,12,20,true);
    // Screenprinted speed cuts and paired lightning flashes.
    Print(g,coal,{{383,0},{453,0},{492,29},{435,9},{462,25}});
    Print(g,coal,{{375,66},{482,43},{424,69},{439,57}});
    Print(g,coal,{{532,31},{583,0},{600,0},{600,14},{556,23},{580,12}});
    Print(g,coal,{{527,49},{600,62},{600,80},{567,80}});
    Print(g,coal,{{459,80},{482,55},{473,80}});
    Print(g,paper,{{391,36},{452,20},{441,32},{477,34},{420,46},{433,33}});
    Print(g,paper,{{538,38},{577,22},{569,35},{600,27},{553,51},{562,37}});
    Print(g,paper,{{414,76},{476,46},{456,63},{458,58}});
    Print(g,paper,{{538,53},{599,74},{582,75}});
    Print(g,crimson,{{535,31},{588,6},{579,15}});
    Pen rim(Color(215,255,215,170),1.2f);
    g.DrawArc(&rim,462,-6,90,90,182,106);
    g.DrawArc(&rim,462,-6,90,90,4,60);
    SolidBrush disk(coal);
    g.FillEllipse(&disk,466,-2,82,82);
    Pen trace(crimson,1.35f);
    g.DrawArc(&trace,469,1,76,76,98,87);
    g.DrawArc(&trace,469,1,76,76,-70,105);
    Head(g);
    // Short scratches, a folded corner and pinholes along the two outer seams.
    Print(g,Color(109,255,231,195),{{375,0},{404,0},{434,11},{409,6},{394,6}});
    Print(g,crimson,{{328,72},{428,62},{389,70},{400,70},{358,76}});
    Print(g,coal,{{373,80},{457,72},{447,78},{487,80}});
    Print(g,Color(112,249,206,155),{{396,76},{465,65},{451,69}});
    Print(g,Color(90,255,231,200),{{542,14},{600,4},{577,9}});
    SolidBrush scuff(Color(145,247,207,163));
    for (int i=1;i<87;++i) {
        const int x=367+i*73%226, y=i*i*29%79;
        if (x<475||x>540) g.FillRectangle(&scuff,x,y,1+i%3,1);
    }
}

void Watermark(Graphics& g) {
    Screen(g,Color(186,255,255,255),382,5,34,20,true);
    const Color chalk(197,255,255,255);
    Print(g,chalk,{{128,76},{288,19},{266,34},{332,19},{212,59},{234,45}});
    Print(g,chalk,{{226,2},{276,18},{270,12},{356,75},{304,51},{318,69},{235,14},{251,20}});
    Print(g,chalk,{{43,80},{216,46},{167,62}});
}

void Strip(Graphics& g,Tile t) {
    const bool hot=t.y==focus.y, foot=t.y==deck.y;
    const int h=t.h, alpha=hot?82:foot?43:28;
    LinearGradientBrush ink(Point(0,0),Point(600,0),Color(alpha,255,255,255),Color(4,255,255,255));
    Point tape[]={{1,2},{62,2},{55,4},{217,2},{600,1},{592,8},{598,9},{589,h-2},
                  {289,h-3},{233,h-1},{117,h-3},{124,h-5},{0,h-2},{6,h-10},{1,h-9}};
    g.FillPolygon(&ink,tape,int(_countof(tape)));
    if (hot) {
        Print(g,Color(246,255,255,255),{{0,1},{8,1},{4,12},{7,10},{4,31},{0,31}});
        Print(g,Color(95,255,255,255),{{6,30},{148,28},{60,31}});
    } else if (foot) {
        Print(g,Color(124,255,255,255),{{0,0},{600,0},{600,1},{357,2},{382,0},{286,4},{40,1},{0,4}});
    } else {
        Print(g,Color(44,255,255,255),{{10,43},{387,41},{277,43}});
    }
    const int start=hot?563:foot?274:503, end=hot?600:foot?355:551;
    for (int x=start;x<end;x+=9)
        Print(g,Color(hot?139:foot?100:47,255,255,255),
              {{x,3},{x+5,3},{x,10},{x-5,10}});
}
} // namespace

void Redline(Gdiplus::Graphics& g,Tile t) {
    if (t.y==skyline.y) Poster(g);
    else if (t.y==grain.y) Watermark(g);
    else Strip(g,t);
}
} // namespace skmenuart
