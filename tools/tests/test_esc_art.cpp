// Bake the production GDI+ art. Only the game Surface is replaced.
#include "ui_esc/art/skeeto_esc_atlas.h"
#include "ui_esc/skeeto_esc_skin.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include <cassert>
#include <vector>

static int ids, uploads, draws, epoch, width, height, texture;
static std::vector<BYTE> rgba;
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
    if (checkingDigits) {
        assert(std::abs((u1-u)*(width-1)-(x1-x))<.001f);
        assert(std::abs((v1-v)*(height-1)-(y1-y))<.001f);
    }
    ++draws;
    return true;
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
        if (row==a.clock) for (auto other:a.numbers) separate(other);
    }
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
    assert(!Begin(0,1,{0,0,1920,1080},false,true,true,1,0));
    for (int theme=0;theme<4;theme++) {
        auto tab=ThemeTab({0,0,252,52},theme,true,false,22);
        assert(tab.x>0 && tab.x+tab.width<=252 && tab.width>=180);
    }
    assert(!uploads && !draws);
    for (int theme=1;theme<=3;theme++) {
        for (float scale:{.64f/3,1.f/3,2.f/3,1.f,4.f/3,2.f}) {
            auto px=[=](int n){return int(n*scale+.5f);};
            const bool edit=scale<.3f;
            const Box canvas{scale==1?320:0,edit?65:0,px(1920),px(1080)};
            const int before=uploads;
            assert(Begin(theme,scale,canvas,edit,false,true,0,0));
            const auto* atlas=art::Acquire(theme,scale);
            assert(atlas && uploads==before+1);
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
                for (int i=1;i<43;++i) checkInk(atlas->icons[i]);
                checkInk(atlas->key);
                checkInk(atlas->part(art::Part::Glint));
                checkInk(atlas->alert);
            }
            assert(Begin(theme,scale,canvas,edit,true,false,1,1));
            for (int i=0;i<layout.count;i++) {
                const auto& b=layout.items[i];
                const Box r{px(b.x),px(b.y),px(b.w),px(b.h)};
                auto label=DrawItem(layout,i,r,px(layout.bodyPx),0,0,true,false,false,.75f,L"0.75");
                assert(label.x>=r.x && label.width>0 && label.x+label.width<=r.x+r.w);
            }
            Button(resumeBox,901,true,false,22,0,scale);
            assert(uploads==before+1);
        }
    }
    assert(ids==2);
    const int before=draws;
    assert(!Digits(L"15 ms",0,0,160,48,0) && !Digits(L"123",0,0,10,48,0));
    assert(draws==before && Digits(L"01:23",0,0,160,48,0) && draws==before+5);
    int previous=uploads;
    ++epoch;
    assert(art::Acquire(3,2.f) && uploads==previous+1 && ids==2);
    Gdiplus::GdiplusShutdown(cookie);
}
