#include "ui_esc/art/skeeto_esc_atlas.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_atlas_pixels.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "settings/skeeto_escmenu_settings.h"
#include <memory>

namespace skesc::art {
namespace {
using namespace Gdiplus;
constexpr Theme themes[] = {
    {L"AFTERMATH", Aftermath, RGB(253,243,216), RGB(255,194,62), RGB(190,178,155), RGB(27,24,20), RGB(255,143,121), RGB(255,216,121), 0.f,3.25f,.64f},
    {L"SIGNAL", Signal, RGB(255,247,226), RGB(97,255,205), RGB(169,193,193), RGB(7,29,33), RGB(255,149,120), RGB(255,193,78), .14f,3.3f,1.f},
    {L"FROST", Frost, RGB(240,248,255), RGB(146,227,255), RGB(164,185,210), RGB(12,38,67), RGB(255,170,178), RGB(176,235,255), 0.f,2.25f,1.f},
    {L"REGALIA", Regalia, RGB(255,245,219), RGB(255,219,145), RGB(165,188,178), RGB(25,34,30), RGB(255,173,148), RGB(255,221,155), 0.f,2.5f,1.f, RegaliaScene},
    {L"RUSH", Rush, RGB(247,251,255), RGB(212,255,43), RGB(158,177,226), RGB(9,17,46), RGB(255,160,148), RGB(215,255,66), .15f,3.6f,1.f, RushScene},
    {L"BLOOM", Bloom, RGB(255,245,252), RGB(255,197,217), RGB(205,177,214), RGB(61,26,60), RGB(255,168,171), RGB(255,221,221), 0.f,2.65f,1.f, BloomScene}
};
static_assert(_countof(themes)+1 == kEscUiThemeCount);

// Condensed optical figures. Keep the clock and the changing slider values tabular.
void Figure(Graphics& g, int i, const Theme& style) {
    Pen pen(Color(255,255,255,255),style.weight);
    const auto cap = style.weight < 3.f ? LineCapRound : LineCapSquare;
    pen.SetLineCap(cap,cap,DashCapFlat);
    pen.SetLineJoin(LineJoinRound);
    if (style.slant) {
        Matrix shear(1,0,-style.slant,1,style.slant*12,0);
        g.MultiplyTransform(&shear);
    }
    GraphicsPath p;
    auto line=[&](int x, int y, int u, int v) { p.AddLine(x,y,u,v); };
    auto bowl=[&](int y,int h) {
        p.AddArc(4,y,8,7,180,180);
        p.AddArc(4,y+h-7,8,7,0,180);
        p.CloseFigure();
    };
    switch(i) {
    case 0: bowl(3,18); break;
    case 1: line(5,6,9,3); line(9,3,9,21); break;
    case 2:
        p.AddBezier(4,7,4,1,12,1,12,7);
        p.AddBezier(12,7,12,12,4,15,4,21); line(4,21,12,21); break;
    case 3:
        line(4,3,12,3); line(12,3,7,11);
        p.AddBezier(7,11,15,10,14,26,4,20); break;
    case 4: line(9,3,3,15); line(3,15,13,15); p.StartFigure(); line(11,10,11,21); break;
    case 5:
        line(12,3,5,3); line(5,3,4,11);
        p.AddBezier(4,11,15,5,15,26,4,20); break;
    case 6: bowl(11,10); p.StartFigure(); p.AddBezier(4,16,4,6,5,3,11,3); break;
    case 7: line(4,3,12,3); line(12,3,6,21); break;
    case 8: bowl(3,8); bowl(11,10); break;
    case 9: bowl(3,10); p.StartFigure(); p.AddBezier(12,8,12,18,11,21,5,21); break;
    case 10: line(8,8,8,9); p.StartFigure(); line(8,16,8,17); break;
    case 11: line(8,20,8,21); break;
    case 12: line(5,12,11,12); break;
    }
    g.DrawPath(&pen,&p);
}

bool Bake(Atlas& a, BYTE* pixels, float scale) {
    XhairGdiplusInit();
    XhairGdiBorrow borrow;
    if (!borrow.live) return false;
    Bitmap image(a.width,a.height,4*a.width,PixelFormat32bppARGB,pixels);
    if (image.GetLastStatus()!=Ok) return false;
    Graphics g(&image);
    if (g.GetLastStatus()!=Ok) return false;
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    // The illustrated scenes keep their sides at native resolution. Their
    // second shelf folds under the plates instead of widening the sheet.
    const bool illustrated=a.theme->scene!=nullptr;
    const int plate=illustrated?576:400, iconsX=illustrated?576:752, iconsY=illustrated?512:0;
    auto px=[&](int n){return int(n*scale+.5f);};
    auto stamp=[&](Tile t, int w,int h,auto draw) {
        if (t.x+t.w>a.width || t.y+t.h>a.height) return false;
        auto save=g.Save();
        g.SetClip(Rect(t.x,t.y,t.w,t.h));
        g.TranslateTransform(float(t.x),float(t.y));
        g.ScaleTransform(float(t.w)/w,float(t.h)/h);
        draw();
        const bool ok=g.GetLastStatus()==Ok;
        g.Restore(save);
        return ok;
    };
    auto render=[&](Tile& t, int x,int y,int w,int h,auto draw) {
        t={px(x),px(y),px(w),px(h)};
        return stamp(t,w,h,draw);
    };
    const Tile parts[]={
        {plate,4,340,56},{plate,68,340,56},{plate,132,340,56},{plate,196,340,72},
        {plate,276,340,56},{plate,340,illustrated?Scene::bannerWidth:480,56},{plate,402,304,12},{plate,420,304,12},
        {iconsX+6,iconsY+6,20,22},{iconsX+34,iconsY+6,44,44},
        {4,0,illustrated?Scene::sideWidth:384,illustrated?Scene::sideHeight:512},
        {iconsX,iconsY+408,128,32},{iconsX+86,iconsY+4,180,48},{iconsX+186,iconsY+328,80,172},{iconsX+64,iconsY+452,48,48}
    };
    static_assert(_countof(parts)==int(Part::Count));
    const int count=int(illustrated ? Part::Count : Part::Wing);
    for (int i=0;i<count;++i) {
        auto r=parts[i];
        if (!render(a.parts[i],r.x,r.y,r.w,r.h,[&] {
            if (illustrated && Part(i)==Part::Shade) g.TranslateTransform(0,-float(Scene::roofCrop));
            a.theme->paint(g,Part(i));
        })) return false;
    }
    static_assert(IconCount-1 <= 8*6, "Next icon shelf overlaps the number rows");
    for (int i=1;i<int(_countof(a.icons));++i) {
        int n=i-1;
        if (!render(a.icons[i],iconsX+(n%8)*32,iconsY+60+(n/8)*32,24,24,[&]{Icon(g,i);})) return false;
    }
    // Surface point-samples these glyphs. Rasterize each row at its final pixel
    // height and derive the advance from that rounded height, including at 1440p.
    auto figures=[&](Tile (&row)[13],int height,int y) {
        const int h=px(height), w=(h*16+12)/24;
        for (int i=0;i<int(_countof(row));++i) {
            row[i]={px(iconsX+i*20),px(iconsY+y),w,h};
            if (!stamp(row[i],16,24,[&]{Figure(g,i,*a.theme);})) return false;
        }
        return true;
    };
    if (!figures(a.numbers,24,263) || !figures(a.clock,22,295)) return false;
    if (!render(a.key,iconsX,iconsY+447,48,26,[&] {
        Pen pen(Color(255,255,255,255),1.8f);
        g.DrawRectangle(&pen,1,1,46,24);
        g.DrawLine(&pen,9,8,9,18);
        for (int y : {8,13,18}) g.DrawLine(&pen,9,y,16,y);
        Point s[]={{27,8},{21,8},{21,13},{27,13},{27,18},{21,18}};
        Point c[]={{39,8},{32,8},{32,18},{39,18}};
        g.DrawLines(&pen,s,6);
        g.DrawLines(&pen,c,4);
    })) return false;
    if (!render(a.ceiling,iconsX+152,iconsY+320,28,176,[&] {
        LinearGradientBrush fade(Point(0,0),Point(0,176),Color(204,9,15,21),Color(0,9,15,21));
        fade.SetWrapMode(WrapModeTileFlipXY);
        g.FillRectangle(&fade,0,0,28,176);
    })) return false;
    if (illustrated && !render(a.edge,852,526,152,16,[&] {
        LinearGradientBrush shade(Point(0,0),Point(152,0),Color(217,9,15,21),Color(0,9,15,21));
        shade.SetWrapMode(WrapModeTileFlipXY);
        g.FillRectangle(&shade,0,0,152,16);
    })) return false;
    g.Flush(FlushIntentionSync);
    return g.GetLastStatus()==Ok;
}

bool Upload(const Atlas& atlas, BYTE* pixels) {
    // GDI+ stores BGRA. The Source texture upload expects straight RGBA.
    AtlasBgraToRgba(pixels,atlas.width*atlas.height);
    __try {
        SurfSetTextureRGBA(atlas.id,pixels,atlas.width,atlas.height,1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    int w,h;
    return SurfTryTextureSize(atlas.id,&w,&h) && w==atlas.width && h==atlas.height;
}
} // namespace

const Theme* Style(int theme) {
    return theme>0 && theme<=int(_countof(themes)) ? &themes[theme-1] : nullptr;
}

const Atlas* Acquire(int theme,float scale) {
    const auto* style=Style(theme);
    if (!style || !g_surf) return nullptr;
    // Each backing size already owns a Surface ID. Keep its coordinates too
    // so returning from a smaller editor preview can reuse the original sheet.
    struct Sheet {
        Atlas atlas{};
        int id=-1, epoch=-1;
        float scale=0;
        bool ready=false;
    };
    static Sheet sheets[4];
    static void* surface=nullptr;
    if (surface!=g_surf) {
        for (auto& sheet:sheets) sheet=Sheet{};
        surface=g_surf;
    }
    scale=std::clamp(scale,.25f,2.f);
    const int large=scale>1.f;
    const int illustrated=style->scene!=nullptr;
    auto& sheet=sheets[large+2*illustrated];
    auto& atlas=sheet.atlas;
    const int current=SurfUiFontEpoch();
    if (sheet.epoch==current && atlas.theme==style && sheet.scale==scale)
        return sheet.ready ? &atlas : nullptr;
    sheet.epoch=current;
    sheet.scale=scale;
    sheet.ready=false;
    atlas={sheet.id,1024<<large,(illustrated?Scene::sideHeight:512)<<large,style};
    const auto factory=SurfFindRgbaTextureFactory();
    if (!factory.create) return nullptr;
    std::unique_ptr<BYTE[]> pixels(new(std::nothrow) BYTE[atlas.width*atlas.height*4]{});
    if (!pixels || !Bake(atlas,pixels.get(),scale)) return nullptr;
    // Reuse the hover alpha shape with a coral palette, avoiding a muddy
    // multiply of yellow or mint on the two destructive actions.
    const auto hot=atlas.part(Part::Hover);
    const Tile red={hot.x,int(444*scale),hot.w,hot.h};
    atlas.alert=red;
    for(int y=0;y<red.h;++y) for(int x=0;x<red.w;++x) {
        const BYTE* src=pixels.get()+4*((hot.y+y)*atlas.width+hot.x+x);
        BYTE* dst=pixels.get()+4*((red.y+y)*atlas.width+red.x+x);
        dst[0]=BYTE(68+src[0]/5);
        dst[1]=BYTE(60+src[1]/4);
        dst[2]=255;
        dst[3]=src[3];
    }
    const auto shade=atlas.part(Part::Shade);
    const int fade=shade.w/5;
    for (int y=0;y<shade.h;y++) for(int x=0;x<fade;++x) {
        auto& alpha=pixels[4*(y*atlas.width+shade.x+shade.w-x-1)+3];
        alpha=BYTE(alpha*x/fade);
    }
    if (sheet.id<0) sheet.id=factory.create(factory.surface,true);
    atlas.id=sheet.id;
    sheet.ready=atlas.id>=0 && Upload(atlas,pixels.get());
    return sheet.ready ? &atlas : nullptr;
}
} // namespace skesc::art
