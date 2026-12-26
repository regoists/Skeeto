// Bake the production GDI+ art. Only the game Surface is replaced.
#include "ui_esc/art/skeeto_esc_atlas.h"
#include "ui_esc/skeeto_esc_skin.h"
#include "settings/skeeto_escmenu_settings.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <vector>

static int ids, uploads, draws, epoch, width, height, texture;
static std::vector<BYTE> rgba;
using Quad=std::array<int,8>; // screen edges followed by source texel edges
static std::vector<Quad> quads;
static bool checkingDigits;
void* g_surf=&rgba;
int SurfUiFontEpoch() { return epoch; }
void XhairGdiplusInit() {}
XhairGdiBorrow::XhairGdiBorrow():live(true) {}
XhairGdiBorrow::~XhairGdiBorrow() {}
static int __fastcall Create(void*,void*,bool procedural) {
    assert(procedural);
    return ++ids;
}
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&Create),g_surf};
}
void SurfSetTextureRGBA(int id,const unsigned char* p,int w,int h,int) {
    ++uploads;
    width=w;
    height=h;
    texture=id;
    rgba.assign(p,p+w*h*4);
}
bool SurfTryTextureSize(int id,int* w,int* h) {
    *w=width;
    *h=height;
    return id==texture;
}
void SurfColor(int,int,int,int a) { assert(a>=0&&a<=255); }
void SurfFill(int,int,int,int) {}
bool SurfDrawTexturedUv(int x,int y,int x1,int y1,int id,float u,float v,float u1,float v1) {
    assert(id==texture && x1>x && y1>y);
    // SubRect uses half-texel bias, including both edges of the shade.
    for (float f:{u,v,u1,v1}) assert(f>=-.001f && f<=1.001f);
    auto edge=[](float uv,int size) { return int(std::lround(uv*(size-1)+.5f)); };
    quads.push_back({x,y,x1,y1,edge(u,width),edge(v,height),edge(u1,width),edge(v1,height)});
    if (checkingDigits) {
        assert(std::abs((u1-u)*(width-1)-(x1-x))<.001f);
        assert(std::abs((v1-v)*(height-1)-(y1-y))<.001f);
    }
    ++draws;
    return true;
}

static void checkSides(int theme,const skesc::art::Atlas& atlas) {
    using namespace skesc::skin;
    const auto tile=atlas.part(skesc::art::Part::Shade);
    auto expect=[](Quad q) { assert(std::find(quads.begin(),quads.end(),q)!=quads.end()); };
    // A 4x canvas reuses a 2x atlas. The roof samples 100 logical rows
    // and each 400px reflected margin samples 200 texels, never 400.
    quads.clear();
    assert(Begin(theme,4.f,{400,0,7680,4320},false,false,true,0,0,true));
    const int x=tile.x, end=x+tile.w;
    expect({400,0,2660,624,x,0,end,200});
    expect({0,624,400,4320,x+200,200,x,tile.h});
    expect({8080,624,8480,4320,x,200,x+200,tile.h});
    quads.clear();
    assert(Begin(theme,4.f,{0,400,7680,4320},false,false,true,0,0,true));
    expect({0,1024,2260,4720,x,200,end,tile.h});
    expect({0,4720,2260,5120,x,tile.h,end,tile.h-200});
    expect({5420,4720,7680,5120,end,tile.h,x,tile.h-200});
}

static void checkInk(skesc::art::Tile t) {
    for (int y=t.y;y<t.y+t.h;y++) for (int x=t.x;x<t.x+t.w;x++)
        if (rgba.at(4*(width*y+x)+3)>50) return;
    assert(false && "empty atlas tile");
}

static void checkFigures(const skesc::art::Atlas& a) {
    using skesc::art::Tile;
    for (const auto* row:{a.clock,a.numbers}) for (int i=0;i<13;++i) {
        const Tile t=row[i];
        checkInk(t);
        auto separate=[&](Tile other) {
            assert(t.x+t.w<=other.x || other.x+other.w<=t.x ||
                   t.y+t.h<=other.y || other.y+other.h<=t.y);
        };
        for (auto part:a.parts) separate(part);
        for (auto icon:a.icons) separate(icon);
        separate(a.ceiling);
        separate(a.edge);
        if (row==a.clock) for (auto other:a.numbers) separate(other);
    }
}

static void checkOrnaments(const skesc::art::Atlas& a) {
    using namespace skesc::art;
    for(int i=int(Part::Wing);i<int(Part::Count);++i) {
        const Tile tile=a.parts[i];
        checkInk(tile);
        auto clear=[&](Tile t) {
            assert(tile.x+tile.w<=t.x || t.x+t.w<=tile.x ||
                   tile.y+tile.h<=t.y || t.y+t.h<=tile.y);
        };
        for(int j=0;j<i;++j) clear(a.parts[j]);
        for(auto t:a.icons) clear(t);
        for(auto t:{a.ceiling,a.alert,a.key,a.edge}) clear(t);
    }
    static std::vector<std::array<int,7>> stamps;
    auto render=[&](bool motion,float time,bool resume=true) {
        stamps.clear();
        a.theme->scene({[](Part p,int x,int y,int w,int h,int alpha,bool mirror) {
            assert(x>=0 && x+w<=1920 && y>=0 && y+h<=1080);
            assert(w>0 && h>0 && alpha>=0 && alpha<=255);
            stamps.push_back({int(p),x,y,w,h,alpha,mirror});
        },time,1.f,motion,resume});
        assert(stamps.size()<=16);
        return stamps;
    };
    auto still=render(false,0);
    assert(!still.empty() && render(false,.45f)==still);
    for(auto stamp:render(true,.45f,false)) assert(stamp[0]!=int(Part::Wing));
    auto moving=render(true,.19f);
    assert(render(true,.82f)!=moving);
}

int main() {
    using namespace skesc;
    using namespace skesc::skin;
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR cookie=0;
    assert(Gdiplus::GdiplusStartup(&cookie,&input,nullptr)==Gdiplus::Ok);
    auto layout=Defaults();
    assert(ResumeFits(layout));
    auto& item=layout.items[layout.count++];
    item.visible=true;
    item.x=resumeBox.x; item.y=resumeBox.y; item.w=120; item.h=50;
    assert(!ResumeFits(layout));
    item.x=0; item.action=1;
    assert(!ResumeFits(layout));
    --layout.count;
    assert(!Begin(0,1,{0,0,1920,1080},false,true,true,1,0,false));
    for (int theme=0;theme<kEscUiThemeCount;theme++) {
        auto tab=ThemeTab({0,0,252,42},theme,true,false,22);
        assert(tab.x>0 && tab.x+tab.width<=252 && tab.width>=180);
    }
    assert(!uploads && !draws);
    for (int theme=1;theme<kEscUiThemeCount;theme++) {
        for (float scale:{.64f/3,1.f/3,2.f/3,1.f,4.f/3,2.f}) {
            auto px=[=](int n){return int(n*scale+.5f);};
            const bool edit=scale<.3f;
            // Cover both wider displays and a 4:3 letterbox without resizing
            // the artwork that must stay registered to the controls.
            const Box canvas{scale==1?320:0,edit?65:px(1080)==720?120:0,px(1920),px(1080)};
            const int before=uploads;
            quads.clear();
            assert(Begin(theme,scale,canvas,edit,false,true,0,0,!edit));
            const auto* atlas=art::Acquire(theme,scale);
            assert(atlas && uploads==before+1);
            if (edit && atlas->theme->scene) {
                // At 640px wide the editor uses a .25x minimum raster.
                assert(quads.front()[7]==25 && quads.front()[3]==canvas.y+px(156));
            }
            if (px(22)>=10) {
                checkFigures(*atlas);
                checkingDigits=true;
                const int start=draws;
                assert(Digits(L"13:44:00",0,0,px(115),px(22),0));
                assert(Digits(L"00:00:58",0,0,px(140),px(22),0));
                assert(Digits(L"0.75",0,0,px(74),px(24),0));
                assert(draws==start+20);
                checkingDigits=false;
            }
            if (scale==1) {
                for (int i=1;i<art::IconCount;++i) checkInk(atlas->icons[i]);
                checkInk(atlas->key);
                for (int i=0;i<int(art::Part::Wing);++i) checkInk(atlas->parts[i]);
                if (atlas->theme->scene) checkOrnaments(*atlas);
                checkInk(atlas->alert);
            }
            assert(Begin(theme,scale,canvas,edit,true,false,1,1,!edit));
            for (int i=0;i<layout.count;i++) {
                const auto& b=layout.items[i];
                const Box r{px(b.x),px(b.y),px(b.w),px(b.h)};
                auto label=DrawItem(layout,i,r,px(layout.bodyPx),0,0,true,false,false,.75f,L"0.75");
                assert(label.x>=r.x && label.width>0 && label.x+label.width<=r.x+r.w);
            }
            Button(resumeBox,901,true,false,22,0,scale);
            if (scale==2.f && atlas->theme->scene) checkSides(theme,*atlas);
            assert(uploads==before+1);
        }
    }
    assert(ids==4); // One small and one large backing per sheet shape.
    const int before=draws;
    assert(!Digits(L"15 ms",0,0,160,48,0) && !Digits(L"123",0,0,10,48,0));
    assert(draws==before && Digits(L"01:23",0,0,160,48,0) && draws==before+5);
    int previous=uploads;
    ++epoch;
    assert(art::Acquire(3,2.f) && uploads==previous+1 && ids==4);
    const auto* full=art::Acquire(6,4.f/3);
    assert(full);
    const auto fullId=full->id;
    const auto fullTile=full->part(art::Part::Shade);
    const auto* preview=art::Acquire(6,.84f);
    assert(preview && preview->id!=fullId);
    previous=uploads;
    for (int i=0;i<20;++i) {
        const auto* returned=art::Acquire(6,4.f/3);
        assert(returned && returned->id==fullId && returned->part(art::Part::Shade).w==fullTile.w);
        assert(art::Acquire(6,.84f)==preview);
    }
    assert(uploads==previous && ids==4);
    ++epoch;
    assert(art::Acquire(6,.84f) && art::Acquire(6,4.f/3) && uploads==previous+2 && ids==4);
    g_surf=&uploads;
    assert(art::Acquire(6,4.f/3) && art::Acquire(6,.84f) && uploads==previous+4 && ids==6);
    Gdiplus::GdiplusShutdown(cookie);
}
