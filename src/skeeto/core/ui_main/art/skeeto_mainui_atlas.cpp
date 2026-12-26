#include "ui_main/art/skeeto_mainui_atlas.h"
#include "ui_main/art/skeeto_mainui_symbols.h"
#include "ui_main/skeeto_mainui_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include <memory>

namespace skmainart {
namespace {
using namespace Gdiplus;
static_assert(_countof(looks)+1==kMainUiThemeCount);

Color Tone(COLORREF c,int a=255) {return Color(BYTE(a),GetRValue(c),GetGValue(c),GetBValue(c));}
void PlatePath(GraphicsPath& path,const Style& s,int w,int h) {
    if (s.radius) {
        int d=2*s.radius;
        path.AddArc(1,1,d,d,180,90); path.AddArc(w-d-1,1,d,d,270,90);
        path.AddArc(w-d-1,h-d-1,d,d,0,90); path.AddArc(1,h-d-1,d,d,90,90);
    } else if(s.cut) {
        Point p[]={{s.cut,1},{w-1,1},{w-1,h-s.cut},{w-s.cut,h-1},{1,h-1},{1,s.cut}};
        path.AddPolygon(p,6);
    } else {
        Point p[]={{1,3},{17,1},{14,3},{w-15,1},{w-3,2},{w-8,5},{w-1,5},{w-4,h/2},
            {w-1,h-5},{w-7,h-3},{w-4,h-2},{w/2,h-1},{13,h-3},{1,h-1},{5,h-10},{2,h-8}};
        path.AddPolygon(p,int(_countof(p)));
    }
    path.CloseFigure();
}

void Plate(Graphics& g,const Style& s,Part part,int w,int h) {
    GraphicsPath p;
    PlatePath(p,s,w,h);
    bool hot=part==Part::Focus, feature=part==Part::Feature, panel=part==Part::Panel;
    bool danger=part==Part::Danger, mode=part==Part::Mode;
    COLORREF accent=danger?s.alert:s.accent;
    if (part==Part::Horizon) {
        g.SetClip(&p,CombineModeIntersect);
        s.panorama(g);
        LinearGradientBrush veil(Point(0,0),Point(480,0),Tone(s.shadow,253),Tone(s.shadow,0));
        Color shade[]={Tone(s.shadow,253),Tone(s.shadow,212),Tone(s.shadow,85),Tone(s.shadow,0)};
        REAL falloff[]={0,.5f,.77f,1};
        veil.SetInterpolationColors(shade,falloff,4);
        veil.SetWrapMode(WrapModeTileFlipXY);
        g.FillRectangle(&veil,0,0,480,h);
    } else {
        const int strength=panel?244:mode?91:part==Part::Utility?194:180;
        LinearGradientBrush base(Point(0,0),Point(0,h),
            hot?Tone(s.light):Tone(s.shadow,strength), hot?Tone(s.accent):Tone(s.shadow,strength-14));
        g.FillPath(&base,&p);
        auto state=g.Save();
        g.SetClip(&p,CombineModeIntersect);
        if (!hot) {
            LinearGradientBrush inner(Point(0,0),Point(w,h/2),Tone(accent,feature?109:danger?77:mode?12:35),Tone(accent,0));
            g.FillRectangle(&inner,0,0,w,h);
        }
        if(s.radius){
            SolidBrush ice(Color(hot?84:feature?33:13,199,237,255));
            g.FillEllipse(&ice,-w/4,-h*2,w*3/2,5*h/2);
            if(feature||hot) {
                Point sheen[]={{w-65,h},{w-33,0},{w-19,0},{w-50,h}};
                g.FillPolygon(&ice,sheen,4);
            }
        } else if(s.cut) {
            SolidBrush dash(Tone(hot?s.shadow:s.accent,hot?79:115));
            for(int i=0;i<(hot||feature?5:2);i++)g.FillRectangle(&dash,w-13-i*5,h-5,3,2);
            if(feature||hot) for(int i=0;i<6;i++)for(int j=0;j<3;j++)g.FillRectangle(&dash,w-9-i*4,4+4*j,1,1);
        } else {
            Pen fiber(Tone(hot?s.shadow:s.light,hot?93:40),.65f);
            for(int i=0;i<42;i++){
                int x=(17+i*83)%w,y=(i*37+4)%(h/3);
                if(i%2==0)y=h-y;
                g.DrawLine(&fiber,x,y,x+1+i%15,y-1);
            }
        }
        g.Restore(state);
    }
    if (!mode) {
        LinearGradientBrush edge(Point(0,0),Point(0,h),Tone(danger?s.alert:s.light,hot?240:feature?157:86),Tone(accent,19));
        Pen stroke(&edge,.85f);
        g.DrawPath(&stroke,&p);
    }
}

void PaintPart(Graphics& g,const Style& style,Part part,int w,int h) {
    if(style.finish&&style.finish(g,part,w,h))return;
    switch(part){
    case Part::Wordmark:
        g.ScaleTransform(.5f,.5f);
        style.wordmark(g);
        break;
    case Part::Swatch: {
        GraphicsPath mask;
        PlatePath(mask,style,w,h);
        SolidBrush color(Color::White);
        g.FillPath(&color,&mask);
        break;
    }
    case Part::Rail: {
        LinearGradientBrush fade(Point(0,0),Point(w,0),Color::Black,Color::Black);
        Color sky[]={Tone(style.shadow,239),Tone(style.shadow,220),Tone(style.shadow,161),Tone(style.shadow,0)};
        REAL stops[]={0,.48f,.74f,1};
        fade.SetInterpolationColors(sky,stops,4);
        fade.SetWrapMode(WrapModeTileFlipXY);
        g.FillRectangle(&fade,0,0,w,h);
        SolidBrush speck(Tone(style.accent,61));
        for(int i=0;i<108;i++){
            int x=3+i*71%117,y=(i*47+i*i)%h;
            g.FillEllipse(&speck,x,y,1,1);
        }
        break;
    }
    case Part::Rule: {
        LinearGradientBrush color(Point(0,0),Point(w,0),Tone(style.accent),Tone(style.light));
        g.FillRectangle(&color,0,2,w,4);
        break;
    }
    case Part::Knob: {
        SolidBrush c(Tone(style.light)),dot(Tone(style.shadow));
        g.FillEllipse(&c,0,0,w,h);g.FillEllipse(&dot,4,4,w-8,h-8);
        break;
    }
    case Part::Cursor: {
        Point p[]={{1,1},{16,14},{9,14},{6,21}};
        SolidBrush fill(Color(255,245,252,255));
        Pen outline(Tone(style.shadow),2.f);
        g.FillPolygon(&fill,p,4);g.DrawPolygon(&outline,p,4);
        break;
    }
    case Part::Glow: {
        GraphicsPath aura;
        aura.AddEllipse(0,0,w,h);
        PathGradientBrush b(&aura);
        Color outer=Tone(style.accent,0);
        INT n=1;
        b.SetCenterColor(Tone(style.accent,151));
        b.SetSurroundColors(&outer,&n);
        g.FillPath(&b,&aura);
        break;
    }
    case Part::Beam: {
        LinearGradientBrush light(Point(0,0),Point(w,0),Color::White,Color::White);
        Color colors[]={Color(0,255,255,255),Color(144,255,255,255),Color(0,255,255,255)};
        REAL stops[]={0,.63f,1};
        light.SetInterpolationColors(colors,stops,3);
        Point p[]={{19,0},{w,0},{w-19,h},{0,h}};
        g.FillPolygon(&light,p,4);
        break;
    }
    default:Plate(g,style,part,w,h);break;
    }
}

bool Bake(Atlas& atlas,float scale,BYTE* pixels) {
    XhairGdiplusInit();
    XhairGdiBorrow borrow;
    if(!borrow.live)return false;
    Bitmap sheet(width,height,4*width,PixelFormat32bppARGB,pixels);
    if(sheet.GetLastStatus()!=Ok)return false;
    Graphics g(&sheet);
    if(g.GetLastStatus()!=Ok||g.Clear(Color(0,0,0,0))!=Ok)return false;
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    auto stamp=[&](Tile& tile,Tile r,int designW,int designH,auto draw) {
        tile=r;
        auto state=g.Save();
        g.SetClip(Rect(tile.x,tile.y,tile.w,tile.h));
        g.TranslateTransform(float(tile.x),float(tile.y));
        g.ScaleTransform(float(r.w)/designW,float(r.h)/designH);
        draw();
        bool ok=g.GetLastStatus()==Ok;
        g.Restore(state);
        return ok;
    };
    for(int i=0;i<int(Part::Count);i++){
        const Part part=Part(i);
        if((part==Part::Particle&&!atlas.style->animate)||(part==Part::Inlay&&!atlas.style->finish)) {
            atlas.regions[i]={};
            continue;
        }
        const auto r=Atlas::design[i];
        Tile tile{2*r.x,2*r.y,2*r.w,2*r.h};
        // A point-sampled 2x stamp loses fine lettering and strokes below
        // 1080p. Rasterize the illustrated themes directly at their stock
        // pixel sizes and retain the same allocation ceiling at high DPI.
        if(atlas.style->finish) {
            auto fit=[&](int w,int h) {
                tile.w=std::clamp(int(w*scale+.5f),1,tile.w);
                tile.h=std::clamp(int(h*scale+.5f),1,tile.h);
            };
            switch(part) {
            case Part::Wordmark:
                fit(r.w,r.h);
                tile.h=std::max(1,std::min(tile.h,tile.w*96/560));
                tile.w=std::max(1,tile.h*560/96);
                break;
            case Part::Feature:fit(260,32);break;
            case Part::Mode:fit(260,30);break;
            case Part::Utility:fit(232,40);break;
            case Part::Danger:fit(232,28);break;
            case Part::Horizon:case Part::Row:case Part::Focus:case Part::Inlay:fit(r.w,r.h);break;
            case Part::Cursor:fit(15,19);break;
            default:break;
            }
        }
        if(!stamp(atlas.regions[i],tile,r.w,r.h,[&]{PaintPart(g,*atlas.style,Part(i),r.w,r.h);}))return false;
    }
    // Standard buttons, featured shortcuts and flyout arrows use different
    // pixel sizes. Rasterize each on its own grid to avoid point downsampling.
    auto glyph=[&](Tile& tile,int index,int x,int y,int units,int limit) {
        const int d=std::clamp(int(units*scale+.5f),1,limit);
        return stamp(tile,{x,y,d,d},32,32,[&]{DrawSymbol(g,index);});
    };
    for(int i=1;i<=48;++i) {
        int n=i-1;
        if(!glyph(atlas.marks[i],i,4+n%24*84,860+n/24*82,20,78))return false;
    }
    // The spare column between the glow and side rail fits four 92px tiles.
    for(int i=0;i<int(_countof(featureActions));++i) {
        const int index=Symbol(featureActions[i],0);
        if(!glyph(atlas.featured[i],index,1504+i%2*96,562+i/2*96,23,92))return false;
    }
    if(!glyph(atlas.chevron,48,1600,658,13,92))return false;
    g.Flush(FlushIntentionSync);
    return g.GetLastStatus()==Ok;
}

bool Upload(int id,BYTE* pixels) {
    for(auto p=pixels;p<pixels+4*width*height;p+=4)std::swap(p[0],p[2]);
    __try {
        SurfSetTextureRGBA(id,pixels,width,height,1);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    int w,h;
    return SurfTryTextureSize(id,&w,&h)&&w==width&&h==height;
}
} // namespace

const Atlas* Acquire(int theme,float scale) {
    if(theme<=0||theme>int(_countof(looks))||!g_surf)return nullptr;
    static void* surface=nullptr;
    static Atlas sheet{};
    static bool ready=false;
    static int generation=-1;
    static float bakedScale=0;
    const auto* style=&looks[theme-1];
    const int epoch=SurfUiFontEpoch();
    if(surface==g_surf&&generation==epoch&&sheet.style==style&&bakedScale==scale)return ready?&sheet:nullptr;
    // The same Surface owns one backing texture regardless of resolution or theme.
    if(surface!=g_surf)sheet.id=-1;
    surface=g_surf;
    generation=epoch;
    bakedScale=scale;
    sheet.style=style;
    ready=false;
    auto factory=SurfFindRgbaTextureFactory();
    if(!factory.create)return nullptr;
    std::unique_ptr<BYTE[]> pixels(new(std::nothrow) BYTE[width*height*4]);
    if(!pixels||!Bake(sheet,scale,pixels.get()))return nullptr;
    if(sheet.id<0)sheet.id=factory.create(factory.surface,true);
    ready=sheet.id>=0&&Upload(sheet.id,pixels.get());
    return ready?&sheet:nullptr;
}
} // namespace skmainart
