#include "hud/shared/skeeto_hud_finish.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include <algorithm>
#include <cmath>
#include <memory>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace skfinish {
namespace {
using namespace Gdiplus;
constexpr int width=1024, height=512;
struct RectPx { int x,y,w,h; };
constexpr RectPx panel{4,220,512,96}, accentEdge{520,220,132,96};
constexpr RectPx track{4,322,256,28}, energy{268,322,256,28};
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

// Short chamfers, closed counters and diagonal cuts distinguish the digits at
// low resolutions. Punctuation shares the same cap height and baseline.
void Figure(Graphics& g,int i,int h) {
    GraphicsPath p(FillModeAlternate);
    auto poly=[&](std::initializer_list<Point> v) { p.AddPolygon(v.begin(),int(v.size())); };
    auto loop=[&](int x,int y,int w,int h,int c) {
        poly({{x+c,y},{x+w-c,y},{x+w,y+c},{x+w,y+h-c},{x+w-c,y+h},{x+c,y+h},{x,y+h-c},{x,y+c}});
    };
    switch (i) {
    case 0:
        loop(6,5,49,82,10); loop(20,18,21,56,4);
        break;
    case 1:
        poly({{10,19},{30,5},{40,5},{40,74},{53,74},{53,87},{11,87},{11,74},{25,74},{25,25},{10,34}});
        break;
    case 2:
        poly({{6,15},{16,5},{45,5},{55,15},{55,39},{20,68},{20,74},{55,74},{55,87},{6,87},{6,61},{41,32},{41,21},{38,18},{23,18},{20,21},{20,30},{6,30}});
        break;
    case 3:
        poly({{6,5},{55,5},{55,19},{36,39},{46,39},{55,48},{55,77},{45,87},{15,87},{6,78},{6,65},{20,65},{20,71},{23,74},{38,74},{41,71},{41,55},{38,52},{19,52},{19,41},{40,18},{6,18}});
        break;
    case 4:
        poly({{26,5},{41,5},{18,54},{34,54},{34,33},{48,33},{48,54},{56,54},{56,67},{48,67},{48,87},{34,87},{34,67},{4,67},{4,54}});
        break;
    case 5:
        poly({{7,5},{55,5},{55,18},{21,18},{21,36},{45,36},{55,46},{55,77},{45,87},{16,87},{6,77},{6,66},{20,66},{20,71},{23,74},{38,74},{41,71},{41,52},{38,49},{7,49}});
        break;
    case 6:
        poly({{6,16},{17,5},{52,5},{52,18},{24,18},{20,22},{20,37},{45,37},{55,47},{55,77},{45,87},{16,87},{6,77}});
        loop(20,50,21,24,3);
        break;
    case 7:
        poly({{6,5},{55,5},{55,20},{29,87},{13,87},{40,18},{6,18}});
        break;
    case 8:
        poly({{7,15},{17,5},{44,5},{54,15},{54,37},{47,44},{55,52},{55,77},{45,87},{16,87},{6,77},{6,52},{14,44},{7,37}});
        loop(21,18,19,20,3); loop(20,51,21,23,3);
        break;
    case 9:
        poly({{55,76},{44,87},{9,87},{9,74},{37,74},{41,70},{41,55},{16,55},{6,45},{6,15},{16,5},{45,5},{55,15}});
        loop(20,18,21,24,3);
        break;
    case 10: loop(6,24,13,14,2); loop(6,59,13,14,2); break;
    case 11: loop(6,73,13,14,2); break;
    case 12: loop(5,41,36,12,1); break;
    case 13: poly({{22,24},{34,24},{34,41},{51,41},{51,53},{34,53},{34,70},{22,70},{22,53},{5,53},{5,41},{22,41}}); break;
    case 14: poly({{23,5},{33,5},{14,87},{4,87}}); break;
    case 15:
        poly({{46,5},{56,5},{15,87},{5,87}});
        loop(6,6,20,31,5); loop(13,13,6,17,2);
        loop(35,55,20,31,5); loop(42,62,6,17,2);
        break;
    }
    if (h>16) {
        Matrix lean(1,0,-.043f,1,1.9f,0);
        p.Transform(&lean);
    }
    Pen edge(Color(248,4,8,14),6.f);
    edge.SetLineJoin(LineJoinRound);
    g.DrawPath(&edge,&p);
    LinearGradientBrush ink(Point(0,5),Point(0,88),Color::White,Color(255,224,236,247));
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
        g.FillPath(&ink,&fire);
        break;
    }
    case Mark::Burst: {
        GraphicsPath star;
        Point v[]={{7,84},{24,59},{5,35},{33,40},{31,7},{55,32},{73,5},{72,37},{105,21},{84,53},{105,61},{77,70},{90,97},{58,80},{48,105},{39,76}};
        star.AddPolygon(v,int(_countof(v)));
        star.AddEllipse(39,42,30,25);
        g.FillPath(&ink,&star);
        break;
    }
    case Mark::Laser:
        g.DrawEllipse(&pen,22,22,68,68);
        g.FillEllipse(&ink,44,44,24,24);
        for (int i=0;i<4;++i) {
            g.DrawLine(&pen,56,6,56,30);
            g.TranslateTransform(56,56); g.RotateTransform(90); g.TranslateTransform(-56,-56);
        }
        break;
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
    // Snap the common cap and baseline to full pixels while retaining the
    // antialiased coverage of the diagonals and counters.
    const float top=std::round(5.f*h/glyphH);
    const float sy=(std::round(87.f*h/glyphH)-top)/82.f;
    for (int i=0;i<16;++i) {
        const auto s=g.Save();
        const auto tile=Glyph(i,h);
        const bool hint=h<=16 && i<10;
        const float sx=hint ? (tile.w-2)/49.f : REAL(tile.w)/advance[i];
        g.TranslateTransform(tile.x+(hint?1.f-6.f*sx:0.f),tile.y+top-5.f*sy);
        g.ScaleTransform(sx,sy);
        Figure(g,i,h);
        g.Restore(s);
    }
}
void DecorArt(Graphics& g) {
    Materials(g);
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
bool Bake(BYTE* data,int w,int h,int digitH) {
    XhairGdiplusInit();
    XhairGdiBorrow borrow;
    if (!borrow.live) return false;
    Bitmap bmp(w,h,w*4,PixelFormat32bppARGB,data);
    Graphics g(&bmp);
    if (g.GetLastStatus()!=Ok || g.Clear(Color(0,255,255,255))!=Ok) return false;
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    if (digitH) DigitArt(g,digitH);
    else DecorArt(g);
    g.Flush(FlushIntentionSync);
    return g.GetLastStatus()==Ok;
}
bool Upload(int id,BYTE* data,int w,int h,bool digits) {
    for (auto p=data;p!=data+w*h*4;p+=4) std::swap(p[0],p[2]);
    __try {
        SurfSetTextureRGBA(id,data,w,h,digits?0:1);
    } __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
    int wide,tall;
    return SurfTryTextureSize(id,&wide,&tall) && wide==w && tall==h;
}

// A Surface texture ID keeps its backing size for its entire lifetime.
struct Atlas {
    void* surface=nullptr;
    int id=-1,epoch=-1,digitH=0;
    bool ready=false;
    DWORD lastUse=0;
};
int Prepare(Atlas& a,int w,int h,int digitH) {
    if (!g_surf || SurfUiFontsHeld()) return -1;
    const int current=SurfUiFontEpoch();
    if (a.surface==g_surf && a.epoch==current && a.digitH==digitH) return a.ready?a.id:-1;
    if (a.surface!=g_surf) a.id=-1;
    a.surface=g_surf;
    a.epoch=current;
    a.digitH=digitH;
    a.ready=false;
    const auto factory=SurfFindRgbaTextureFactory();
    if (!factory.create) return -1;
    std::unique_ptr<BYTE[]> pixels(new(std::nothrow) BYTE[w*h*4]);
    if (!pixels || !Bake(pixels.get(),w,h,digitH)) return -1;
    if (a.id<0) a.id=factory.create(factory.surface,true);
    a.ready=a.id>=0 && Upload(a.id,pixels.get(),w,h,digitH!=0);
    return a.ready?a.id:-1;
}
int Texture() {
    static Atlas decor;
    return Prepare(decor,width,height,0);
}

// The game can point-sample procedural textures regardless of hwFilter.
// Cache a native-size atlas per requested height. Large sizes share a fixed
// pool: don't replace a live readout or re-upload on every Paint.
template<int N>
int LargeDigits(Atlas (&pool)[N],int w,int h) {
    const DWORD now=GetTickCount();
    const int current=SurfUiFontEpoch();
    Atlas* slot=nullptr;
    DWORD oldest=500;
    for (auto& a:pool) {
        if (a.digitH==h) { slot=&a; break; }
        const DWORD age=a.surface==g_surf && a.epoch==current ? now-a.lastUse : MAXDWORD;
        if (age>oldest) { slot=&a; oldest=age; }
    }
    if (!slot) return -1;
    slot->lastUse=now;
    return Prepare(*slot,w,w/2,h);
}
int DigitTexture(int h,int w) {
    static Atlas compact[47],medium[8],large[2];
    if (w<=256) return Prepare(compact[h],w,w/2,h);
    if (w==512) return LargeDigits(medium,w,h);
    return LargeDigits(large,w,h);
}
void Colorize(COLORREF c,int a) {
    SurfColor(GetRValue(c),GetGValue(c),GetBValue(c),a);
}
bool Draw(int id, RectPx r,int x,int y,int w,int h,COLORREF c,int a,int tw=width,int th=height) {
    Colorize(c,a);
    // DrawTexturedSubRect maps [0,1] between the two outer texel centres.
    // Undo that inset once so a 1:1 screen pixel lands on a texel centre.
    return SurfDrawTexturedUv(x,y,x+w,y+h,id,(r.x-.5f)/(tw-1),(r.y-.5f)/(th-1),
        (r.x+r.w-.5f)/(tw-1),(r.y+r.h-.5f)/(th-1));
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
    const int id=DigitTexture(h,tw);
    if (id<0) return false;
    for (auto p=text;*p;++p) {
        const int i=Index(*p);
        const int w=Step(i,h);
        if (*p!=L' ' && !Draw(id,Glyph(i,h),x,y,w,h,ink,alpha,tw,tw/2)) return false;
        x+=w;
    }
    return true;
}
bool Icon(Mark mark,int x,int y,int size,COLORREF ink,int alpha) {
    const int id=Texture();
    return id>=0 && Draw(id,Badge(mark,size),x,y,size,size,ink,alpha);
}
void Plate(int x,int y,int w,int h,COLORREF accent,int alpha) {
    if (w<=0 || h<=0 || alpha<=0) return;
    const int id=Texture();
    const int aw=std::min(w,std::clamp(h,26,100));
    if (id>=0 && Draw(id,panel,x,y,w,h,RGB(255,255,255),alpha)) {
        Draw(id,accentEdge,x,y,aw,h,accent,std::min(240,alpha*2));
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
    const int id=Texture();
    if (id>=0 && Draw(id,track,x,y,w,h,RGB(255,255,255),alpha)) {
        if (fill) Draw(id,energy,x,y,fill,h,color,alpha);
        return;
    }
    SurfColor(21,32,42,alpha*3/4);
    SurfFill(x,y,x+w,y+h);
    if (fill) { Colorize(color,alpha); SurfFill(x,y,x+fill,y+h); }
}
bool LastLife(int cx,int cy,int radius,int alpha) {
    const int id=Texture();
    return id>=0 && Draw(id,lastLife,cx-radius,cy-radius,2*radius,2*radius,RGB(255,255,255),alpha);
}
void PrismFrame(int x,int y,int w,int h,int alpha,COLORREF eventColor) {
    if (alpha<=8) return;
    const int id=Texture();
    if (id>=0 && Draw(id,prism,x,y,w,h,RGB(255,255,255),alpha))
        alpha=alpha*std::max(0,220-alpha)/220;
    if (alpha) {
        Colorize(eventColor,alpha);
        SurfOutline(x,y,x+w,y+h);
    }
}
void Ribbon(int x,int y,int w,int h,int alpha) {
    const int id=Texture();
    if (id>=0 && Draw(id,ribbon,x,y,w,h,RGB(255,255,255),alpha)) return;
    SurfColor(8,11,18,alpha);
    SurfFill(x,y,x+w,y+h);
}
void Arc(int cx,int cy,int radius,int side,float position,bool tail,COLORREF ink) {
    constexpr float rad=3.14159265f/180.f;
    const int id=Texture();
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
            ? Draw(id,tile,cx+cross,cy-reach+begin,depth,end-begin,tint,alpha)
            : Draw(id,tile,cx-reach+begin,cy+cross,end-begin,depth,tint,alpha);
    };
    const float a=arcStart[side]*rad, span=126*rad;
    if (id<0 || !strip(0,reach*2,158,RGB(87,109,132))) {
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
    const int id=Texture();
    const float f=std::clamp(remaining,0.f,1.f);
    const int lit=int(h*f+.5f);
    if (id>=0 && Draw(id,funnel,x,y,w,h,RGB(19,29,42),alpha)) {
        if (lit>0) {
            RectPx part=funnel;
            part.h=std::max(1,int(part.h*f+.5f));
            part.y+=funnel.h-part.h;
            Draw(id,part,x,y+h-lit,w,lit,color,alpha);
        }
    } else {
        Meter(x,y+h-3,w,3,f,color,alpha);
    }
    Colorize(color,alpha);
    SurfFill(x,y,x+w,y+std::max(1,h/20));
}
void Magazine(int x,int y,int cell,int step,int colGap,int cells,int lit,COLORREF color) {
    const int id=Texture();
    // Up to five columns. Draw occupied and spent sections as atlas strips.
    for (int first=0;first<cells;first+=10) {
        auto strip=[&](int start,int n,bool live) {
            if (n<=0) return;
            const int top=y+start*step;
            RectPx part=live ? rounds : spent;
            part.h=n*pitch;
            const auto tint=live ? color : RGB(255,255,255);
            if (id>=0 && Draw(id,part,x,top,cell,n*step,tint,255)) return;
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
