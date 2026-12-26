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
                  themes[2].label.id==UiId::MenuSonar && themes[3].label.id==UiId::MenuRedline);
    assert(!Acquire(0,1.f,id) && !Acquire(lastTheme+1,1.f,id));
    for(int theme=1;theme<=lastTheme;++theme)for(float s:{.4f,.666667f,1.f,1440/1080.f,2.f}) {
        const int before=uploads, d=int(24*s+.5f);
        assert(Acquire(theme,s,id)==&themes[theme] && Acquire(theme,s,id)==&themes[theme]);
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
    }
}

static void checkViewport(int theme,int w,int h) {
    using namespace skmain;
    const float scale=std::min((w-48.f)/1040.f,(h-48.f)/600.f);
    auto px=[=](int n){return int(n*scale+.5f);};
    const int initial=uploads;
    assert(Begin(theme,scale,w,h,false,100,0,-1) && Active());
    assert(uploads==initial+1 && ids==1);
    assert(Masthead({24,24,px(280),px(48)},255));
    const int before=draws;
    for (int action:{100,107,5,200,201,205,217,903,905,916}) {
        auto slot=MainUiLayoutBlank();
        slot.id=slot.action=action;
        if (action==903) slot.id=620;
        const Box box{24,px(180),px(action==5?124:232),px(32)};
        for (bool hot:{false,true}) {
            const auto label=Button(slot,box,Accent(),hot,false,true,action==903);
            assert(label.x>=box.x && label.width>0 && label.x+label.width<=box.x+box.w);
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
    for (int theme=1;theme<=3;++theme) {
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
        for (auto tile:atlas->regions) checkInk(tile);
        for (int i=1;i<=48;++i) checkInk(atlas->marks[i]);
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
