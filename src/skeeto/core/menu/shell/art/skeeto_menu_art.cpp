#include "menu/shell/art/skeeto_menu_art.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include <memory>

namespace skmenuart {
namespace {
using namespace Gdiplus;
constexpr int width=2048, height=512;
float bakedScale=0;
int bakedTall=0;

// The backing texture is point-sampled. Keep each slot at its fixed origin,
// but rasterize the vector paths into the pixel footprint used by the menu.
Tile Raster(Tile t) {
    auto px=[](int n){ return int(n*bakedScale+.5f); };
    int w=px(t.w),h=px(t.h);
    const int rowHeight=std::clamp(bakedTall,px(17),px(24));
    const int footerHeight=std::max(14,px(23));
    if (t.y==logo.y) {
        if (t.x==logo.x) w=h=px(42);
        else if (t.x==wordmark.x) { w=px(112); h=px(25); }
        else if (t.x==next.x) w=h=px(20);
        else if (t.x==arrow.x) w=h=std::max(14,px(21));
        else if (t.x==cap.x) { h=px(26); w=h*7/6; }
        else if (t==dot) w=h=std::min(px(18),bakedTall)*10/18;
        else if (t==switchRail) { h=std::min(px(18),bakedTall); w=h*32/18; }
        else if (t==keyWide) h=footerHeight;
    } else if (t.y==Number(0).y || t==footerZero) {
        const int keyHeight=t==footerZero?footerHeight:t.x>=RowNumber(0).x?rowHeight:px(26);
        h=keyHeight*4/5;
        w=(h*4+2)/5;
    } else if (t==rowCap || t==pressed || t==footerCap) {
        h=t==footerCap?footerHeight:rowHeight;
        w=h*7/6;
    } else if (t==pagerCap) {
        w=h=std::max(14,px(21));
    } else if (t==focus) {
        w=px(600)-px(12);
        h=std::min(2*t.h,bakedTall+2);
    } else if (t==band || t==searchBand) {
        w=px(600)-px(24);
        h=px(43);
    }
    return {2*t.x,2*t.y,w,h};
}

void Wordmark(Graphics& g) {
    // Custom slanted capitals with a clipped shoulder matching the monogram.
    SolidBrush ink(Color::White);
    Matrix italic(1,0,-.18f,1,5,2);
    g.MultiplyTransform(&italic);
    auto shape=[&](std::initializer_list<Point> points) {
        g.FillPolygon(&ink,points.begin(),int(points.size()));
    };
    shape({{4,0},{18,0},{18,5},{6,5},{6,9},{18,9},{18,20},{14,24},{0,24},{0,19},{12,19},{12,14},{0,14},{0,4}});
    shape({{21,0},{27,0},{27,10},{34,0},{41,0},{32,11},{41,24},{34,24},{27,14},{27,24},{21,24}});
    for (int i:{42,62}) {
        g.FillRectangle(&ink,i,0,17,5);
        g.FillRectangle(&ink,i,5,6,14);
        g.FillRectangle(&ink,i+5,9,10,5);
        g.FillRectangle(&ink,i,19,17,5);
    }
    g.FillRectangle(&ink,81,0,18,5);
    g.FillRectangle(&ink,87,5,6,19);
    GraphicsPath ring(FillModeAlternate);
    Point outside[]={{105,0},{119,0},{119,20},{115,24},{101,24},{101,4}};
    ring.AddPolygon(outside,6);
    ring.AddRectangle(Rect(107,5,6,14));
    g.FillPath(&ink,&ring);
}

void Numeral(Graphics& g,int i) {
    // Tabular figures for the keycaps and the page counter.
    Pen pen(Color::White,3.f);
    pen.SetLineJoin(LineJoinRound);
    pen.SetLineCap(LineCapSquare,LineCapSquare,DashCapFlat);
    GraphicsPath p;
    auto loop=[&](int top,int bottom) {
        p.AddArc(4,top,8,6,180,180);
        p.AddArc(4,bottom-6,8,6,0,180);
        p.CloseFigure();
    };
    switch(i) {
    case 0: loop(3,17); break;
    case 1: p.AddLine(5,6,9,3); p.AddLine(9,3,9,17); break;
    case 2: p.AddBezier(4,6,4,1,12,2,12,6); p.AddBezier(12,6,12,10,4,12,4,17); p.AddLine(4,17,12,17); break;
    case 3: p.AddLine(4,3,12,3); p.AddLine(12,3,7,9); p.AddBezier(7,9,15,8,14,20,4,16); break;
    case 4: p.AddLine(8,3,3,13); p.AddLine(3,13,13,13); p.StartFigure(); p.AddLine(11,9,11,17); break;
    case 5: p.AddLine(12,3,5,3); p.AddLine(5,3,4,10); p.AddBezier(4,10,14,5,15,20,4,16); break;
    case 6: loop(9,17); p.StartFigure(); p.AddBezier(4,13,4,6,5,3,11,3); break;
    case 7: p.AddLine(4,3,12,3); p.AddLine(12,3,6,17); break;
    case 8: loop(3,10); loop(10,17); break;
    case 9: loop(3,11); p.StartFigure(); p.AddBezier(12,7,12,14,11,17,5,17); break;
    }
    g.DrawPath(&pen,&p);
}

void Key(Graphics& g,int w) {
    Point corners[]={{4,1},{w-1,1},{w-1,20},{w-4,23},{1,23},{1,4}};
    SolidBrush fill(Color(39,255,255,255));
    Pen pen(Color(148,255,255,255),1.2f);
    g.FillPolygon(&fill,corners,6);
    g.DrawPolygon(&pen,corners,6);
}

void Band(Graphics& g,Tile t) {
    LinearGradientBrush fade(Point(0,0),Point(t.w,0),Color::White,Color::White);
    const bool active=t.y==focus.y;
    const bool footer=t.y==deck.y;
    const int a=active?74:footer?36:22;
    Color colors[]={Color(a,255,255,255),Color(a/2,255,255,255),Color(2,255,255,255)};
    REAL stops[]={0,.37f,1};
    fade.SetInterpolationColors(colors,stops,3);
    g.FillRectangle(&fade,0,0,t.w,t.h);
    SolidBrush edge(Color(active?252:footer?76:25,255,255,255));
    if (active) {
        g.FillRectangle(&edge,0,0,3,t.h);
        for (int i=0;i<3;++i) {
            Point p[]={{580+5*i,2},{583+5*i,2},{579+5*i,9},{576+5*i,9}};
            g.FillPolygon(&edge,p,4);
        }
    } else g.FillRectangle(&edge,0,footer?0:t.h-1,t.w,1);
}

} // namespace

void DuskTheme(Gdiplus::Graphics& g,Tile t) {
    if (t.y==skyline.y) Masthead(g);
    else if (t.y!=grain.y) Band(g,t);
    else {
        SolidBrush ink(Color::White);
        GraphicsPath dots;
        for (int y=2;y<80;y+=5) for (int x=4;x<384;x+=5) {
            const float r=1.7f*(x/384.f)*(y/80.f);
            if (r>.25f) dots.AddEllipse(x-r,y-r,2*r,2*r);
        }
        g.FillPath(&ink,&dots);
    }
}

namespace {
bool Bake(BYTE* data,const Theme& theme) {
    XhairGdiplusInit();
    XhairGdiBorrow borrow;
    if (!borrow.live) return false;
    Bitmap bmp(width,height,4*width,PixelFormat32bppARGB,data);
    if (bmp.GetLastStatus()!=Ok) return false;
    Graphics g(&bmp);
    if (g.GetLastStatus()!=Ok || g.Clear(Color(0,0,0,0))!=Ok) return false;
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    auto tile=[&](Tile t,auto paint) {
        auto s=g.Save();
        const auto r=Raster(t);
        g.SetClip(Rect(r.x,r.y,r.w,r.h));
        g.TranslateTransform(float(r.x),float(r.y));
        g.ScaleTransform(float(r.w)/t.w,float(r.h)/t.h);
        paint();
        g.Restore(s);
    };
    for (Tile t:{skyline,band,focus,deck,grain}) tile(t,[&]{
        theme.paint(g,t);
        if (theme.illustrated || t.y!=skyline.y) return;
        const COLORREF c=theme.body;
        const Color ink(250,GetRValue(c),GetGValue(c),GetBValue(c));
        const Color clear(0,ink.GetR(),ink.GetG(),ink.GetB());
        LinearGradientBrush scrim(Point(214,0),Point(464,0),clear,clear);
        Color colors[]={clear,ink,clear};
        REAL stops[]={0,.45f,1};
        scrim.SetInterpolationColors(colors,stops,3);
        g.FillRectangle(&scrim,214,0,250,t.h);
    });
    for (int i=Vision;i<=Generic;++i) tile(Icon(i),[&]{ Symbol(g,i); });
    for (int i=0;i<=9;++i) {
        tile(Number(i),[&]{ Numeral(g,i); });
        tile(RowNumber(i),[&]{ Numeral(g,i); });
    }
    tile(footerZero,[&]{ Numeral(g,0); });
    for (Tile t:{cap,rowCap,footerCap,pagerCap,keyWide}) tile(t,[&]{
        if (theme.illustrated) theme.paint(g,t==keyWide?keyWide:cap);
        else Key(g,t.w);
    });
    if (theme.illustrated) {
        for (Tile t:{searchBand,wordmark,logo,pressed,arrow,next,dot,switchRail,spark,trail})
            tile(t,[&]{ theme.paint(g,t); });
        g.Flush(FlushIntentionSync);
        return g.GetLastStatus()==Ok;
    }
    tile(wordmark,[&]{ Wordmark(g); });
    tile(logo,[&]{ Monogram(g,theme); });
    Pen pen(Color::White,2.f);
    pen.SetLineJoin(LineJoinRound);
    for (Tile t:{arrow,next}) tile(t,[&] {
        Point v[]={{9,5},{16,12},{9,19}};
        if (t.x==arrow.x) {
            for (auto& p:v) p.X+=3;
            g.DrawLine(&pen,4,12,19,12);
        }
        g.DrawLines(&pen,v,3);
    });
    SolidBrush ink(Color::White);
    tile(dot,[&]{ g.FillEllipse(&ink,0,0,12,12); });
    tile(switchRail,[&] {
        GraphicsPath pill;
        pill.AddArc(1,1,16,16,90,180);
        pill.AddArc(15,1,16,16,270,180);
        pill.CloseFigure();
        SolidBrush wash(Color(54,255,255,255));
        g.FillPath(&wash,&pill);
        g.DrawPath(&pen,&pill);
    });
    g.Flush(FlushIntentionSync);
    return g.GetLastStatus()==Ok;
}

bool Upload(int id,BYTE* bytes) {
    for (BYTE* p=bytes;p!=bytes+width*height*4;p+=4) std::swap(p[0],p[2]);
    __try {
        SurfSetTextureRGBA(id,bytes,width,height,1);
    } __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
    int w,h;
    return SurfTryTextureSize(id,&w,&h)&&w==width&&h==height;
}
} // namespace

const Theme* Acquire(int selection,float scale,int& id,int fontTall) {
    if (selection<=0 || selection>lastTheme || !fontTall || !g_surf || SurfUiFontsHeld()) return nullptr;
    // A single Surface ID across all styles and menu sizes. Paint only replaces
    // the image on theme, scale, font size or resource epoch changes.
    static void* surface=nullptr;
    static int epoch=-1,texture=-1,last=0;
    static bool ready=false;
    const int current=SurfUiFontEpoch();
    const Theme& theme=themes[selection];
    if (surface!=g_surf || epoch!=current || last!=selection || bakedScale!=scale || bakedTall!=fontTall) {
        bakedScale=scale;
        bakedTall=fontTall;
        if (surface!=g_surf) texture=-1;
        surface=g_surf;
        epoch=current;
        last=selection;
        ready=false;
        const auto factory=SurfFindRgbaTextureFactory();
        if (!factory.create) return nullptr;
        std::unique_ptr<BYTE[]> bytes(new(std::nothrow) BYTE[width*height*4]);
        if (!bytes || !Bake(bytes.get(),theme)) return nullptr;
        if (texture<0) texture=factory.create(factory.surface,true);
        ready=texture>=0 && Upload(texture,bytes.get());
    }
    id=texture;
    return ready?&theme:nullptr;
}

static bool StampRegion(int id,Tile tex,int x,int y,int w,int h,bool flip=false) {
    const float u=(tex.x-.5f)/(width-1),v=(tex.y-.5f)/(height-1);
    const float r=(tex.x+tex.w-.5f)/(width-1),b=(tex.y+tex.h-.5f)/(height-1);
    return SurfDrawTexturedUv(x,y,x+w,y+h,id,flip?r:u,v,flip?u:r,b);
}

bool Stamp(int id,Tile t,int x,int y,int w,int h,COLORREF color,int alpha,bool flip) {
    SurfColor(GetRValue(color),GetGValue(color),GetBValue(color),alpha);
    return StampRegion(id,Raster(t),x,y,w,h,flip);
}

bool StampPanel(int id,Tile t,int x,int y,int w,int h,int alpha) {
    SurfColor(255,255,255,alpha);
    const Tile tex=Raster(t);
    if (w<=tex.w) return StampRegion(id,tex,x,y,w,h);

    // All three compositions keep the field behind the title / caption
    // stretchable. Wide translations must not displace the icon frames.
    const int a=tex.w*37/100,b=tex.w*45/100;
    const int extra=w-tex.w;
    return StampRegion(id,{tex.x,tex.y,a,tex.h},x,y,a,h)
        && StampRegion(id,{tex.x+a,tex.y,b-a,tex.h},x+a,y,b-a+extra,h)
        && StampRegion(id,{tex.x+b,tex.y,tex.w-b,tex.h},x+b+extra,y,tex.w-b,h);
}
} // namespace skmenuart
