"""Lay out and draw the Philosophy and Vision poster on a software Surface.

Compiles the production page, art and shell layout. Checks that every block stays inside
the panel and above the footer in both languages, that settled frames do not typeset or
upload again, and optionally writes the frames: SKEETO_PHILOSOPHY_DUMP=<folder>.
"""
import _fixture_paths  # noqa: F401
import ctypes
from ctypes import wintypes
import os
from pathlib import Path
import re
from tempfile import TemporaryDirectory

from skeeto_core_paths import CLIENT_RUNTIME
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp

runtime = CLIENT_RUNTIME.read_text(encoding="utf-8-sig")
engine = (CORE / "menu/shell/skeeto_menu_paint_engine.cpp").read_text(encoding="utf-8-sig")
routes = (CORE / "menu/shell/skeeto_menu_routes.inl").read_text(encoding="utf-8-sig")
route = re.search(r"SKEETO_MENU_ROUTE\(kMenuPagePhilosophy,.*?PhilosophyPaint\(cText\); footerNav\(\)\)", routes, re.S)
assert route, "the page needs the shared footer"

FIXTURE = r'''
#include <Windows.h>
static DWORD fakeNow = 1000;
#define GetTickCount() fakeNow
#include "menu/pages/skeeto_philosophy_art.cpp"
#include "menu/pages/skeeto_philosophy_menu.cpp"
#include "menu/shell/skeeto_menu_layout.cpp"
#include "shared/skeeto_ui_text.cpp"
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "ole32.lib")

float g_menuScale = 1.f;
int g_menuOx, g_menuOy, g_menuFrameDesignW, g_menuFrameDesignH, g_menuClientCw, g_menuClientCh;
int g_menuContentBottom, g_menuContentRight, g_menuW, g_menuH, g_menuFontTall;
bool g_menuLayoutDry;
unsigned long g_menuFont;
int g_uiFont = 18, g_uiOutline = 0, g_uiAlignX = 1, g_uiAlignY = 1, g_uiSizePct = 100;
int g_uiMenuPosX = -1, g_uiMenuPosY = -1;
int g_menuPage = kMenuPagePhilosophy, g_menuSub = 0;
HWND g_gameHwnd = nullptr;
HWND FindGameWindow() { return nullptr; }
bool MenuEnsureSurf() { return true; }
bool SurfGetScreenSize(int* w, int* h);
void EngClientCmd(const char*) {}
void MenuNavigate(int page, int sub, int, int) { g_menuPage = page; g_menuSub = sub; }

// ---- software Surface
static int W, H, creates, uploads, texW, texH, sr, sg, sb, sa;
static HDC dc;
static DWORD* px;
static std::map<int, std::tuple<int, int, std::vector<BYTE>>> textures;
static const BYTE* tex;
struct Font { HFONT h; int line; };
static std::vector<Font> fonts(1);
static std::map<std::tuple<int, int>, int> fontIds;
void* g_surf = &W;
static int epoch = 1;
int SurfUiFontEpoch() { return epoch; }
bool SurfGetScreenSize(int* w, int* h) { *w = W; *h = H; return true; }
void XhairGdiplusInit() {
    static ULONG_PTR token = 0;
    Gdiplus::GdiplusStartupInput in;
    if (!token) Gdiplus::GdiplusStartup(&token, &in, nullptr);
}
XhairGdiBorrow::XhairGdiBorrow() : live(true) {}
XhairGdiBorrow::~XhairGdiBorrow() {}
static int __fastcall Create(void*, void*, bool) { return ++creates; }
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&Create), g_surf};
}
void SurfSetTextureRGBA(int id, const unsigned char* rgba, int w, int h, int) {
    ++uploads; textures[id] = {w, h, {rgba, rgba + w * h * 4}};
}
bool SurfTryTextureSize(int id, int* w, int* h) { *w = std::get<0>(textures[id]); *h = std::get<1>(textures[id]); return true; }
static void Blend(int x, int y, float r, float g, float b, float a) {
    if (x < 0 || y < 0 || x >= W || y >= H || a <= 0) return;
    BYTE* d = reinterpret_cast<BYTE*>(px + y * W + x);
    d[0] = BYTE(d[0] + (b - d[0]) * a + .5f); d[1] = BYTE(d[1] + (g - d[1]) * a + .5f); d[2] = BYTE(d[2] + (r - d[2]) * a + .5f);
}
void SurfColor(int r, int g, int b, int a) { assert(a >= 0 && a <= 255); sr = r; sg = g; sb = b; sa = a; }
void SurfFill(int x0, int y0, int x1, int y1) {
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) Blend(x, y, float(sr), float(sg), float(sb), sa / 255.f);
}
bool SurfDrawTexturedUv(int x0, int y0, int x1, int y1, int id, float s0, float t0, float s1, float t1) {
    assert(x0 > g_menuOx && y0 > g_menuOy && x1 < g_menuOx + g_menuW && y1 < g_menuOy + g_menuH);
    const auto& texture = textures.at(id);
    texW = std::get<0>(texture); texH = std::get<1>(texture); tex = std::get<2>(texture).data();
    auto at = [](int x, int y) { return &tex[4 * (std::clamp(y, 0, texH - 1) * texW + std::clamp(x, 0, texW - 1))]; };
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) {
        const float u = (s0 + (s1 - s0) * (x + .5f - x0) / (x1 - x0)) * texW - .5f, v = (t0 + (t1 - t0) * (y + .5f - y0) / (y1 - y0)) * texH - .5f;
        const int iu = int(floorf(u)), iv = int(floorf(v));
        const float fu = u - iu, fv = v - iv;
        float c[4]{};
        for (int k = 0; k < 4; ++k) c[k] = (at(iu, iv)[k] * (1 - fu) + at(iu + 1, iv)[k] * fu) * (1 - fv)
            + (at(iu, iv + 1)[k] * (1 - fu) + at(iu + 1, iv + 1)[k] * fu) * fv;
        Blend(x, y, c[0] * sr / 255, c[1] * sg / 255, c[2] * sb / 255, c[3] / 255 * sa / 255);
    }
    return true;
}
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont& slot, int tall, int weight, int flags, const char*) {
    const int size = std::clamp(tall, kSurfOwnedFontMinPx, kSurfOwnedFontMaxPx);
    int& id = fontIds[{size, weight}];
    if (!id) {
        id = int(fonts.size());
        HFONT h = CreateFontW(size, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Tahoma");
        SelectObject(dc, h);
        TEXTMETRICW tm{};
        GetTextMetricsW(dc, &tm);
        fonts.push_back({h, tm.tmHeight});
    }
    slot = {static_cast<unsigned long>(id), size, fonts[id].line, weight, flags, epoch, nullptr};
    return slot.handle;
}
int SurfTextWFont(unsigned long font, const wchar_t* text) {
    SIZE s{};
    SelectObject(dc, fonts[font].h);
    GetTextExtentPoint32W(dc, text, int(wcslen(text)), &s);
    return s.cx;
}
int SurfTextW(const wchar_t* text) { return SurfTextWFont(g_menuFont, text); }
int SurfGlyphAdvance(unsigned long font, wchar_t c) { const wchar_t s[2]{c, 0}; return SurfTextWFont(font, s); }
void SurfTextAt(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text) {
    SelectObject(dc, fonts[font].h);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, rgb);
    TextOutW(dc, x, y, text, int(wcslen(text)));
    GdiFlush();
}
void SurfText(int x, int y, COLORREF rgb, const wchar_t* text) { SurfTextAt(g_menuFont, x, y, rgb, text); }

void MenuUpdateScale();
@@SHELL@@

static void Frame(bool nav) {
    MenuUpdateScale();
    static SurfOwnedHudFont menu;
    g_menuFont = SurfAcquireOwnedHudFont(menu, int(g_uiFont * g_menuScale + .5f), 700, 0);
    g_menuFontTall = menu.px;
    for (int pass = 0; pass < 3; ++pass) {
        g_menuLayoutDry = pass < 2;
        if (g_menuLayoutDry) {
            g_menuContentBottom = g_menuContentRight = 0;
            if (!pass) g_menuFrameDesignW = kMenuDesignW;
        }
        PhilosophyPaint(RGB(255, 255, 255));
        if (pass < 2) { MenuCommitWidthFromContent(); if (pass == 1) MenuCommitContentLayout(); }
    }
    if (!nav) return;
    const int fy = g_menuFrameDesignH - MenuFooterReserve();
    SurfText(MenuSx(14), MenuSy(fy + 6), RGB(255, 220, 100), UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭"));
}

static void Save(const std::string& path) {
    BITMAPFILEHEADER f{0x4D42, DWORD(54 + W * H * 4), 0, 0, 54};
    BITMAPINFOHEADER i{40, W, -H, 1, 32};
    FILE* out = nullptr;
    fopen_s(&out, path.c_str(), "wb");
    assert(out);
    fwrite(&f, 14, 1, out); fwrite(&i, 40, 1, out); fwrite(px, 4, W * H, out);
    fclose(out);
}

static void Require(bool ok, const char* what, const wchar_t* text) {
    if (ok) return;
    printf("FAIL %s: %ls\n", what, text);
    exit(1);
}

// Breaking keeps every character, never splits a Latin word and never strands punctuation.
static void CheckBreaks(const wchar_t* text) {
    int extent[kMaxChars];
    const int n = int(wcslen(text));
    Require(n < kMaxChars, "copy is longer than one block", text);
    for (int i = 0; i < n; ++i) extent[i] = (i ? extent[i - 1] : 0) + (Wide(text[i]) ? 20 : 10);
    for (int width = 220; width < 700; width += 7) for (Fit fit : {Fit::Natural, Fit::Balanced}) {
        Line lines[kMaxLines];
        const int count = BreakBlock(text, extent, n, width, fit, lines);
        if (count == kMaxLines) continue;
        int at = 0;
        for (int i = 0; i < count; ++i) {
            for (; at < lines[i].begin; ++at) Require(text[at] == L' ', "dropped a character", text);
            Require(!ClosesLine(text[at]) && text[at] != L' ', "bad line start", text);
            Require(!i || Wide(text[at]) || Wide(text[at - 1]) || text[at - 1] == L' ', "split a word", text);
            at = lines[i].end;
            const int px = extent[at - 1] - (lines[i].begin ? extent[lines[i].begin - 1] : 0);
            Require(px <= width + 20, "line overflows", text); // one hanging punctuation mark
        }
        Require(at == n, "lost the ending", text);
    }
}

int main(int argc, char** argv) {
    for (int en = 0; en < 2; ++en) {
        g_uiEnglish = en != 0;
        for (const auto& row : {std::cref(kPrinciples), std::cref(kValues)}) for (const Tenet& t : row.get())
            CheckBreaks(UiText(t.body.id, t.body.chinese));
        CheckBreaks(UiText(UiId::AboutTogether, L"我们希望每一位玩家都能够参与其中。无论是提交一行代码、提出一个想法，都能成为推动 Skeeto 前进的力量。"));
    }
    const int sizes[][4] = {{1920, 1080, 18, 100}, {1280, 720, 18, 100}, {1024, 768, 18, 100}, {1280, 1024, 30, 100},
        {2560, 1440, 18, 100}, {3840, 2160, 18, 100}, {1920, 1080, 14, 50}, {800, 600, 18, 100}};
    for (const auto& size : sizes) {
        W = size[0]; H = size[1]; g_uiFont = size[2]; g_uiSizePct = size[3];
        BITMAPINFO info{};
        info.bmiHeader = {40, W, -H, 1, 32};
        dc = CreateCompatibleDC(nullptr);
        HBITMAP bitmap = CreateDIBSection(dc, &info, 0, reinterpret_cast<void**>(&px), nullptr, 0);
        SelectObject(dc, bitmap);
        for (int en = 0; en < 2; ++en) {
            g_uiEnglish = en != 0;
            auto clear = [] { for (int i = 0; i < W * H; ++i) px[i] = 0xFF5C6660u - (i / W * 40 / H) * 0x010101u; GdiFlush(); };
            fakeNow += 16;
            clear();
            LARGE_INTEGER hz, a, b;
            QueryPerformanceFrequency(&hz); QueryPerformanceCounter(&a);
            const int before = uploads;
            // The poster is drawn over several frames; the panel frame itself never waits for it.
            Frame(false);
            QueryPerformanceCounter(&b);
            double worst = 0;
            int frames = 0;
            for (LARGE_INTEGER c, d; ; ++frames) {
                QueryPerformanceCounter(&c);
                const bool done = CurrentPoster(RGB(255, 255, 255), PageScale(), philosophy_art::Acquire(PageScale())).Ready();
                QueryPerformanceCounter(&d);
                worst = (std::max)(worst, (d.QuadPart - c.QuadPart) * 1e3 / hz.QuadPart);
                if (done) break;
                Require(frames < 120, "the poster never finished", L"");
            }
            if (argc > 2) printf("%dx%d @%d%% en=%d: first %.1f ms, then %d frames, worst %.1f ms\n", W, H, size[3], en, (b.QuadPart - a.QuadPart) * 1e3 / hz.QuadPart, frames, worst);
            Require(uploads > before, "the poster was not uploaded", L"");
            if (argc > 2 && !en && W == 1920 && size[3] == 100) { // mid-entrance frame
                fakeNow += 300; Frame(false); fakeNow += 190; clear(); Frame(true);
                Save(std::string(argv[2]) + "\\enter.bmp");
            }
            for (int i = 0; i < 6; ++i) { fakeNow += 200; if (i < 5) PhilosophyPaint(RGB(255, 255, 255)); }
            const int u = uploads;
            clear(); Frame(true);
            Require(uploads == u, "a settled frame uploaded again", L"");
            const float s = PageScale();
            const Poster& poster = CurrentPoster(RGB(255, 255, 255), s, philosophy_art::Acquire(s));
            Require(poster.Ready() && uploads == u, "the poster was not cached", L"");
            const int edge = int(20 * s), tip = MenuSy(g_menuFrameDesignH - MenuFooterReserve()) - g_menuOy;
            int lines = 0;
            for (const Quad& q : poster.quads) {
                if (q.source != Source::Type) continue;
                ++lines;
                if (q.x >= edge && q.x + q.w <= g_menuW - edge && q.y >= edge / 2 && q.y + q.h <= tip) continue;
                printf("FAIL %dx%d @%d%% en=%d: text %d,%d %dx%d outside %dx%d, tip %d\n", W, H, size[3], en, q.x, q.y, q.w, q.h, g_menuW, g_menuH, tip);
                if (argc <= 2) return 1;
            }
            Require(lines >= 30, "missing copy", L"");
            if (argc > 2) Save(std::string(argv[2]) + "\\" + std::to_string(W) + "x" + std::to_string(H) + "_" + std::to_string(size[3])
                + (en ? "_en" : "_zh") + ".bmp");
        }
        DeleteDC(dc);
        DeleteObject(bitmap);
    }
    assert(PhilosophyMenuKey(7) && g_menuPage == kMenuPagePhilosophy);
    assert(PhilosophyMenuKey(0) && g_menuPage == kMenuPageRoot && !PhilosophyMenuKey(0));
    puts("PASS philosophy page: zh/en, 8 layouts");
}
'''


def embed(exe: Path, name: str, data: bytes) -> None:
    """Attach the RCDATA the DLL gets from skeeto_resources.rc."""
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.BeginUpdateResourceW.restype = wintypes.HANDLE
    k.BeginUpdateResourceW.argtypes = [wintypes.LPCWSTR, wintypes.BOOL]
    k.UpdateResourceW.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.LPCWSTR, wintypes.WORD,
                                  ctypes.c_char_p, wintypes.DWORD]
    k.EndUpdateResourceW.argtypes = [wintypes.HANDLE, wintypes.BOOL]
    handle = k.BeginUpdateResourceW(str(exe), False)
    if not (handle and k.UpdateResourceW(handle, 10, name, 0, data, len(data)) and k.EndUpdateResourceW(handle, False)):
        raise ctypes.WinError(ctypes.get_last_error())


rc = (CORE.parent / "skeeto_resources.rc").read_text(encoding="utf-8-sig")
logo = CORE.parent / re.search(r'^SKEETO_LOGO RCDATA "([^"]+)"', rc, re.M)[1].replace("\\\\", "/")
shell = block(runtime, r"^void MenuUpdateScale\(\) \{") + "\n" + block(engine, r"^static void MenuCommitContentLayout\(\) \{")
with TemporaryDirectory(prefix="skeeto-philosophy-") as tmp:
    folder = Path(tmp)
    exe = folder / "fixture.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", FIXTURE.replace("@@SHELL@@", shell))], exe,
                flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS", "/O2"), includes=[CORE])
    embed(exe, "SKEETO_LOGO", logo.read_bytes())
    dump = os.environ.get("SKEETO_PHILOSOPHY_DUMP")
    if dump:
        Path(dump).mkdir(parents=True, exist_ok=True)
    check_fixture(exe, folder, *([Path(dump).resolve()] if dump else []), timeout=240)
