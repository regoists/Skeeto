"""Reassemble the Surface draws at screen resolution and check artwork and original QR codes."""
import _fixture_paths  # noqa: F401
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp, embed_rc, write_cpp

FIXTURE = r'''
#include "menu/pages/skeeto_support.cpp"
#include "shared/skeeto_ui_text.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")

struct Texture {
    int width = 0, height = 0, generation = -1;
    std::vector<BYTE> rgba;
};
std::vector<Texture> textures(1);  // index zero is not issued
int epoch, uploads, originX, originY, w, h;
void* g_surf = &epoch;
std::vector<BYTE> pixels, covered;

int SurfUiFontEpoch() { return epoch; }
void XhairGdiplusInit() {}
XhairGdiBorrow::XhairGdiBorrow() : live(true) {}
XhairGdiBorrow::~XhairGdiBorrow() {}
static int __fastcall Create(void*, void*, bool) {
    textures.emplace_back();
    return int(textures.size()) - 1;
}
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&Create), g_surf};
}
void SurfSetTextureRGBA(int id, const unsigned char* rgba, int width, int height, int) {
    assert(id > 0 && id < int(textures.size()) && width > 0 && height > 0);
    ++uploads;
    auto& tile = textures[id];
    tile.width = width;
    tile.height = height;
    tile.generation = epoch;
    tile.rgba.assign(rgba, rgba + width * height * 4);
}
bool SurfTryTextureSize(int id, int* x, int* y) {
    if (id <= 0 || id >= int(textures.size())) return false;
    *x = textures[id].width;
    *y = textures[id].height;
    return *x > 0 && *y > 0;
}
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) { assert(false && "unexpected fallback panel"); }
int SurfTextW(const wchar_t*) { return 100; }
void SurfText(int, int, COLORREF, const wchar_t*) { assert(false && "postcard unavailable"); }

// Surface maps 0..1 between the outer texel centres. Corrected UVs can
// extend just past 0 or 1, but every sampled edge must be a pixel boundary.
int Edge(float uv, int size) {
    const double coord = .5 + double(uv) * (size - 1);
    const int edge = int(std::lround(coord));
    assert(std::abs(coord - edge) < .001 && edge >= 0 && edge <= size);
    return edge;
}
bool SurfDrawTexturedUv(int x, int y, int right, int bottom, int id, float u, float v, float s, float t) {
    assert(id > 0 && id < int(textures.size()));
    const auto& tile = textures[id];
    assert(tile.generation == epoch);
    const int sx = Edge(u, tile.width), sy = Edge(v, tile.height);
    const int dx = x - originX, dy = y - originY, dw = right - x, dh = bottom - y;
    assert(dw > 0 && dh > 0 && dx >= 0 && dy >= 0 && dx + dw <= w && dy + dh <= h);
    assert(Edge(s, tile.width) - sx == dw && Edge(t, tile.height) - sy == dh);
    for (int row = 0; row < dh; ++row) {
        const int dst = (dy + row) * w + dx, src = (sy + row) * tile.width + sx;
        for (int col = 0; col < dw; ++col) ++covered[dst + col];
        std::memcpy(pixels.data() + 4 * dst, tile.rgba.data() + 4 * src, 4 * dw);
    }
    return true;
}

void Render(int x, int y) {
    originX = x;
    originY = y;
    pixels.assign(w * h * 4, 0);
    covered.assign(w * h, 0);
    sksupport::Paint(x, y, w, h);
    for (BYTE count : covered) assert(count == 1 && "gap or overlap between on-screen tiles");
}

void SwapRedBlue(std::vector<BYTE>& image) {
    for (size_t i = 0; i < image.size(); i += 4) std::swap(image[i], image[i + 2]);
}

void CheckCode(const std::wstring& source, int center, int modules) {
    Gdiplus::Bitmap image(source.c_str());
    assert(image.GetWidth() == 10 * modules && image.GetHeight() == 10 * modules);
    int cell = w * 146 / (1000 * modules), side = cell * modules;
    assert(cell >= 2);
    int left = w * center / 1000 - side / 2, top = h * 263 / 540 - side / 2;
    assert(left >= 0 && top >= 0 && left + side <= w && top + side <= h);
    for (int row = 0; row < modules; ++row) for (int col = 0; col < modules; ++col) {
        Gdiplus::Color c;
        assert(image.GetPixel(10 * col + 5, 10 * row + 5, &c) == Gdiplus::Ok);
        if (row < 4 || col < 4 || row >= modules - 4 || col >= modules - 4)
            assert(c.GetR() == 255 && c.GetG() == 255 && c.GetB() == 255);
        for (int i = 0; i < cell; ++i) for (int j = 0; j < cell; ++j) {
            const BYTE* p = &pixels[4 * ((top + row * cell + i) * w + left + col * cell + j)];
            assert(p[0] == c.GetR() && p[1] == c.GetG() && p[2] == c.GetB() && p[3] == 255);
        }
    }
}

void Save(const std::wstring& name) {
    const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    SwapRedBlue(pixels);
    Gdiplus::Bitmap bmp(w, h, 4 * w, PixelFormat32bppARGB, pixels.data());
    assert(bmp.Save(name.c_str(), &png, nullptr) == Gdiplus::Ok);
}

int wmain(int argc, wchar_t** argv) {
    ULONG_PTR token;
    Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&token, &input, nullptr);
    const std::wstring path = argv[1];
    std::vector<BYTE> reference;
    // The numbered menu centres the panel and reserves room for its Back hint.
    for (auto screen : {POINT{640,480}, POINT{1280,720}, POINT{1920,1080}, POINT{2560,1440},
                        POINT{3440,1440}, POINT{7680,4320}}) {
        const auto p = sksupport::Layout(screen.x, screen.y);
        assert(p.w == (std::min)({int(screen.x)*80/100, int(screen.y)*78/54, 4096}));
        assert(p.h == p.w*54/100 && p.h <= screen.y*78/100);
        assert(p.x == (screen.x-p.w)/2 && p.y == (screen.y-p.h)/2);
    }
    const int screens[][2] = {
        {640, 345}, {1000, 540}, {1024, 553}, {1025, 553},
        {1536, 829}, {1896, 1024}, {2048, 1105}, {3072, 1658},
    };
    for (const auto& size : screens) for (bool en : {false, true}) {
        w = size[0];
        h = size[1];
        g_uiEnglish = en;
        // Compare the composed screen with a single native-resolution raster.
        // This also catches misplaced crops with perfect geometric coverage.
        reference.assign(w * h * 4, 0);
        assert(sksupport::Bake(reference.data(), w * 4, w, h, en));
        SwapRedBlue(reference);
        Render(25, 10);
        assert(pixels == reference);
        const int cachedUploads = uploads;
        const size_t cachedIds = textures.size();
        Render(45, 38);
        assert(uploads == cachedUploads && textures.size() == cachedIds && pixels == reference);
        CheckCode(path + L"/wechat.png", 562, 41);
        CheckCode(path + L"/alipay.png", 722, 41);
        CheckCode(path + L"/afdian.png", 882, 45);
        if (argc > 2) Save(std::wstring(argv[2]) + L"/support-" + std::to_wstring(w)
            + (en ? L"-en.png" : L"-zh.png"));
    }
    const size_t ids = textures.size();
    const int before = uploads;
    ++epoch;
    Render(15, 12);
    assert(textures.size() == ids && uploads > before && pixels == reference);
    Gdiplus::GdiplusShutdown(token);
    puts("PASS support postcard: 1:1 Surface composition, seamless coverage, QR data + quiet zones, zh/en, reuse, invalidation");
}
'''

with TemporaryDirectory(prefix="skeeto-support-") as tmp:
    folder = Path(tmp)
    exe = folder / "support.exe"
    compile_cpp([write_cpp(folder / "support.cpp", FIXTURE)], exe, flags=(*CPP17, "/O2"), includes=[CORE])
    for name in ("SKEETO_LOGO", "SKEETO_SUPPORT_DUSK", "SKEETO_SUPPORT_WECHAT", "SKEETO_SUPPORT_ALIPAY", "SKEETO_SUPPORT_AFDIAN"):
        embed_rc(exe, name)
    dump = os.environ.get("SKEETO_SUPPORT_DUMP")
    if dump:
        Path(dump).mkdir(parents=True, exist_ok=True)
    check_fixture(exe, CORE.parents[2] / "packages/Skeeto-dev/Skeeto/Sponsor",
                  *([Path(dump).resolve()] if dump else []))
