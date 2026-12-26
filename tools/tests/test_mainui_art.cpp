// Render the production menu artwork without loading a game process.
#include "ui_main/art/skeeto_mainui_atlas.h"
#include "menu/shell/art/skeeto_menu_art.h"
#include "ui_main/art/skeeto_mainui_symbols.h"
#include "ui_main/skeeto_mainui_layout_types.h"
#include "ui_main/skeeto_mainui_skin.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include <cassert>
#include <vector>

static int ids, uploads, draws, epoch, sheetHeight;
static skmainart::Tile sampled;
static skmain::Box motionBounds{};
bool SurfUiFontsHeld() { return false; }
static std::vector<BYTE> alpha;
void* g_surf=&alpha;
int SurfUiFontEpoch() { return epoch; }
void XhairGdiplusInit() {}
XhairGdiBorrow::XhairGdiBorrow():live(true) {}
XhairGdiBorrow::~XhairGdiBorrow() {}
static int __fastcall NewTexture(void*,void*,bool procedural) {
    assert(procedural);
    return ++ids;
}
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&NewTexture),g_surf};
}
void SurfSetTextureRGBA(int id,const unsigned char* pixels,int w,int h,int) {
    assert(w==2048 && ((id==1 && h==1024)||(id==2 && h==512)));
    sheetHeight=h;
    ++uploads;
    alpha.resize(w*h);
    for (int i=0;i<w*h;++i) alpha[i]=pixels[4*i+3];
}
bool SurfTryTextureSize(int id,int* w,int* h) {
    *w=skmainart::width;
    *h=sheetHeight;
    return id==ids && uploads!=0;
}
void SurfColor(int,int,int,int a) { assert(a>=0 && a<=255); }
void SurfFill(int,int,int,int) {}
bool SurfDrawTexturedUv(int x,int y,int x1,int y1,int id,float u,float v,float u1,float v1) {
    assert(id==ids && uploads && x1>x && y1>y);
    if(motionBounds.w) {
        const auto [l,t,w,h]=motionBounds;
        assert(x>=l && y>=t && x1<=l+w && y1<=t+h);
    }
    for (float f:{u,v,u1,v1}) assert(f>=-.001f && f<=1.001f);
    sampled={int(u*2047+1),int(v*(sheetHeight-1)+1),
             int((u1-u)*2047+.5f),int((v1-v)*(sheetHeight-1)+.5f)};
    ++draws;
    return true;
}

static void checkInk(skmainart::Tile tile) {
    assert(tile.x>=0 && tile.y>=0 && tile.x+tile.w<=skmainart::width && tile.y+tile.h<=sheetHeight);
    for (int y=tile.y;y<tile.y+tile.h;++y) for (int x=tile.x;x<tile.x+tile.w;++x)
        if (alpha[y*skmainart::width+x]) return;
    assert(false && "empty main-menu tile");
}

// Point sampling must not decimate antialiased edges in the uploaded texture.
static void checkNative(int size) {
    checkInk(sampled);
    assert(sampled.w==size && sampled.h==size);
    int edges=0;
    for(int y=0;y<size;++y)for(int x=0;x<size;++x) {
        auto a=alpha[(sampled.y+y)*2048+sampled.x+x];
        if(a>0 && a<255) ++edges;
    }
    assert(edges>=size/2);
}

static void checkNumbered() {
    using namespace skmenuart;
    int id=-1;
    // These are persisted IDs, independent of future additions.
    static_assert(themes[0].label.id==UiId::MenuClassic && themes[1].label.id==UiId::MenuDusk &&
                  themes[2].label.id==UiId::MenuSonar && themes[3].label.id==UiId::MenuRedline &&
                  themes[4].label.id==UiId::MenuRegalia && themes[5].label.id==UiId::MenuRush &&
                  themes[6].label.id==UiId::MenuBloom);
    assert(!Acquire(0,1.f,id,20) && !Acquire(lastTheme+1,1.f,id,20));
    assert(!Acquire(1,1.f,id,0));
    for(int theme=1;theme<=lastTheme;++theme)for(float s:{.4f,.666667f,1.f,1440/1080.f,2.f}) {
        const int before=uploads, d=int(24*s+.5f);
        const int font=std::max(12,int(20*s+.5f));
        assert(Acquire(theme,s,id,font)==&themes[theme] && Acquire(theme,s,id,font)==&themes[theme]);
        assert(id==2 && uploads==before+1);
        for(int i=Vision;i<=Generic;++i) {
            assert(Stamp(id,Icon(i),14,84,d,d,RGB(255,175,120)));
            checkInk(sampled);
            assert(sampled.w==d && sampled.h==d);
            if(i==SearchLens || i==Globe)checkNative(d);
        }
        int h=int(26*s+.5f)*4/5;
        assert(Stamp(id,Number(3),0,0,(h*4+2)/5,h));
        assert(sampled.h==h && sampled.w==(h*4+2)/5);
        const int row=std::clamp(font,int(17*s+.5f),d);
        const int foot=std::max(14,int(23*s+.5f));
        for (auto size:{row,foot}) {
            const int height=size*4/5,width=(height*4+2)/5;
            assert(Stamp(id,size==row?RowNumber(3):footerZero,0,0,width,height));
            assert(sampled.h==height && sampled.w==width);
            assert(Stamp(id,size==row?rowCap:footerCap,0,0,size*7/6,size));
            assert(sampled.h==size && sampled.w==size*7/6);
        }
        if (theme>=4 && theme<=6) assert(themes[theme].illustrated && themes[theme].animate);
        if (!themes[theme].illustrated) continue;
        for (Tile t:{skyline,band,searchBand,focus,deck,grain,wordmark,logo,cap,keyWide,pressed,
                     arrow,next,dot,switchRail,spark,trail,pagerCap}) {
            assert(Stamp(id,t,0,0,int(t.w*s+.5f),int(t.h*s+.5f)));
            checkInk(sampled);
        }
        const int native=int(600*s+.5f)-d, initial=draws;
        assert(StampPanel(id,band,0,0,native,h,255) && draws==initial+1);
        assert(StampPanel(id,band,0,0,native+96,h,255) && draws==initial+4);
        assert(sampled.w==native-native*45/100);
        // Motion must reuse this atlas even after a page turn or an elapsed-clock wrap.
        if (!themes[theme].animate) continue;
        const int baked=uploads;
        for (auto area:{Motion::Header,Motion::Entrance,Motion::Search,Motion::Selection}) {
            const int start=draws;
            motionBounds={15,26,int(600*s),int(40*s)};
            for (unsigned ms:{0u,143u,630u,1200u,0xfffffff0u}) {
                if (area==Motion::Entrance && ms>=Motion::entranceMs) continue;
                themes[theme].animate({area,id,motionBounds.x,motionBounds.y,motionBounds.w,motionBounds.h,ms});
            }
            motionBounds={};
            assert(draws>start && uploads==baked);
        }
    }
    // A font edit at a fixed menu scale must replace the old raster once.
    assert(Acquire(6,1.f,id,14));
    const int prior=uploads;
    assert(Stamp(id,RowNumber(9),0,0,10,13) && sampled.h==13);
    assert(Acquire(6,1.f,id,28) && Acquire(6,1.f,id,28));
    assert(Stamp(id,RowNumber(9),0,0,15,19) && sampled.h==19);
    assert(id==2 && uploads==prior+1);
}

static void checkMotion(const skmainart::Atlas& atlas) {
    using skmainart::Part;
    // Exercise artists on a partial settings banner and an unusually short
    // focus row. Sprite clipping must stay inside the destination rectangle.
    const int baked=uploads;
    for(auto part:{Part::Rail,Part::Horizon,Part::Focus}) {
        const bool crop=part==Part::Horizon;
        const auto source=atlas.design[int(part)];
        motionBounds={8,42,197,part==Part::Focus?21:87};
        const int start=draws;
        for(DWORD t=0;t<4000;t+=192) {
            int previous=draws;
            atlas.style->animate({part,t,(t%310)/310.f,255,8,42,motionBounds.w,motionBounds.h,
                crop?423.f:0.f,crop?274.f:float(source.w),float(source.h)});
            assert(draws-previous<=12);
        }
        assert(draws>start && uploads==baked);
    }
    motionBounds={};
}

static void checkViewport(int theme,int w,int h) {
    using namespace skmain;
    const float scale=std::min((w-48.f)/1040.f,(h-48.f)/600.f);
    auto px=[=](int n){return int(n*scale+.5f);};
    const int initial=uploads;
    assert(Begin(theme,scale,w,h,false,100,0,-1) && Active());
    assert(uploads==initial+1 && ids==1);
    assert(Masthead({24,24,px(280),px(48)},255));
    if(skmainart::looks[theme-1].finish && scale<=2.f) {
        int height=std::min(px(48),px(280)*96/560);
        assert(sampled.w==height*560/96 && sampled.h==height);
        Banner({0,0,px(744),px(98)});
        assert(sampled.w==px(744) && sampled.h==px(98));
    }
    const int before=draws;
    for (int action:{100,107,5,200,201,205,217,903,905,916}) {
        auto slot=MainUiLayoutBlank();
        slot.id=slot.action=action;
        if (action==903) slot.id=620;
        const Box box{24,px(180),px(action==5?124:232),px(32)};
        for (bool hot:{false,true}) {
            const auto label=Button(slot,box,Accent(),hot,false,true,action==903);
            assert(label.x>=box.x && label.width>0 && label.x+label.width<=box.x+box.w);
            if(action==5)assert(label.width>=px(88)-2);
        }
    }
    assert(draws>before);
    for(int action:{912,108,916,220}) {
        auto b=MainUiLayoutBlank();
        b.id=b.action=action;
        Button(b,{24,24,px(220),px(32)},Accent(),false,false,true,false);
        checkNative(px(action==912 ? 20 : action==220 ? 13 : 23));
    }
    // The transparency preference removes the plate, not the mode glyph.
    auto slot=MainUiLayoutBlank();
    slot.id=slot.action=100;
    const Box box{24,px(180),px(260),px(30)};
    auto drawMode=[&](int opacity) {
        slot.opacity=opacity;
        const int start=draws;
        Button(slot,box,Accent(),false,false,true,false);
        return draws-start;
    };
    const int solid=drawMode(100), transparent=drawMode(0);
    assert(transparent>0 && transparent<solid);
    assert(Begin(theme,scale,w,h,true,300,0,1));
    assert(uploads==initial+1);
    Panel({px(274),px(122),px(352),px(272)});
    Banner({px(16),px(194),px(252),px(90)});
    Swatch({px(374),px(254),px(46),px(26)},RGB(255,199,86));
    for (int n:{0,50,100}) Slider(px(320),px(250),px(358),px(358)*n/100,n==50);
    Cursor(w/2,h/2);
}

int main() {
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token=0;
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    assert(!skmain::Begin(0,1,1088,648,true,100,0,-1) && !skmain::Active());
    assert(!ids && !uploads && !draws);
    for (int i=0;i<8;++i) assert(skmainart::Symbol(100+i,100+i)==i+1);
    assert(skmainart::Symbol(903,217)!=skmainart::Symbol(903,620));
    static_assert(_countof(skmainart::looks)>=6);
    const wchar_t* names[]={L"AFTERMATH",L"SIGNAL",L"FROST",L"REGALIA",L"RUSH",L"BLOOM"};
    for(size_t i=0;i<_countof(names);++i)assert(!wcscmp(names[i],skmainart::looks[i].name));
    for (int theme=1;theme<=int(_countof(skmainart::looks));++theme) {
        checkViewport(theme,640,480);
        checkViewport(theme,1920,1080);
        checkViewport(theme,3440,1440);
        checkViewport(theme,3840,2160);
        const int beforePreview=draws, baked=uploads;
        assert(skmain::BeginPreview(theme,.68f)&&draws==beforePreview&&uploads==baked+1);
        skmain::Banner({0,0,354,71});
        assert(draws>beforePreview);
        const auto* atlas=skmainart::Acquire(theme,.68f);
        assert(atlas && ids==1 && uploads==baked+1);
        for (int i=0;i<int(skmainart::Part::Count);++i) {
            if(i==int(skmainart::Part::Particle)&&!atlas->style->animate)continue;
            if(i==int(skmainart::Part::Inlay)&&!atlas->style->finish)continue;
            checkInk(atlas->regions[i]);
        }
        for (int i=1;i<=48;++i) checkInk(atlas->marks[i]);
        if(theme>=4&&theme<=6)assert(atlas->style->animate);
        if(atlas->style->animate)checkMotion(*atlas);
    }
    ++epoch;
    checkViewport(3,1920,1080);
    const int baked=uploads;
    const int before=draws;
    assert(!skmain::Begin(0,1,1088,648,false,-1,0,-1) && !skmain::Active());
    assert(before==draws && uploads==baked);
    checkNumbered();
    Gdiplus::GdiplusShutdown(token);
}
