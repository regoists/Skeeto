"""Exercise the live HUD atlas, with only the Surface boundary stubbed out."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import compile_run

SOURCE = r'''
#include "hud/shared/skeeto_hud_finish.h"
static DWORD clockMs;
#define GetTickCount() clockMs
#include "hud/shared/skeeto_hud_finish.cpp"
#undef GetTickCount
#include "hud/shared/skeeto_hud_text_fit.h"
#include <cassert>
#include <vector>

static int uploads, allocations, epoch, draws, fills, lastWidth;
static bool held, failed;
struct Image { int w,h; std::vector<BYTE> rgba; };
static Image images[64];
void* g_surf = &epoch;
void XhairGdiplusInit() {}
XhairGdiBorrow::XhairGdiBorrow(): live(true) {}
XhairGdiBorrow::~XhairGdiBorrow() {}
bool SurfUiFontsHeld() { return held; }
int SurfUiFontEpoch() { return epoch; }
static int __fastcall Create(void*, void*, bool) { return ++allocations; }
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&Create), g_surf};
}
void SurfSetTextureRGBA(int id, const unsigned char* p, int w, int h, int filter) {
    ++uploads;
    assert(id>0 && id<=allocations && id<64);
    auto& image=images[id];
    assert(!image.w || (w==image.w && h==image.h));
    image.w = w;
    image.h = h;
    image.rgba.assign(p, p + 4*w*h);
    assert(!filter || (w == 1024 && h == 512));
}
bool SurfTryTextureSize(int id, int* w, int* h) {
    *w = images[id].w;
    *h = images[id].h;
    return !failed;
}
static bool checkNative;
static int edgeSamples;
static int left, top, rightEdge, bottom, lastTexture;
void SurfDrawArc(int,int,int,float,float,int,int,int,int,int) { assert(false); }
void SurfColor(int, int, int, int) {}
void SurfOutline(int x,int y,int r,int b) { assert(x<r && y<b); }
void SurfFill(int x, int y, int r, int b) { assert(x < r && y < b); ++fills; }
bool SurfDrawTexturedUv(int x, int y, int r, int b, int id, float u, float v, float s, float t) {
    assert(id > 0 && id <= allocations && x < r && y < b);
    const int widthPx=images[id].w, heightPx=images[id].h;
    const auto& rgba=images[id].rgba;
    if (checkNative) {
        // Replay DrawTexturedSubRect's half-texel inset at pixel centres.
        // Each destination pixel must land at the centre of its own texel.
        assert(std::fabs((s-u)*(widthPx-1)-(r-x))<.001f);
        assert(std::fabs((t-v)*(heightPx-1)-(b-y))<.001f);
        for (int j=0;j<b-y;++j) for (int i=0;i<r-x;++i) {
            const float px=(u+(s-u)*(i+.5f)/(r-x))*(widthPx-1);
            const float py=(v+(t-v)*(j+.5f)/(b-y))*(heightPx-1);
            assert(std::fabs(px-std::round(px))<.001f && std::fabs(py-std::round(py))<.001f);
            int alpha=rgba[(int(py+.5f)*widthPx+int(px+.5f))*4+3];
            edgeSamples+=alpha>10 && alpha<238;
        }
    }
    assert(0 <= u && u < s && s <= 1 && 0 <= v && v < t && t <= 1);
    int samples = 0;
    for (int j = int(v*(heightPx-1)+.5f); j <= int(t*(heightPx-1)); ++j)
        for (int i = int(u*(widthPx-1)+.5f); i <= int(s*(widthPx-1)); ++i)
            samples += rgba[(j*widthPx+i)*4+3] >= 64;
    assert(samples > 0);
    left = x; top = y; rightEdge = r; bottom = b;
    lastTexture = id;
    lastWidth = r - x;
    ++draws;
    return true;
}
int main() {
    using namespace skfinish;
    int measurements = 0;
    wchar_t longName[] = L"A\U0001f680BCDEFGHIJKLMNOPQRSTUVWXYZ";
    hud_text::FitText(longName, 3, [&](const wchar_t* text) { ++measurements; return int(wcslen(text)); });
    assert(measurements <= 6 && !wcscmp(longName, L"A\u2026"));
    assert(InnerArcRadius(36) == 29 && InnerArcRadius(56) == 49);
    for (int radius = 36; radius <= 180; ++radius) {
        const int inner = InnerArcRadius(radius);
        assert(radius - inner >= (radius + inner) * 3.f / 76.f + 2.f);
    }
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    assert(Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok);
    assert(DigitsWidth(24, L"808") == DigitsWidth(24, L"111"));
    assert(!Digits(0,0,24,0,L"10 ms") && !uploads && !draws);
    held = true;
    assert(!Digits(0,0,24,0,L"10") && !uploads);
    held = false;
    for (int size : {8,12,14,16,17,20,21,22,24,28,32,36,38,46,47,64,94,95,128,192}) {
        checkNative=true;
        edgeSamples=0;
        assert(Digits(0,0,size,0,L"9.4") && edgeSamples>size);
        const int count=uploads;
        assert(Digits(0,0,size,0,L"0123456789:.-+/% ") && uploads==count);
        checkNative=false;
        for (int i = 0; i <= int(Mark::Streak); ++i)
            assert(Icon(Mark(i),0,0,size,0));
    }
    // The zero's middle row crosses two solid stems. Exact-size UVs
    // alone used to leave both edges grey on non-integral stroke widths.
    for (int h : {12,14,16,17,20,21,22,24,28,32,36,38,46}) {
        const int tw = h <= 22 ? 128 : 256;
        const auto& image = images[DigitTexture(h,tw)];
        const auto tile = Glyph(0,h);
        const BYTE* row = image.rgba.data() + 4*((tile.y+h/2)*tw+tile.x);
        int lit = 0;
        for (int col=0;col<tile.w;++col) {
            const BYTE* px = row+4*col;
            assert(px[3]<8 || px[0]<16 || px[0]>247);
            if (px[3]>247 && px[0]>247) ++lit;
        }
        assert(lit>=4 && (row[4*(tile.w/2)]<16 || row[4*(tile.w/2)+3]<8));
    }
    for (int size : {16,22,32,48,78})
        for (int i=0;i<=int(Stamp::Tally);++i)
            assert(Emblem(Stamp(i),0,0,size,RGB(255,250,235)));
    Wash(0,0,100,45,0,103);
    draws=0;
    Tachometer(0,0,120,10,0,0);
    assert(draws==1);
    Tachometer(0,0,120,10,200,0);
    assert(draws==3 && lastWidth==60);
    Tachometer(0,0,120,10,500,0);
    assert(draws==5 && lastWidth==120);
    assert(LastLife(50,50,26,255));
    Ribbon(0,0,162,36,142);
    PrismFrame(0,0,162,36,188,RGB(255,0,0));
    for (int side=0; side<4; ++side) {
        for (int radius : {29,36,49,56,180}) {
            draws=0;
            Arc(0,0,radius,side,0,false,0);
            assert(draws==1);
            Arc(0,0,radius,side,.5f,false,0);
            assert(draws==3);
            if (side==0) assert(left==0 && top>0);
            if (side==1) assert(rightEdge==0 && bottom<0);
            if (side==2) assert(top==0 && rightEdge<0);
            if (side==3) assert(bottom==0 && left>0);
            Arc(0,0,radius,side,.5f,true,0);
            if (side==0) assert(rightEdge==0 && top>0);
            if (side==1) assert(left==0 && bottom<0);
            if (side==2) assert(bottom==0 && rightEdge<0);
            if (side==3) assert(top==0 && left>0);
            Arc(0,0,radius,side,1,true,0);
            assert(draws==6);
        }
    }
    Plate(0,0,220,46,0);
    Funnel(0,0,36,48,.4f,0,255);
    assert(fills == 1); // Funnel cap.
    draws = fills = 0;
    Meter(0,0,100,4,0,0);
    assert(draws == 1);
    Meter(0,0,100,4,.36f,0);
    assert(draws == 3 && lastWidth == 36);
    Meter(0,0,100,4,1.2f,0);
    assert(draws == 5 && lastWidth == 100);
    for (int n : {0, 9, 15, 50}) {
        draws = 0;
        Magazine(0,0,7,9,3,50,n,0);
        assert(draws == (n%10 ? 6 : 5));
    }
    const int loaded=uploads;
    assert(!fills && loaded==21 && allocations==loaded);
    // Two simultaneous large fonts keep their bindings. A third must not
    // thrash both of them each frame; it can recycle an idle texture later.
    for (int i=0;i<30;++i) {
        assert(!Digits(0,0,144,0,L"9.4") && !Digits(0,0,193,0,L"9.4"));
        assert(Digits(0,0,128,0,L"9.4") && Digits(0,0,192,0,L"9.4"));
    }
    assert(uploads==loaded);
    clockMs+=501;
    assert(Digits(0,0,144,0,L"9.4") && uploads==loaded+1 && allocations==loaded);
    ++epoch;
    failed = true;
    assert(!Digits(0,0,24,0,L"10"));
    Meter(0,0,50,4,.5f,0);
    assert(fills == 2 && uploads == loaded+3);
    assert(!Digits(0,0,24,0,L"10") && uploads==loaded+3);
    ++epoch;
    failed = false;
    assert(Digits(0,0,24,0,L"10") && uploads == loaded+4 && allocations == loaded);
    g_surf = &allocations;
    assert(Digits(0,0,24,0,L"10") && uploads == loaded+5 && allocations == loaded+1);
    checkNative=true;
    for (int size : {24, 35, 52, 69, 104, 224, 256, 332}) {
        const int before=uploads, start=draws;
        assert(Stopwatch(0,0,size,0,0.f));
        const int noon=top;
        assert(Stopwatch(0,0,size,0,3.14159f));
        assert(top>noon && uploads==before+1 && draws==start+4);
    }
    assert(allocations==loaded+3);
    held=true;
    assert(!Stopwatch(0,0,52,0,0.f));
    held=false;
    ++epoch;
    failed=true;
    const int before=uploads;
    assert(!Stopwatch(0,0,52,0,0.f) && !Stopwatch(0,0,52,0,1.f));
    assert(uploads==before+1);
    failed=false;
    ++epoch;
    const int laserIds=allocations;
    for (int size : {24,36,38,48,62,63,72,144,152}) {
        const int start=draws;
        assert(LaserSight(2,3,size) && draws==start+1);
        assert(left==2 && top==3 && rightEdge==2+size && bottom==3+size);
        // Inspect the uploaded RGBA, not just the calls. The bright emitter
        // needs a red surround even after converting the GDI+ channel order.
        const auto& lens=images[lastTexture];
        const auto* dot=lens.rgba.data()+4*((1+size*49/112)*lens.w+1+size/2);
        assert(dot[0]>225 && dot[1]>180 && dot[3]>230);
        const auto* red=dot+4*((size+5)/11);
        assert(red[0]>190 && red[0]>red[2]+100 && red[3]>230);
    }
    assert(allocations==laserIds+4);
    // The chapter notice and equipped sight share art but have separate sizes.
    assert(LaserSight(0,0,36) && LaserSight(0,0,38));
    const int ready=uploads;
    for (int frame=0; frame<20; ++frame)
        assert(LaserSight(0,0,36) && LaserSight(0,0,38));
    assert(uploads==ready);
    ++epoch;
    failed=true;
    assert(!LaserSight(0,0,36) && !LaserSight(0,0,36) && uploads==ready+1);
    Gdiplus::GdiplusShutdown(token);
}
'''

if __name__ == "__main__":
    with TemporaryDirectory(prefix="skeeto-hud-art-") as tmp:
        compile_run(SOURCE, Path(tmp), libs=["gdiplus.lib"])
    print("PASS HUD atlas: rasterized glyphs, scale tiers, strips, recovery and Surface lifetime")
