"""Bake the drawn shove HUD atlas and check 1:1 stamp regions."""
import _fixture_paths
import os
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, compile_run

owner = (CORE / "hud/satellite/skeeto_adren_shove_hud.cpp").read_text(encoding="utf-8-sig")
art = (CORE / "hud/satellite/skeeto_shove_hud_art.cpp").read_text(encoding="utf-8-sig")
assert "shove_art::Acquire" in owner
assert "SurfSetTextureRGBA" in art
assert "hud/suites/" not in art

FIXTURE = r"""
#include "hud/satellite/skeeto_shove_hud_art.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")

static ULONG_PTR gdiToken = 0;
void XhairGdiplusInit() {
    if (gdiToken) return;
    Gdiplus::GdiplusStartupInput in;
    Gdiplus::GdiplusStartup(&gdiToken, &in, nullptr);
}
XhairGdiBorrow::XhairGdiBorrow() : live(true) {}
XhairGdiBorrow::~XhairGdiBorrow() {}
void* g_surf = &gdiToken;
int epoch = 1;
int SurfUiFontEpoch() { return epoch; }
int creates = 0, uploads = 0, textureW = 0, textureH = 0;
std::vector<unsigned char> uploaded;
int __fastcall FakeCreate(void*, void*, bool procedural) {
    assert(procedural);
    return ++creates;
}
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&FakeCreate), g_surf};
}
void SurfSetTextureRGBA(int, const unsigned char* rgba, int w, int h, int) {
    ++uploads;
    textureW = w;
    textureH = h;
    uploaded.assign(rgba, rgba + w * h * 4);
}
bool SurfTryTextureSize(int, int* w, int* h) {
    *w = textureW;
    *h = textureH;
    return textureW > 0 && textureH > 0;
}

static int ink(const shove_art::Region& r) {
    int n = 0;
    for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x) {
        const unsigned char* p = uploaded.data() + 4 * ((r.y + y) * textureW + r.x + x);
        if (p[3]) {
            assert(p[0] == 255 && p[1] == 255 && p[2] == 255);
            ++n;
        }
    }
    return n;
}

static void blend(std::vector<unsigned char>& canvas, int cw, int ch,
    int dx, int dy, int dw, int dh, shove_art::Region r, int cr, int cg, int cb, int alpha) {
    if (dw <= 0 || dh <= 0 || r.w <= 0 || r.h <= 0 || alpha <= 0) return;
    for (int y = 0; y < dh; ++y) for (int x = 0; x < dw; ++x) {
        const int sx = r.x + x * r.w / dw;
        const int sy = r.y + y * r.h / dh;
        const unsigned char* src = uploaded.data() + 4 * (sy * textureW + sx);
        const int px = dx + x, py = dy + y;
        if (px < 0 || py < 0 || px >= cw || py >= ch) continue;
        unsigned char* dst = canvas.data() + 4 * (py * cw + px);
        const int sa = src[3] * alpha / 255;
        const int sr = src[0] * cr / 255, sg = src[1] * cg / 255, sb = src[2] * cb / 255;
        dst[0] = (unsigned char)((sr * sa + dst[0] * (255 - sa)) / 255);
        dst[1] = (unsigned char)((sg * sa + dst[1] * (255 - sa)) / 255);
        dst[2] = (unsigned char)((sb * sa + dst[2] * (255 - sa)) / 255);
        dst[3] = 255;
    }
}

static void nine(std::vector<unsigned char>& canvas, int cw, int ch, const shove_art::Atlas& a,
    shove_art::Mark key, int x, int y, int w, int h, int cr, int cg, int cb, int alpha) {
    const auto r = a.marks[key];
    const int c = a.corner;
    blend(canvas, cw, ch, x, y, c, c, {r.x, r.y, c, c}, cr, cg, cb, alpha);
    blend(canvas, cw, ch, x + w - c, y, c, c, {r.x + r.w - c, r.y, c, c}, cr, cg, cb, alpha);
    blend(canvas, cw, ch, x, y + h - c, c, c, {r.x, r.y + r.h - c, c, c}, cr, cg, cb, alpha);
    blend(canvas, cw, ch, x + w - c, y + h - c, c, c, {r.x + r.w - c, r.y + r.h - c, c, c}, cr, cg, cb, alpha);
    blend(canvas, cw, ch, x + c, y, w - 2 * c, c, {r.x + c, r.y, r.w - 2 * c, c}, cr, cg, cb, alpha);
    blend(canvas, cw, ch, x + c, y + h - c, w - 2 * c, c, {r.x + c, r.y + r.h - c, r.w - 2 * c, c}, cr, cg, cb, alpha);
    blend(canvas, cw, ch, x, y + c, c, h - 2 * c, {r.x, r.y + c, c, r.h - 2 * c}, cr, cg, cb, alpha);
    blend(canvas, cw, ch, x + w - c, y + c, c, h - 2 * c, {r.x + r.w - c, r.y + c, c, r.h - 2 * c}, cr, cg, cb, alpha);
    blend(canvas, cw, ch, x + c, y + c, w - 2 * c, h - 2 * c, {r.x + c, r.y + c, r.w - 2 * c, r.h - 2 * c}, cr, cg, cb, alpha);
}

static void writeBmp(const char* path, const std::vector<unsigned char>& rgba, int w, int h) {
    FILE* f = nullptr;
    fopen_s(&f, path, "wb");
    assert(f);
    const int stride = (w * 3 + 3) & ~3;
    const int size = 54 + stride * h;
    unsigned char hdr[54] = {
        'B','M', 0,0,0,0, 0,0,0,0, 54,0,0,0, 40,0,0,0,
        0,0,0,0, 0,0,0,0, 1,0, 24,0
    };
    hdr[2] = (unsigned char)size; hdr[3] = (unsigned char)(size >> 8);
    hdr[4] = (unsigned char)(size >> 16); hdr[5] = (unsigned char)(size >> 24);
    hdr[18] = (unsigned char)w; hdr[19] = (unsigned char)(w >> 8);
    hdr[22] = (unsigned char)h; hdr[23] = (unsigned char)(h >> 8);
    fwrite(hdr, 1, 54, f);
    std::vector<unsigned char> row(stride);
    for (int y = h - 1; y >= 0; --y) {
        memset(row.data(), 0, stride);
        for (int x = 0; x < w; ++x) {
            const unsigned char* p = rgba.data() + 4 * (y * w + x);
            row[x * 3 + 0] = p[2];
            row[x * 3 + 1] = p[1];
            row[x * 3 + 2] = p[0];
        }
        fwrite(row.data(), 1, stride, f);
    }
    fclose(f);
}

int main(int argc, char** argv) {
    assert(argc == 2);
    using namespace shove_art;
    const Atlas* a = Acquire(18, 9, 16, 5);
    assert(a && uploads == 1 && creates == 1);
    assert(a->digitH == 18 && a->pipW == 9 && a->pipH == 16 && a->railH == 5);
    for (int i = 0; i < 10; ++i) {
        const int n = ink(a->digits[i]);
        assert(n > a->digitW && n < a->digitW * a->digitH);
        int holes = 0;
        for (int y = 0; y < a->digits[i].h; ++y) for (int x = 0; x < a->digits[i].w; ++x) {
            const unsigned char* p = uploaded.data() + 4 * ((a->digits[i].y + y) * textureW + a->digits[i].x + x);
            if (!p[3]) ++holes;
        }
        if (i == 0 || i == 8 || i == 6 || i == 9 || i == 4) assert(holes > 0);
    }
    const int pip = ink(a->marks[Pip]), spent = ink(a->marks[PipSpent]);
    assert(pip > spent && spent > a->pipH);
    assert(ink(a->marks[Plate]) > a->marks[Plate].w);
    assert(ink(a->marks[Edge]) > a->corner);
    assert(ink(a->marks[Rail]) > a->railH && ink(a->marks[RailFill]) >= ink(a->marks[Rail]));
    const Atlas* again = Acquire(18, 9, 16, 5);
    assert(again == a && uploads == 1);
    const auto healthy = uploaded;
    RetireFaulted();
    for (int i = 0; i < 100; ++i) assert(!Acquire(18, 9, 16, 5));
    assert(uploads == 1 && creates == 1);
    ++epoch;
    assert(Acquire(18, 9, 16, 5) && uploads == 2 && creates == 1 && uploaded == healthy);
    RetireFaulted();
    Invalidate();
    assert(Acquire(18, 9, 16, 5) && uploads == 3 && creates == 1 && uploaded == healthy);
    for (int digitH : {10, 18, 36, 72, 144}) {
        for (int pipH : {8, 12, 16, 32}) {
            const int pipW = pipH > 14 ? 9 : 7;
            const Atlas* packed = Acquire(digitH, pipW, pipH, pipH >= 16 ? 5 : 3);
            assert(packed);
            assert(packed->digits[8].w == packed->digitW);
        }
    }
    a = Acquire(18, 9, 16, 5);
    assert(a);
    const int padX = 10, padY = 8, pipGap = 3, railGap = 5, colGap = 10, maxP = 6, pen = 3, left = 3;
    const int countW = a->digitW;
    const int rowW = maxP * a->pipW + (maxP - 1) * pipGap;
    const int meterH = a->pipH + railGap + a->railH;
    const int panelW = padX * 2 + countW + colGap + rowW;
    const int panelH = padY * 2 + (a->digitH > meterH ? a->digitH : meterH);
    const int cw = panelW + 24, ch = panelH + 24;
    std::vector<unsigned char> canvas(cw * ch * 4);
    for (int i = 0; i < cw * ch; ++i) {
        canvas[i * 4 + 0] = 46;
        canvas[i * 4 + 1] = 78;
        canvas[i * 4 + 2] = 62;
        canvas[i * 4 + 3] = 255;
    }
    const int x = 12, y = 12;
    nine(canvas, cw, ch, *a, Plate, x, y, panelW, panelH, 8, 12, 16, 100);
    nine(canvas, cw, ch, *a, Edge, x, y, panelW, panelH, 126, 198, 214, 210);
    const int numY = y + (panelH - a->digitH) / 2;
    blend(canvas, cw, ch, x + padX, numY, a->digitW, a->digitH, a->digits[left], 236, 242, 238, 255);
    const int railX = x + padX + countW + colGap;
    const int pipY = y + (panelH - meterH) / 2;
    for (int i = 0; i < maxP; ++i) {
        const int sx = railX + i * (a->pipW + pipGap);
        if (i < pen) blend(canvas, cw, ch, sx, pipY, a->pipW, a->pipH, a->marks[PipSpent], 148, 162, 166, 170);
        else blend(canvas, cw, ch, sx, pipY, a->pipW, a->pipH, a->marks[Pip], 126, 198, 214, 240);
    }
    const int coolY = pipY + a->pipH + railGap;
    blend(canvas, cw, ch, railX, coolY, rowW, a->railH, a->marks[Rail], 148, 162, 166, 160);
    blend(canvas, cw, ch, railX, coolY, int(rowW * 0.46f + .5f), a->railH, a->marks[RailFill], 126, 198, 214, 230);
    char path[520];
    sprintf_s(path, "%s\\preview.bmp", argv[1]);
    writeBmp(path, canvas, cw, ch);
    sprintf_s(path, "%s\\atlas.bmp", argv[1]);
    writeBmp(path, uploaded, textureW, textureH);
    const int dw = 10 * (a->digitW + 2) + 2, dh = a->digitH + 4;
    std::vector<unsigned char> digits(dw * dh * 4);
    for (int i = 0; i < dw * dh; ++i) {
        digits[i * 4 + 0] = 18; digits[i * 4 + 1] = 22; digits[i * 4 + 2] = 24; digits[i * 4 + 3] = 255;
    }
    for (int i = 0; i < 10; ++i)
        blend(digits, dw, dh, 2 + i * (a->digitW + 2), 2, a->digitW, a->digitH, a->digits[i], 236, 242, 238, 255);
    sprintf_s(path, "%s\\digits.bmp", argv[1]);
    writeBmp(path, digits, dw, dh);
    return 0;
}
"""

with TemporaryDirectory(prefix="skeeto-shove-art-") as tmp:
    folder = Path(tmp)
    compile_run(FIXTURE, folder, libs=["gdiplus.lib"])
    dump = os.environ.get("SKEETO_SHOVE_DUMP")
    if dump:
        dest = Path(dump)
        dest.mkdir(parents=True, exist_ok=True)
        for name in ("preview.bmp", "atlas.bmp", "digits.bmp"):
            (dest / name).write_bytes((folder / name).read_bytes())
