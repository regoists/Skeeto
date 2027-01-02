#include "hud/shared/skeeto_hud_finish.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_surface_textures.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include <algorithm>
#include <cmath>
#include <memory>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include "hud/shared/skeeto_boss_art.h"
#include "hud/shared/skeeto_upgrade_ammo_art.h"

namespace skfinish {
namespace {
using namespace Gdiplus;
constexpr int width=1024, height=512;
struct RectPx { int x,y,w,h; };
constexpr RectPx panel{4,220,512,96}, accentEdge{520,220,132,96};
constexpr RectPx track{4,322,256,28}, energy{268,322,256,28};
constexpr RectPx washMask{96,388,260,14};
constexpr RectPx prism{532,326,274,54};
constexpr RectPx ribbon{4,354,500,26}, lastLife{932,222,88,88};
constexpr RectPx arcs[]={{666,220,144,50},{666,274,144,50},{818,220,50,144},{876,220,50,144}};
constexpr int arcStart[]={27,207,117,-63};
constexpr int pitch=12;
constexpr RectPx funnel{380,440,86,70};
constexpr RectPx rounds{2,384,40,10*pitch}, spent{46,384,40,10*pitch};
constexpr wchar_t alphabet[]=L"0123456789:.-+/% ";
constexpr int advance[]={62,62,62,62,62,62,62,62,62,62,26,26,47,57,38,62,26};
constexpr int glyphH=94;
int Step(int i,int h) { return std::max(1,(advance[i]*h+glyphH/2)/glyphH); }
RectPx Glyph(int i,int h) {
    // Put the narrow punctuation last on both rows to keep a transparent
    // gutter on each side even when eight full cells span the entire atlas.
    constexpr int cells[]={0,1,2,3,4,5,6,10,8,9,7,15,12,13,14,11};
    const int cell=cells[i];
    return {1+(cell%8)*(Step(0,h)+1),1+(cell/8)*(h+1),Step(i,h),h};
}
RectPx Badge(Mark mark,int size) {
    const int i=static_cast<int>(mark);
    if (size<=15) return {2+i*16,2,14,14};
    if (size<=18) return {164+i*19,2,17,17};
    if (size<=22) return {356+i*22,2,20,20};
    if (size<=26) return {578+i*26,2,24,24};
    if (size<=30) return {646+i*32,386,28,28};
    if (size<=35) return {2+i*34,30,32,32};
    if (size<=45) return {344+i*40,30,38,38};
    if (size<=52) return {468+i*55,450,52,52};
    return {2+i*102,106,100,100};
}

// Construct the face on the destination pixel grid. Three horizontal bars
// must still leave two open counters in an eight, even at the minimum height.
void Figure(Graphics& g,int i,int h) {
    GraphicsPath p(FillModeAlternate);
    auto poly=[&](std::initializer_list<Point> v) { p.AddPolygon(v.begin(),int(v.size())); };
    auto box=[&](int x,int y,int r,int b,int cut) {
        if (!cut) p.AddRectangle(Rect(x,y,r-x,b-y));
        else poly({{x+cut,y},{r-cut,y},{r,y+cut},{r,b-cut},{r-cut,b},{x+cut,b},{x,b-cut},{x,y+cut}});
    };
    const int w=Step(i,h);
    const int l=std::max(1,(h+8)/17), r=w-l, t=l, b=h-t;
    const int stroke=std::max(1,(h*15+50)/100);
    const int bar=std::min(stroke,(b-t-2)/3);
    const int a=l+stroke, z=r-stroke, u=t+bar, d=b-bar;
    const int mid=(h-bar)/2, lower=mid+bar;
    const int cut=std::min((r-l)/3,std::max(1,(h+5)/10));
    const int notch=h/26;
    const int cx=w/2, cy=h/2;
    switch (i) {
    case 0:
        box(l,t,r,b,cut); box(a,u,z,d,notch);
        break;
    case 1: {
        const int x=(w-stroke+1)/2;
        poly({{l,u},{x,t},{x+stroke,t},{x+stroke,d},{r,d},{r,b},{l,b},{l,d},
            {x,d},{x,u},{l,u+bar}});
        break;
    }
    case 2:
        poly({{l,t+cut},{l+cut,t},{r-cut,t},{r,t+cut},{r,mid},{a,d},{r,d},{r,b},{l,b},
            {l,d},{z,mid-bar/2},{z,u},{a,u},{a,u+bar/2},{l,u+bar/2}});
        break;
    case 3:
        poly({{l,t},{r,t},{r,u},{cx+stroke/2,mid},{r-cut,mid},{r,mid+cut},
            {r,b-cut},{r-cut,b},{l+cut,b},{l,b-cut},{l,d-bar/2},{a,d-bar/2},{a,d},
            {z,d},{z,lower},{a,lower},{a,mid},{z,u},{l,u}});
        break;
    case 4: {
        const int stem=z-std::max(1,stroke/2);
        const int cross=b-(b-t)*2/5;
        poly({{cx,t},{cx+stroke,t},{a,cross},{stem,cross},{stem,mid-bar/2},
            {stem+stroke,mid-bar/2},{stem+stroke,cross},{r,cross},{r,cross+bar},
            {stem+stroke,cross+bar},{stem+stroke,b},{stem,b},{stem,cross+bar},{l,cross+bar},{l,cross}});
        break;
    }
    case 5:
        poly({{l,t},{r,t},{r,u},{a,u},{a,mid},{r-cut,mid},{r,mid+cut},
            {r,b-cut},{r-cut,b},{l+cut,b},{l,b-cut},{l,d-bar/2},{a,d-bar/2},
            {a,d},{z,d},{z,lower},{l,lower}});
        break;
    case 6: case 9:
        poly({{l,t+cut},{l+cut,t},{r,t},{r,u},{a,u},{a,mid},{r-cut,mid},
            {r,mid+cut},{r,b-cut},{r-cut,b},{l+cut,b},{l,b-cut}});
        box(a,lower,z,d,notch);
        if (i==9) {
            Matrix turn(-1,0,0,-1,REAL(w),REAL(h));
            p.Transform(&turn);
        }
        break;
    case 7:
        poly({{l,t},{r,t},{r,u},{a+stroke,b},{a,b},{z,u},{l,u}});
        break;
    case 8: {
        const int bite=std::max(1,cut*2/3);
        poly({{l,t+cut},{l+cut,t},{r-cut,t},{r,t+cut},{r,cy-bite},{r-bite,cy},
            {r,cy+bite},{r,b-cut},{r-cut,b},{l+cut,b},{l,b-cut},{l,cy+bite},
            {l+bite,cy},{l,cy-bite}});
        box(a,u,z,mid,notch); box(a,lower,z,d,notch);
        break;
    }
    case 10: case 11: {
        const int x=(w-stroke)/2;
        if (i==10) {
            box(x,h/4,x+stroke,h/4+stroke,notch);
            box(x,d-h/7,x+stroke,d-h/7+bar,notch);
        } else box(x,d,x+stroke,b,notch);
        break;
    }
    case 12: case 13:
        box(l,mid,r,lower,0);
        if (i==13) {
            const int x=(w-bar)/2;
            box(x,h/4,x+bar,mid,0);
            box(x,lower,x+bar,h-h/4,0);
        }
        break;
    case 14:
        poly({{r-stroke,t},{r,t},{a,b},{l,b}});
        break;
    case 15: {
        const int thin=std::max(1,(h+6)/13);
        poly({{r-thin,t},{r,t},{l+thin,b},{l,b}});
        const int pw=(r-l+1)*2/5, ph=(b-t+1)/3;
        box(l,t,l+pw,t+ph,notch); box(r-pw,b-ph,r,b,notch);
        if (pw>thin*2 && ph>thin*2) {
            box(l+thin,t+thin,l+pw-thin,t+ph-thin,0);
            box(r-pw+thin,b-ph+thin,r-thin,b-thin,0);
        }
        break;
    }
    }
    Pen edge(Color(234,4,8,14),2.f*std::max(1.f,h/34.f));
    edge.SetLineJoin(LineJoinRound);
    g.DrawPath(&edge,&p);
    SolidBrush ink(Color::White);
    g.FillPath(&ink,&p);
}

void Symbol(Graphics& g,Mark mark) {
    SolidBrush ink(Color::White);
    Pen pen(Color::White,7.f);
    pen.SetLineJoin(LineJoinRound);
    pen.SetLineCap(LineCapRound,LineCapRound,DashCapFlat);
    auto line=[&](std::initializer_list<Point> points){g.DrawLines(&pen,points.begin(),int(points.size()));};
    auto area=[&](std::initializer_list<Point> points){g.FillPolygon(&ink,points.begin(),int(points.size()));};
    switch(mark) {
    case Mark::Fire: {
        GraphicsPath fire;
        fire.AddBezier(52,4,83,25,64,45,83,51);
        fire.AddBezier(83,51,88,44,87,39,85,33);
        fire.AddBezier(85,33,116,67,89,103,64,104);
        fire.AddBezier(64,104,81,86,66,69,55,59);
        fire.AddBezier(55,59,58,78,33,82,46,104);
        fire.AddBezier(46,104,15,98,5,65,30,43);
        fire.AddBezier(30,43,29,55,35,58,37,60);
        fire.AddBezier(37,60,34,33,63,31,52,4);
        Pen shadow(Color(222,15,9,11),7.f);
        shadow.SetLineJoin(LineJoinRound);
        g.DrawPath(&shadow,&fire);
        g.FillPath(&ink,&fire);
        break;
    }
    case Mark::Burst: {
        // Keep the centre open at 20 px.
        GraphicsPath star;
        Point v[]={{8,71},{30,54},{20,29},{44,36},{60,5},{68,36},{102,23},{81,52},
            {105,69},{73,70},{69,103},{48,78},{19,94},{31,69}};
        star.AddPolygon(v,int(_countof(v)));
        star.AddEllipse(42,43,25,25);
        Pen shadow(Color(222,15,9,11),7.f);
        shadow.SetLineJoin(LineJoinRound);
        g.DrawPath(&shadow,&star);
        g.FillPath(&ink,&star);
        area({{5,12},{23,23},{9,25}});
        area({{84,79},{104,99},{82,91}});
        break;
    }
    case Mark::Toss:
        g.DrawArc(&pen,9,21,90,122,194,129);
        line({{76,50},{96,60},{103,38}});
        area({{18,70},{34,62},{50,71},{50,88},{34,98},{18,88}});
        line({{28,64},{25,55},{42,48},{54,59}});
        break;
    case Mark::Scan:
        g.DrawArc(&pen,11,11,90,90,-20,286);
        g.DrawArc(&pen,28,28,56,56,5,246);
        g.FillEllipse(&ink,47,47,18,18);
        line({{56,56},{89,21}});
        g.FillEllipse(&ink,75,53,15,15);
        break;
    case Mark::Focus:
        line({{12,40},{12,16},{36,16}});line({{76,16},{100,16},{100,40}});
        line({{12,72},{12,96},{36,96}});line({{76,96},{100,96},{100,72}});
        area({{37,57},{56,30},{75,57},{56,81}});
        break;
    case Mark::Streak: {
        // Pair the angular frame with the three cuts of the streak emblem.
        line({{28,31},{56,6},{82,28}});
        line({{85,81},{56,106},{31,84}});
        line({{19,39},{3,56},{19,72}});
        line({{93,39},{109,56},{93,72}});
        for (int i : {-1, 0, 1}) {
            const int d=16*i, tip=i ? 9 : 0;
            area({{41+d,91-tip},{51+d,48},{69+d,21+tip},{60+d,63}});
        }
        break;
    }
    case Mark::Alert: {
        Point diamond[]={{56,5},{107,56},{56,107},{5,56},{56,5}};
        SolidBrush shade(Color(190,7,10,16));
        g.FillPolygon(&shade,diamond,4);
        g.DrawLines(&pen,diamond,5);
        area({{48,28},{64,28},{61,63},{51,63}});
        g.FillEllipse(&ink,49,69,14,14);
        break;
    }
    case Mark::Hourglass:
        line({{24,12},{88,12},{88,32},{62,55},{88,79},{88,100},{24,100},{24,79},{50,55},{24,32},{24,12}});
        area({{35,29},{77,29},{56,49}});
        area({{32,91},{56,73},{80,91}});
        break;
    case Mark::Headshot: {
        GraphicsPath head;
        Point v[]={{21,51},{27,30},{46,18},{65,18},{85,30},{92,51},{86,69},{75,73},{72,91},{41,91},{37,73},{26,69}};
        head.AddPolygon(v,12);
        Point l[]={{32,48},{52,56},{48,65},{35,63}};
        Point r[]={{81,48},{61,56},{65,65},{78,63}};
        head.AddPolygon(l,4); head.AddPolygon(r,4);
        head.AddRectangle(Rect(52,22,9,20));
        head.AddRectangle(Rect(45,77,6,14)); head.AddRectangle(Rect(61,77,6,14));
        g.FillPath(&ink,&head);
        g.DrawLine(&pen,56,4,56,17);
        g.DrawLine(&pen,6,52,19,52); g.DrawLine(&pen,94,52,106,52);
        break;
    }
    }
}

// Rasterize the static silhouette and ECG together. All sizes keep the
// same open notch and dark keyline even when placed against a pale sky.
void LastLifeArt(Graphics& g) {
    const auto state=g.Save();
    g.TranslateTransform(REAL(lastLife.x),REAL(lastLife.y));
    GraphicsPath heart;
    heart.AddBezier(44,23,20,-2,-1,25,13,48);
    heart.AddBezier(13,48,20,61,35,70,44,80);
    heart.AddBezier(44,80,53,70,68,61,75,48);
    heart.AddBezier(75,48,89,25,68,-2,44,23);
    LinearGradientBrush ivory(Point(0,15),Point(0,80),Color::White,Color(255,185,204,218));
    Pen halo(Color(244,5,12,21),7.f), red(Color(255,255,58,65),4.f);
    for (Pen* p : {&halo,&red}) p->SetLineJoin(LineJoinRound);
    g.DrawPath(&halo,&heart);
    g.FillPath(&ivory,&heart);
    Point crack[]={{43,21},{38,36},{49,33},{41,51},{49,49},{44,78}};
    g.DrawLines(&halo,crack,6);
    Point ecg[]={{1,46},{19,46},{27,34},{34,59},{42,41},{48,46},{87,46}};
    g.DrawLines(&halo,ecg,7);
    g.DrawLines(&red,ecg,7);
    g.Restore(state);
}

void Ranges(Graphics& g) {
    for (int i=0;i<4;++i) {
        const auto tile=arcs[i];
        // Radius 76. Store only the 126-degree sector and its edge pixels.
        const int cx=tile.x+(i<2?72:i==2?80:-30);
        const int cy=tile.y+(i>=2?72:i==0?-30:80);
        Pen keyline(Color(235,6,13,25),6.f), light(Color::White,3.5f);
        for (Pen* p : {&keyline,&light}) {
            p->SetLineCap(LineCapRound,LineCapRound,DashCapFlat);
            g.DrawArc(p,cx-76,cy-76,152,152,REAL(arcStart[i]),126.f);
        }
    }
    // Continuous two-tone frame for local kills, independent of row width.
    const auto state=g.Save();
    g.TranslateTransform(REAL(prism.x),REAL(prism.y));
    LinearGradientBrush top(Point(0,0),Point(prism.w,0),Color(255,97,243,255),Color(255,155,117,255));
    LinearGradientBrush bottom(Point(0,0),Point(prism.w,0),Color(255,255,98,206),Color(255,155,117,255));
    LinearGradientBrush left(Point(0,0),Point(0,prism.h),Color(255,97,243,255),Color(255,255,98,206));
    SolidBrush right(Color(255,155,117,255));
    g.FillRectangle(&top,0,0,prism.w,3);
    g.FillRectangle(&bottom,0,prism.h-3,prism.w,3);
    g.FillRectangle(&left,0,3,2,prism.h-6);
    g.FillRectangle(&right,prism.w-2,3,2,prism.h-6);
    g.Restore(state);
    LinearGradientBrush fade(Point(washMask.x,0),Point(washMask.x+washMask.w,0),Color::White,Color(0,255,255,255));
    Color tones[]={Color(255,255,255,255),Color(242,255,255,255),Color(180,255,255,255),Color(0,255,255,255)};
    REAL at[]={0,.46f,.72f,1};
    fade.SetInterpolationColors(tones,at,4);
    g.FillRectangle(&fade,washMask.x,washMask.y,washMask.w,washMask.h);
    LinearGradientBrush feather(Point(ribbon.x,0),Point(ribbon.x+ribbon.w,0),Color::Black,Color::Black);
    Color stops[]={Color(0,8,11,18),Color(255,8,11,18),Color(255,8,11,18),Color(0,8,11,18)};
    REAL positions[]={0,.14f,.86f,1};
    feather.SetInterpolationColors(stops,positions,4);
    g.FillRectangle(&feather,ribbon.x,ribbon.y,ribbon.w,ribbon.h);
    SolidBrush edge(Color(30,204,226,254));
    g.FillRectangle(&edge,ribbon.x+72,ribbon.y,ribbon.w-144,1);
}

void Materials(Graphics& g) {
    // A cool smoked lens with one folded corner. Avoid a high-contrast
    // perimeter: the part a player needs to notice is the short colored tab.
    GraphicsPath glass;
    Point v[]={{0,13},{13,0},{759,0},{759,104},{737,125},{0,125}};
    glass.AddPolygon(v,6);
    LinearGradientBrush wash(Point(0,0),Point(760,0),Color(255,8,18,28),Color(210,12,20,28));
    Color stops[]={Color(255,14,28,40),Color(252,7,15,26),Color(248,6,13,22),Color(210,12,20,28)};
    REAL pos[]={0,.17f,.78f,1};
    wash.SetInterpolationColors(stops,pos,4);
    const auto state=g.Save();
    g.TranslateTransform(REAL(panel.x),REAL(panel.y));
    g.ScaleTransform(panel.w/760.f,panel.h/126.f);
    g.FillPath(&wash,&glass);
    Pen rim(Color(82,191,217,226),2.f);
    g.DrawLine(&rim,14,1,757,1);
    g.DrawLine(&rim,1,124,735,124);
    g.Restore(state);
    const auto deco=g.Save();
    g.TranslateTransform(REAL(accentEdge.x),REAL(accentEdge.y));
    g.ScaleTransform(accentEdge.w/252.f,accentEdge.h/126.f);
    LinearGradientBrush bloom(Point(0,0),Point(249,0),Color(64,255,255,255),Color(0,255,255,255));
    g.FillRectangle(&bloom,4,15,245,109);
    SolidBrush tab(Color::White);
    Point bracket[]={{1,25},{13,13},{13,93},{1,105}};
    g.FillPolygon(&tab,bracket,4);
    g.Restore(deco);

    for (RectPx part:{track,energy}) {
        const auto state=g.Save();
        g.TranslateTransform(REAL(part.x),REAL(part.y));
        bool full=part.x==energy.x;
        LinearGradientBrush grad(Point(0,0),Point(0,part.h),
            full?Color::White:Color(213,14,24,36),full?Color(255,183,201,218):Color(164,33,46,56));
        g.FillRectangle(&grad,0,0,part.w,part.h);
        SolidBrush shine(full?Color(196,255,255,255):Color(80,156,184,211));
        g.FillRectangle(&shine,0,0,part.w,3);
        if (full) {
            SolidBrush crown(Color::White);
            g.FillRectangle(&crown,part.w-7,0,7,part.h);
        }
        g.Restore(state);
    }

    const auto sand=g.Save();
    g.TranslateTransform(REAL(funnel.x),REAL(funnel.y));
    LinearGradientBrush fill(Point(0,0),Point(0,70),Color::White,Color(255,173,197,217));
    Point body[]={{2,5},{6,1},{80,1},{84,5},{46,68},{40,68}};
    g.FillPolygon(&fill,body,6);
    g.Restore(sand);
    for (int n=0;n<10;++n) {
        int y=rounds.y+n*pitch;
        SolidBrush shell(Color::White),brass(Color(255,169,194,218));
        Point cartridge[]={{3,y+9},{3,y+4},{12,y},{40,y},{40,y+6},{31,y+9}};
        g.FillPolygon(&shell,cartridge,6);
        g.FillRectangle(&brass,31,y,4,9);
        const auto state=g.Save();
        g.TranslateTransform(REAL(spent.x-rounds.x),0);
        SolidBrush cavity(Color(205,20,32,44));
        Pen bevel(Color(179,130,156,179),2.2f);
        bevel.SetAlignment(PenAlignmentInset);
        g.FillPolygon(&cavity,cartridge,6);
        g.DrawPolygon(&bevel,cartridge,6);
        g.Restore(state);
    }
}

void DigitArt(Graphics& g,int h) {
    for (int i=0;i<16;++i) {
        const auto s=g.Save();
        const auto tile=Glyph(i,h);
        g.TranslateTransform(float(tile.x),float(tile.y));
        Figure(g,i,h);
        g.Restore(s);
    }
}
// The two narrow top lanes and the spaces between the ammo and arc tiles
// hold the instrument art. No extra texture or per-frame path construction.
constexpr RectPx tach{678,418,328,28};
RectPx StampTile(Stamp kind,int size) {
    const int i=int(kind);
    if (size<=24) return {2+i*22,74,20,20};
    if (size<=38) return {290+i*34,71,32,32};
    return {100+(i%5)*52,406+(i/5)*53,48,48};
}
void StampArt(Graphics& g,Stamp kind) {
    GraphicsPath p(FillModeAlternate);
    auto add=[&](std::initializer_list<Point> pts) { p.AddPolygon(pts.begin(),int(pts.size())); };
    auto disc=[&](int x,int y,int radius) { p.AddEllipse(x-radius,y-radius,radius*2,radius*2); };
    switch (kind) {
    case Stamp::Special:
    case Stamp::Common:
    case Stamp::Headshot:
        if (kind==Stamp::Special) {
            add({{8,7},{32,18},{18,36}});
            add({{92,7},{68,18},{82,36}});
        }
        add({{17,48},{24,27},{40,17},{60,17},{76,27},{83,48},{77,65},
            {66,69},{64,87},{36,87},{34,69},{23,65}});
        add({{25,45},{46,50},{43,61},{30,59}});
        add({{75,45},{54,50},{57,61},{70,59}});
        p.AddRectangle(Rect(41,76,5,12));
        p.AddRectangle(Rect(54,76,5,12));
        if (kind==Stamp::Headshot) {
            disc(50,32,9);
            add({{7,44},{7,18},{31,8},{31,16},{15,23},{15,44}});
            add({{93,44},{93,18},{69,8},{69,16},{85,23},{85,44}});
        }
        break;
    case Stamp::Knife:
        add({{12,76},{35,53},{48,66},{25,89}});
        add({{21,42},{28,35},{64,71},{57,78}});
        add({{38,40},{62,16},{91,9},{81,36},{57,59}});
        add({{54,48},{80,21},{74,35},{60,50}});
        break;
    case Stamp::Skeet:
    case Stamp::Slash:
        add({{8,32},{36,39},{43,72},{20,57},{36,59},{15,45},{32,48}});
        add({{92,32},{64,39},{57,72},{80,57},{64,59},{85,45},{68,48}});
        if (kind==Stamp::Skeet) {
            add({{50,11},{61,28},{50,47},{39,28}});
            add({{46,56},{54,56},{50,89}});
        } else add({{47,40},{65,10},{51,77},{36,92}});
        break;
    case Stamp::Tank:
        add({{7,38},{15,22},{70,11},{72,33},{16,43}});
        p.AddRectangle(Rect(29,19,5,22));
        p.AddRectangle(Rect(50,15,5,22));
        add({{13,50},{55,43},{44,57},{63,49},{74,23},{91,29},{83,55},
            {62,75},{61,87},{24,87},{26,73}});
        break;
    case Stamp::Witch:
        for (int i=0;i<3;++i) {
            int x=7+i*23, y=i==1 ? 8 : 17;
            add({{x,92},{x+12,41},{x+39,y},{x+25,47}});
        }
        break;
    case Stamp::Speed:
        for (int x:{6,35,64}) add({{x,75},{x+21,24},{x+33,24},{x+12,75}});
        break;
    case Stamp::Tally:
        for (int x:{12,32,52,72}) add({{x,86},{x+4,15},{x+15,9},{x+9,77}});
        p.SetFillMode(FillModeWinding);
        add({{6,73},{6,61},{96,29},{90,40}});
        break;
    }
    Pen edge(Color(196,5,10,17),5.f);
    edge.SetLineJoin(LineJoinRound);
    g.DrawPath(&edge,&p);
    SolidBrush ink(Color::White);
    g.FillPath(&ink,&p);
}
void Instruments(Graphics& g) {
    for (int i=0;i<=int(Stamp::Tally);++i) for (int size:{20,32,48}) {
        const auto tile=StampTile(Stamp(i),size);
        const auto state=g.Save();
        g.TranslateTransform(REAL(tile.x),REAL(tile.y));
        g.ScaleTransform(size/100.f,size/100.f);
        StampArt(g,Stamp(i));
        g.Restore(state);
    }
    // Each leaning vane covers 25 u/s. The fill edge is clipped in UV space.
    SolidBrush ink(Color::White);
    for (int i=0;i<16;++i) {
        const int x=tach.x+i*20, y=tach.y+tach.h-1;
        const int h=11+i;
        Point vane[]={{x,y},{x+h/2,y-h},{x+15+h/2,y-h},{x+15,y}};
        g.FillPolygon(&ink,vane,4);
    }
}
void DecorArt(Graphics& g,int) {
    Materials(g);
    Instruments(g);
    LastLifeArt(g);
    Ranges(g);
    for (int size:{14,17,20,24,28,32,38,52,100}) for (int i=0;i<=int(Mark::Streak);++i) {
        const auto s=g.Save();
        const auto tile=Badge(Mark(i),size);
        g.TranslateTransform(REAL(tile.x),REAL(tile.y));
        g.ScaleTransform(REAL(tile.w)/112,REAL(tile.h)/112);
        Symbol(g,Mark(i));
        g.Restore(s);
    }
}
// Side profile of the original rail-mounted emitter. Snap the beam to the
// output grid so its core stays continuous even at the smallest HUD scale.
void LaserArt(Graphics& g,int size) {
    g.TranslateTransform(1.f,1.f);
    const auto u=[size](int n){ return (size*n+14)/28; };
    const int lens=u(12), mid=size/2, tip=size-u(1), line=u(1);
    const int top=mid-u(5), bottom=mid+u(5), rim=u(2);
    auto face=[&](const Brush& brush,std::initializer_list<Point> vertices) {
        g.FillPolygon(&brush,vertices.begin(),int(vertices.size()));
    };
    SolidBrush ink(Color(252,9,17,26)), light(Color(255,241,250,255));
    SolidBrush steel(Color(255,135,164,183)), shade(Color(255,50,75,95));
    // Machined housing, rail and a recessed collar around the lens.
    face(ink,{{0,top+rim},{rim,top},{u(3),top},{u(3),top-rim},{u(10),top-rim},
        {u(10),top},{lens,top},{lens+rim,top+rim},{lens+rim,bottom-rim},
        {lens,bottom},{rim,bottom},{0,bottom-rim}});
    g.FillRectangle(&steel,u(4),top-rim+line,u(5),line);
    LinearGradientBrush alloy(Point(0,top),Point(0,bottom),
        Color(255,249,253,255),Color(255,109,145,171));
    face(alloy,{{line,top+rim},{rim,top+line},{u(8),top+line},{u(8),bottom-line},
        {rim,bottom-line},{line,bottom-rim}});
    g.FillRectangle(&light,rim,top+line,u(8)-rim,line);
    face(shade,{{line,mid},{u(7),mid},{u(5),bottom-line},{rim,bottom-line},{line,bottom-rim}});
    face(ink,{{u(5),mid-rim},{u(7),mid-rim},{u(5),mid+rim},{u(3),mid+rim}});
    if (size>=48) g.FillRectangle(&light,u(2),mid-u(2),line,line);
    g.FillRectangle(&steel,u(9),top+line,rim,bottom-top-line*2);
    g.FillRectangle(&light,u(9),top+line,rim,rim);
    const int beamH=(size+15)/32, y=mid-beamH/2, r=u(3);
    SolidBrush red(Color(255,255,38,58)), core(Color(255,255,249,224));
    g.FillEllipse(&ink,lens-r,mid-r,2*r,2*r);
    g.FillEllipse(&red,lens-r+line,mid-r+line,2*(r-line),2*(r-line));
    // Dark red keyline for sunlit walls, narrow warm core for dark scenes.
    LinearGradientBrush fringe(Point(lens,0),Point(tip,0),Color(207,227,14,40),Color(80,95,5,23));
    face(fringe,{{lens,y-rim},{tip,y-line},{tip,y+beamH+line},{lens,y+beamH+rim}});
    LinearGradientBrush beam(Point(lens,0),Point(tip,0),Color(255,255,192,155),Color(255,255,42,50));
    g.FillRectangle(&beam,lens,y,tip-lens,beamH);
    if (line==1) g.FillRectangle(&core,lens-1,y,2,1);
    else g.FillEllipse(&core,lens-line,mid-line,2*line,2*line);
}

// The clock can land between the emblem tiers or far above them. Bake both
// silhouettes at their final pixel size so dawn and dusk only switch UVs.
void ClockArt(Graphics& g,int size) {
    const float unit=size*.01f, cx=size*.5f, horizon=std::round(size*.55f);
    GraphicsPath sun;
    sun.AddArc(cx-27*unit,horizon-27*unit,54*unit,54*unit,180.f,180.f);
    sun.CloseFigure();
    const float radius=std::max(1.f,5*unit);
    for (int i=-2;i<=2;++i) {
        const float theta=i*.645f;
        sun.AddEllipse(cx+40*unit*std::sin(theta)-radius,horizon-40*unit*std::cos(theta)-radius,
            radius*2,radius*2);
    }
    // Level waterlines share a pixel-aligned baseline and equal end margins.
    auto line=[&](int inset,int y,int thickness) {
        const int x=int(std::round(inset*unit));
        sun.AddRectangle(Rect(x,int(std::round(y*unit)),size-2*x,std::max(1,int(std::round(thickness*unit)))));
    };
    line(8,61,7);
    line(20,74,5);
    line(34,85,4);
    SolidBrush light(Color::White);
    Pen edge(Color(196,5,10,17),std::max(1.5f,5*unit));
    edge.SetLineJoin(LineJoinRound);
    g.TranslateTransform(1.f,1.f);
    g.DrawPath(&edge,&sun);
    g.FillPath(&light,&sun);

    GraphicsPath moon;
    moon.AddBezier(55,10,27,33,51,72,88,57);
    moon.AddBezier(88,57,81,97,19,95,13,59);
    moon.AddBezier(13,59,8,34,25,13,55,10);
    moon.CloseFigure();
    const Point star[]={{72,10},{77,25},{91,30},{77,35},{72,49},{67,35},{52,30},{67,25}};
    moon.AddPolygon(star,8);
    g.TranslateTransform(float(size+2),0.f);
    g.ScaleTransform(unit,unit);
    edge.SetWidth(edge.GetWidth()/unit);
    g.DrawPath(&edge,&moon);
    g.FillPath(&light,&moon);
}

// Bake the dial and its moving pin at the destination size. Only the
// pin's screen position changes while the clock runs.
int Orbit(int size) { return (size+1)/3; }
int PinRadius(int size) { return std::max(2,size/18+1); }
void WatchArt(Graphics& g,int size) {
    const int cx=1+size/2, cy=1+size*57/100, r=Orbit(size);
    const int band=std::max(2,(size+8)/16), tick=std::max(1,size/24);
    SolidBrush dark(Color(255,4,12,19)), light(Color::White);
    const int outer=r+band/2, inner=outer-band;
    GraphicsPath face(FillModeAlternate);
    face.AddEllipse(cx-outer,cy-outer,2*outer,2*outer);
    face.AddEllipse(cx-inner,cy-inner,2*inner,2*inner);
    face.AddRectangle(Rect(cx-2*band,1+size/16,4*band,band+(size>=40)));
    if (size>=40) {
        const int bx=cx+(outer+2*band)*7/10, by=cy-(outer+2*band)*7/10;
        const Point key[]={{bx-band,by},{bx,by-band},{bx+2*band,by+band},{bx+band,by+2*band}};
        face.AddPolygon(key,4);
    }
    SolidBrush glass(Color(102,6,16,24));
    g.FillEllipse(&glass,cx-outer,cy-outer,2*outer,2*outer);
    Pen keyline(Color(230,4,12,19),2.f);
    g.DrawPath(&keyline,&face);
    g.FillPath(&light,&face);
    for (int i=0;i<12;++i) {
        if (i%3 && size<40) continue;
        const float rad=i*3.14159265f/6.f;
        const int px=cx+int(std::round((inner-2*tick)*std::cos(rad)));
        const int py=cy+int(std::round((inner-2*tick)*std::sin(rad)));
        const int w=i%6==0?2*tick:tick, h=i%6==3?2*tick:tick;
        g.FillRectangle(&light,px-w/2,py-h/2,w,h);
    }
    const int d=2*PinRadius(size)+1, inset=std::max(1,size/80);
    g.FillEllipse(&dark,1,size+2,d,d);
    g.FillEllipse(&light,1+inset,size+2+inset,d-2*inset,d-2*inset);
}
using Art=void(*)(Graphics&,int);
bool Bake(BYTE* data,int w,int h,int size,Art draw) {
    XhairGdiplusInit();
    XhairGdiBorrow borrow;
    if (!borrow.live) return false;
    Bitmap bmp(w,h,w*4,PixelFormat32bppARGB,data);
    Graphics g(&bmp);
    if (g.GetLastStatus()!=Ok || g.Clear(Color(0,255,255,255))!=Ok) return false;
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    draw(g,size);
    g.Flush(FlushIntentionSync);
    return g.GetLastStatus()==Ok;
}
bool Upload(int id,BYTE* data,int w,int h,bool native) {
    for (auto p=data;p!=data+w*h*4;p+=4) std::swap(p[0],p[2]);
    __try {
        SurfSetTextureRGBA(id,data,w,h,native?0:1);
    } __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
    int wide,tall;
    return SurfTryTextureSize(id,&wide,&tall) && wide==w && tall==h;
}

// A Surface texture ID keeps its backing size for its entire lifetime.
struct Atlas {
    void* surface=nullptr;
    int id=-1,epoch=-1,size=0;
    bool ready=false;
    DWORD lastUse=0, missedAt=0;
    bool missed=false, cooling=false;
};
Atlas* Prepare(Atlas& a,int w,int h,int size,Art draw=DigitArt) {
    if (!g_surf || SurfUiFontsHeld()) return nullptr;
    const int current=SurfUiFontEpoch();
    if (a.surface==g_surf && a.epoch==current && a.size==size) return a.ready ? &a : nullptr;
    if (a.surface!=g_surf) a.id=-1;
    a.surface=g_surf;
    a.epoch=current;
    a.size=size;
    a.ready=false;
    a.missed=a.cooling=false;
    const auto factory=SurfFindRgbaTextureFactory();
    if (!factory.create) return nullptr;
    std::unique_ptr<BYTE[]> pixels(new(std::nothrow) BYTE[w*h*4]);
    if (!pixels || !Bake(pixels.get(),w,h,size,draw)) return nullptr;
    if (a.id<0) a.id=factory.create(factory.surface,true);
    a.ready=a.id>=0 && Upload(a.id,pixels.get(),w,h,size!=0);
    return a.ready ? &a : nullptr;
}
Atlas* Texture() {
    static Atlas decor;
    return Prepare(decor,width,height,0,DecorArt);
}

// The game can point-sample procedural textures regardless of hwFilter.
// Cache a native-size atlas per requested height. Large sizes share a fixed
// pool: don't replace a live readout or re-upload on every Paint.
template<int N>
Atlas* LargeDigits(Atlas (&pool)[N],int w,int h) {
    const DWORD now=GetTickCount();
    const int current=SurfUiFontEpoch();
    Atlas* slot=nullptr;
    DWORD oldest=500;
    for (auto& a:pool) {
        if (a.size==h) { slot=&a; break; }
        const DWORD age=a.surface==g_surf && a.epoch==current ? now-a.lastUse : MAXDWORD;
        if (age>oldest) { slot=&a; oldest=age; }
    }
    if (!slot) return nullptr;
    slot->lastUse=now;
    return Prepare(*slot,w,w/2,h);
}
Atlas* DigitTexture(int h,int w) {
    static Atlas compact[47],medium[8],large[2];
    if (w<=256) return Prepare(compact[h],w,w/2,h);
    if (w==512) return LargeDigits(medium,w,h);
    return LargeDigits(large,w,h);
}
void Colorize(COLORREF c,int a) {
    SurfColor(GetRValue(c),GetGValue(c),GetBValue(c),a);
}
bool Draw(Atlas* atlas, RectPx r,int x,int y,int w,int h,COLORREF c,int a,int tw=width,int th=height) {
    // A caller may reuse this atlas for several glyphs or corners in one pass.
    if (!atlas || !atlas->ready) return false;
    if (atlas->cooling && GetTickCount()-atlas->missedAt < 250u) return false;
    Colorize(c,a);
    // DrawTexturedSubRect maps [0,1] between the two outer texel centres.
    // Undo that inset once so a 1:1 screen pixel lands at the texel centre.
    const auto faults=g_surfTextureDrawFaults;
    if (SurfDrawTexturedUv(x,y,x+w,y+h,atlas->id,(r.x-.5f)/(tw-1),(r.y-.5f)/(th-1),
            (r.x+r.w-.5f)/(tw-1),(r.y+r.h-.5f)/(th-1))) {
        atlas->missed=atlas->cooling=false;
        return true;
    }
    // A texture exception retires this raster until its next rebuild. Missing
    // drawing context is transient: retry once, then probe at most 4 times/s.
    if (g_surfTextureDrawFaults!=faults) atlas->ready=false;
    else {
        atlas->cooling=atlas->missed;
        atlas->missed=true;
        atlas->missedAt=GetTickCount();
    }
    return false;
}
Atlas* BossTexture() {
    static Atlas boss;
    return Prepare(boss,512,256,0,boss_art::Atlas);
}
RectPx BossTile(BossMark mark,int size) {
    int y=1, side=0;
    for (int candidate:boss_art::sizes) {
        if (side && size<=(side+candidate)/2) break;
        y+=side ? side+2 : 0;
        side=candidate;
    }
    return {1+int(mark)*(side+2),y,side,side};
}
int Index(wchar_t c) {
    if (c>=L'0' && c<=L'9') return c-L'0';
    auto token=wcschr(alphabet+10,c);
    return token ? int(token-alphabet) : -1;
}
} // namespace

int DigitsWidth(int h,const wchar_t* text) {
    int w=0;
    for (auto p=text;*p;++p) {
        const int i=Index(*p);
        if (i<0) return 0;
        w+=Step(i,h);
    }
    return w;
}
bool Digits(int x,int y,int h,COLORREF ink,const wchar_t* text,int alpha) {
    if (h<8 || h>192 || !DigitsWidth(h,text)) return false;
    const int tw=h<=22?128:h<47?256:h<96?512:1024;
    auto* atlas=DigitTexture(h,tw);
    if (!atlas) return false;
    for (auto p=text;*p;++p) {
        const int i=Index(*p);
        const int w=Step(i,h);
        if (*p!=L' ' && !Draw(atlas,Glyph(i,h),x,y,w,h,ink,alpha,tw,tw/2)) return false;
        x+=w;
    }
    return true;
}
bool Icon(Mark mark,int x,int y,int size,COLORREF ink,int alpha) {
    auto* atlas=Texture();
    return Draw(atlas,Badge(mark,size),x,y,size,size,ink,alpha);
}
bool Emblem(Stamp kind,int x,int y,int size,COLORREF ink) {
    auto* atlas=Texture();
    return Draw(atlas,StampTile(kind,size),x,y,size,size,ink,255);
}
bool ClockIcon(bool night,int x,int y,int size,COLORREF ink) {
    if (size<20 || size>510) return false;
    static Atlas normal,large;
    const int side=size<=126 ? 128 : 512;
    auto* atlas=Prepare(side==128 ? normal : large,2*side,side,size,ClockArt);
    return Draw(atlas,{night ? size+3 : 1,1,size,size},x,y,size,size,ink,255,2*side,side);
}
bool BossIcon(BossMark mark,int x,int y,int size,COLORREF ink,int alpha) {
    auto* atlas=BossTexture();
    return Draw(atlas,BossTile(mark,size),x,y,size,size,ink,alpha,512,256);
}
void BossBanner(int x,int y,int w,int h,int alpha) {
    auto* atlas=BossTexture();
    if (Draw(atlas,BossTile(BossMark::Band,70),x,y,w,h,RGB(255,255,255),alpha,512,256)) return;
    SurfColor(9,14,23,106*alpha/255);
    SurfFill(x,y,x+w,y+h);
}
void WitchFrame(int x,int y,int w,int h,int corner) {
    auto* atlas=BossTexture();
    const int c=std::min({corner,(w-1)/2,(h-1)/2});
    SurfColor(9,14,23,106);
    if (!atlas || c<2) { SurfFill(x,y,x+w,y+h); return; }
    SurfFill(x+c,y,x+w-c,y+h);
    SurfFill(x,y+c,x+c,y+h-c);
    SurfFill(x+w-c,y+c,x+w,y+h-c);
    const auto tile=BossTile(BossMark::Corner,c*2);
    const int d=tile.w/2-1;
    for (int b:{0,1}) for (int r:{0,1}) {
        const RectPx part{tile.x+r*(tile.w-d),tile.y+b*(tile.h-d),d,d};
        Draw(atlas,part,x+r*(w-c),y+b*(h-c),c,c,RGB(255,255,255),255,512,256);
    }
}
bool AmmoRound(Round kind,int x,int y,int size) {
    // 28 layout units at up to 2x HUD scale and 2x resolution scale.
    if (size<16 || size>112) return false;
    static Atlas normal,large;
    const int side=size<=62 ? 64 : 128;
    auto* atlas=Prepare(side==64 ? normal : large,2*side,side,size,upgrade_art::BakePair);
    return Draw(atlas,{1+int(kind)*(size+2),1,size,size},x,y,size,size,
        RGB(255,255,255),255,2*side,side);
}
bool LaserSight(int x,int y,int size) {
    // The weapon and the chapter notice can be on screen at different scales.
    // Retain both native rasters and keep each Surface ID at its original size.
    struct Pair { Atlas slot[2]; int last=0; };
    static Pair compact,large;
    const int side=size<=62?64:256;
    Pair& cache=side==64?compact:large;
    if (cache.slot[cache.last].size!=size) cache.last^=1;
    auto* atlas=Prepare(cache.slot[cache.last],side,side,size,LaserArt);
    return Draw(atlas,{1,1,size,size},x,y,size,size,RGB(255,255,255),255,side,side);
}
bool Stopwatch(int x,int y,int size,COLORREF ink,float angle) {
    static Atlas normal,large;
    const int radius=PinRadius(size), d=2*radius+1;
    const int side=size+d+3<=256 ? 256 : 512;
    if (size+d+3>side) return false;
    auto* atlas=Prepare(side==256?normal:large,side,side,size,WatchArt);
    if (!Draw(atlas,{1,1,size,size},x,y,size,size,ink,255,side,side)) return false;
    const int px=x+size/2+int(std::round(std::sin(angle)*Orbit(size)));
    const int py=y+size*57/100-int(std::round(std::cos(angle)*Orbit(size)));
    return Draw(atlas,{1,size+2,d,d},px-radius,py-radius,d,d,RGB(255,253,235),255,side,side);
}
void Tachometer(int x,int y,int w,int h,int speed,COLORREF ink) {
    auto* atlas=Texture();
    const int amount=std::clamp(speed,0,400);
    const int lit=(w*amount+200)/400;
    if (!Draw(atlas,tach,x,y,w,h,RGB(123,152,176),140)) {
        Meter(x,y+h-2,w,2,amount/400.f,ink);
        return;
    }
    if (lit>0) {
        RectPx part=tach;
        part.w=std::max(1,(tach.w*amount+200)/400);
        Draw(atlas,part,x,y,lit,h,ink,255);
    }
}
void Wash(int x,int y,int w,int h,COLORREF ink,int alpha) {
    if (w<=0 || h<=0 || alpha<=0) return;
    auto* atlas=Texture();
    if (Draw(atlas,washMask,x,y,w,h,ink,alpha)) return;
    Colorize(ink,alpha*2/3);
    SurfFill(x,y,x+w,y+h);
}
void Plate(int x,int y,int w,int h,COLORREF accent,int alpha) {
    if (w<=0 || h<=0 || alpha<=0) return;
    auto* atlas=Texture();
    const int aw=std::min(w,std::clamp(h,26,100));
    if (Draw(atlas,panel,x,y,w,h,RGB(255,255,255),alpha)) {
        Draw(atlas,accentEdge,x,y,aw,h,accent,std::min(240,alpha*2));
        return;
    }
    SurfColor(9,18,27,alpha);
    SurfFill(x,y,x+w,y+h);
    Colorize(accent,std::min(240,alpha*2));
    SurfFill(x,y+h/6,x+std::min(w,2),y+h-h/6);
}
void Meter(int x,int y,int w,int h,float fraction,COLORREF color,int alpha) {
    if (w<=0 || h<=0 || alpha<=0) return;
    int fill=int(std::clamp(fraction,0.f,1.f)*w+.5f);
    auto* atlas=Texture();
    if (Draw(atlas,track,x,y,w,h,RGB(255,255,255),alpha)) {
        if (fill) Draw(atlas,energy,x,y,fill,h,color,alpha);
        return;
    }
    SurfColor(21,32,42,alpha*3/4);
    SurfFill(x,y,x+w,y+h);
    if (fill) { Colorize(color,alpha); SurfFill(x,y,x+fill,y+h); }
}
bool LastLife(int cx,int cy,int radius,int alpha) {
    auto* atlas=Texture();
    return Draw(atlas,lastLife,cx-radius,cy-radius,2*radius,2*radius,RGB(255,255,255),alpha);
}
void PrismFrame(int x,int y,int w,int h,int alpha,COLORREF eventColor) {
    if (alpha<=8) return;
    auto* atlas=Texture();
    if (Draw(atlas,prism,x,y,w,h,RGB(255,255,255),alpha))
        alpha=alpha*std::max(0,220-alpha)/220;
    if (alpha) {
        Colorize(eventColor,alpha);
        SurfOutline(x,y,x+w,y+h);
    }
}
void Ribbon(int x,int y,int w,int h,int alpha) {
    auto* atlas=Texture();
    if (Draw(atlas,ribbon,x,y,w,h,RGB(255,255,255),alpha)) return;
    SurfColor(8,11,18,alpha);
    SurfFill(x,y,x+w,y+h);
}
void Arc(int cx,int cy,int radius,int side,float position,bool tail,COLORREF ink) {
    constexpr float rad=3.14159265f/180.f;
    auto* atlas=Texture();
    const float f=std::clamp(position,0.f,1.f);
    const bool vertical=side>=2;
    const int reach=(radius*72+38)/76;
    const int nearEdge=(radius*30+38)/76, farEdge=(radius*80+38)/76;
    const int cross=side==0 || side==3 ? nearEdge : -farEdge;
    const int depth=farEdge-nearEdge;
    auto strip=[&](int begin,int end,int alpha,COLORREF tint) {
        if (begin>=end) return true;
        auto tile=arcs[side];
        int& offset=vertical ? tile.y : tile.x;
        int& extent=vertical ? tile.h : tile.w;
        const int start=(begin*extent+reach)/(reach*2);
        offset+=start;
        extent=std::max(1,(end*extent+reach)/(reach*2)-start);
        return vertical
            ? Draw(atlas,tile,cx+cross,cy-reach+begin,depth,end-begin,tint,alpha)
            : Draw(atlas,tile,cx-reach+begin,cy+cross,end-begin,depth,tint,alpha);
    };
    const float a=arcStart[side]*rad, span=126*rad;
    if (!atlas || !strip(0,reach*2,158,RGB(87,109,132))) {
        SurfDrawArc(cx,cy,radius,a,a+span,24,40,50,70,90);
        if (tail ? f<1.f : f>0.f)
            SurfDrawArc(cx,cy,radius,tail?a+span*f:a,tail?a+span:a+span*f,28,
                GetRValue(ink),GetGValue(ink),GetBValue(ink),235);
        return;
    }
    // Each orientation is monotone on its long axis. Clip the tile at the
    // angular frontier instead of stamping dozens of dots around the reticle.
    const bool reversed=side==0 || side==2;
    const int at=f<=0.f ? 0 : f>=1.f ? reach*2 : reach-int(std::round(radius*std::cos((27.f+126.f*f)*rad)));
    const int cut=reversed ? reach*2-at : at;
    if (tail==reversed) strip(0,cut,250,ink);
    else strip(cut,reach*2,250,ink);
}
void Funnel(int x,int y,int w,int h,float remaining,COLORREF color,int alpha) {
    auto* atlas=Texture();
    const float f=std::clamp(remaining,0.f,1.f);
    const int lit=int(h*f+.5f);
    if (Draw(atlas,funnel,x,y,w,h,RGB(19,29,42),alpha)) {
        if (lit>0) {
            RectPx part=funnel;
            part.h=std::max(1,int(part.h*f+.5f));
            part.y+=funnel.h-part.h;
            Draw(atlas,part,x,y+h-lit,w,lit,color,alpha);
        }
    } else {
        Meter(x,y+h-3,w,3,f,color,alpha);
    }
    Colorize(color,alpha);
    SurfFill(x,y,x+w,y+std::max(1,h/20));
}
void Magazine(int x,int y,int cell,int step,int colGap,int cells,int lit,COLORREF color) {
    auto* atlas=Texture();
    // Up to five columns. Draw occupied and spent sections as atlas strips.
    for (int first=0;first<cells;first+=10) {
        auto strip=[&](int start,int n,bool live) {
            if (n<=0) return;
            const int top=y+start*step;
            RectPx part=live ? rounds : spent;
            part.h=n*pitch;
            const auto tint=live ? color : RGB(255,255,255);
            if (Draw(atlas,part,x,top,cell,n*step,tint,255)) return;
            Colorize(live ? color : RGB(73,94,110),live ? 255 : 185);
            for (int i=0;i<n;++i)
                SurfFill(x,top+i*step,x+cell,top+i*step+cell);
        };
        int n=std::min(10,cells-first);
        int filled=std::clamp(lit-first,0,n);
        strip(0,filled,true);
        strip(filled,n-filled,false);
        x+=cell+colGap;
    }
}
} // namespace skfinish
