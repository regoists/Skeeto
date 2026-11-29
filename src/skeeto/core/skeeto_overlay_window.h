#pragma once

#include <Windows.h>

namespace Gdiplus { class Bitmap; }

void XhairGdiplusInit();
bool XhairGdiplusReady();
void XhairGdiplusShutdown();

// The Surface texture bake borrows the overlay session until it finishes with GDI+.
struct XhairGdiBorrow {
	bool live;
	XhairGdiBorrow();
	~XhairGdiBorrow();
	XhairGdiBorrow(const XhairGdiBorrow&) = delete;
	XhairGdiBorrow& operator=(const XhairGdiBorrow&) = delete;
};

// These resources belong to the UI thread. Destroy them before its GDI+ session ends.
struct HudLayerSurface {
	HWND hwnd = nullptr;
	HDC dc = nullptr;
	HBITMAP dib = nullptr;
	HGDIOBJ previous = nullptr;
	BYTE* bits = nullptr;
	Gdiplus::Bitmap* bitmap = nullptr;
	int width = 0, height = 0;
	int lastX = 0x7fffffff, lastY = 0x7fffffff;
	bool shown = false;
};
bool HudLayerEnsureWindow(HudLayerSurface& layer);
bool HudLayerEnsureBitmap(HudLayerSurface& layer, int width, int height);
void HudLayerReleaseBitmap(HudLayerSurface& layer);
void HudLayerHide(HudLayerSurface& layer);
void HudLayerDestroyWindow(HudLayerSurface& layer);
