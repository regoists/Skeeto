#include "skeeto_overlay_window.h"
#include "skeeto_runtime.h"

#include <gdiplus.h>
#include <new>

static ULONG_PTR g_gdiplusToken = 0;
static std::atomic_bool g_gdiplusOk{false};
static SRWLOCK g_xhairGdiLock = SRWLOCK_INIT;

void XhairGdiplusInit() {
	if (g_gdiplusOk) return;
	AcquireSRWLockExclusive(&g_xhairGdiLock);
	if (!g_gdiplusOk && g_run.load(std::memory_order_acquire)) {
		Gdiplus::GdiplusStartupInput in;
		g_gdiplusOk = (Gdiplus::GdiplusStartup(&g_gdiplusToken, &in, nullptr) == Gdiplus::Ok);
		Log("xhair gdiplus=%d", g_gdiplusOk ? 1 : 0);
	}
	ReleaseSRWLockExclusive(&g_xhairGdiLock);
}

// Only the infrequent HUD texture bake borrows the UI's GDI+ session.
// Its scope ends before texture upload / any Source call; no per-frame lock.
XhairGdiBorrow::XhairGdiBorrow() {
	AcquireSRWLockShared(&g_xhairGdiLock);
	live = g_run.load(std::memory_order_acquire) && g_gdiplusOk.load();
}

XhairGdiBorrow::~XhairGdiBorrow() {
	ReleaseSRWLockShared(&g_xhairGdiLock);
}

bool XhairGdiplusReady() {
	return g_gdiplusOk.load();
}

void XhairGdiplusShutdown() {
	AcquireSRWLockExclusive(&g_xhairGdiLock);
	if (g_gdiplusOk) {
		Gdiplus::GdiplusShutdown(g_gdiplusToken);
		g_gdiplusOk = false; g_gdiplusToken = 0;
	}
	ReleaseSRWLockExclusive(&g_xhairGdiLock);
}

static const wchar_t* kHudLayerClass = L"SkeetoHudLayerWnd";

static LRESULT CALLBACK HudLayerWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg) {
	case WM_PAINT: {
		PAINTSTRUCT ps{};
		BeginPaint(hwnd, &ps);
		EndPaint(hwnd, &ps);
		return 0;
	}
	case WM_ERASEBKGND: return 1;
	case WM_NCHITTEST: return HTTRANSPARENT;
	case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
	default: return DefWindowProcW(hwnd, msg, wp, lp);
	}
}

void HudLayerReleaseBitmap(HudLayerSurface& layer) {
	if (layer.bitmap) {
		layer.bitmap->~Bitmap();
		::operator delete(layer.bitmap);
		layer.bitmap = nullptr;
	}
	if (layer.dc && layer.previous) {
		SelectObject(layer.dc, layer.previous);
		layer.previous = nullptr;
	}
	if (layer.dib) { DeleteObject(layer.dib); layer.dib = nullptr; }
	if (layer.dc) { DeleteDC(layer.dc); layer.dc = nullptr; }
	layer.bits = nullptr;
	layer.width = layer.height = 0;
}

void HudLayerDestroyWindow(HudLayerSurface& layer) {
	HWND hwnd = layer.hwnd;
	layer.hwnd = nullptr;
	layer.shown = false;
	layer.lastX = layer.lastY = 0x7fffffff;
	if (hwnd && IsWindow(hwnd)) DestroyWindow(hwnd);
	HudLayerReleaseBitmap(layer);
}

bool HudLayerEnsureWindow(HudLayerSurface& layer) {
	if (layer.hwnd && IsWindow(layer.hwnd)) return true;
	WNDCLASSEXW wc{};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = HudLayerWndProc;
	wc.hInstance = GetModuleHandleW(nullptr);
	wc.lpszClassName = kHudLayerClass;
	wc.hCursor = nullptr;
	RegisterClassExW(&wc);
	layer.hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW
		| WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
		kHudLayerClass, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, wc.hInstance, nullptr);
	if (!layer.hwnd) return false;
	SetWindowPos(layer.hwnd, HWND_TOPMOST, 0, 0, 0, 0,
		SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_HIDEWINDOW);
	layer.shown = false;
	return true;
}

bool HudLayerEnsureBitmap(HudLayerSurface& layer, int width, int height) {
	if (width < 1 || height < 1 || width > 1024 || height > 1024) return false;
	if (layer.bitmap && layer.width == width && layer.height == height) return true;
	HudLayerReleaseBitmap(layer);
	HDC screen = GetDC(nullptr);
	if (!screen) return false;
	layer.dc = CreateCompatibleDC(screen);
	BITMAPINFO bmi{};
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = width;
	bmi.bmiHeader.biHeight = -height;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;
	void* bits = nullptr;
	if (layer.dc)
		layer.dib = CreateDIBSection(layer.dc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (layer.dib && layer.dc)
		layer.previous = SelectObject(layer.dc, layer.dib);
	if (!layer.dib || !layer.dc || !bits || !layer.previous || layer.previous == HGDI_ERROR) {
		ReleaseDC(nullptr, screen);
		HudLayerReleaseBitmap(layer);
		return false;
	}
	layer.bits = (BYTE*)bits;
	layer.width = width;
	layer.height = height;
	void* bitmapStorage = ::operator new(sizeof(Gdiplus::Bitmap), std::nothrow);
	if (bitmapStorage)
		layer.bitmap = ::new (bitmapStorage) Gdiplus::Bitmap(width, height, width * 4,
			PixelFormat32bppPARGB, layer.bits);
	ReleaseDC(nullptr, screen);
	if (!layer.bitmap || layer.bitmap->GetLastStatus() != Gdiplus::Ok) {
		HudLayerReleaseBitmap(layer);
		return false;
	}
	return true;
}

void HudLayerHide(HudLayerSurface& layer) {
	if (!layer.hwnd || !layer.shown) return;
	if (SetWindowPos(layer.hwnd, nullptr, 0, 0, 0, 0,
		SWP_HIDEWINDOW | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER))
		layer.shown = false;
}
