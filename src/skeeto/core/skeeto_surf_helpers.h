#pragma once
// Narrow cross-TU Surface / screen helpers (defs in skeeto_surf_helpers.cpp + client_runtime).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

constexpr int kPaintUiPanels = (1 << 0);
constexpr int kVmtSurfCreateFont = 63;
constexpr int kVmtSurfSetFontGlyphSet = 64;

// Borrowed by native VGUI consumers on the Paint thread.
extern void* g_surf;

bool MenuEnsureSurf();
bool SurfGetScreenSize(int* w, int* h);
void SurfColor(int r, int g, int b, int a);
void SurfLine(int x0, int y0, int x1, int y1);
void SurfFill(int x0, int y0, int x1, int y1);
void SurfText(int x, int y, COLORREF rgb, const wchar_t* text);
void SurfTextAt(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text);
int SurfTextW(const wchar_t* text);
int SurfTextWFont(unsigned long font, const wchar_t* text);
void SurfEnsureFont(int tall);
void SurfEnsureHudFont();
void SurfEnsureHudSubFont();
void SurfDrawColorInvalidate();
void SurfFillFlush();
void SurfWorldNamesFontRefresh();
struct SurfRgbaTextureFactory {
	using CreateId = int(__thiscall*)(void*, bool);
	CreateId create = nullptr;
	void* surface = nullptr;
};
// The caller has already acquired a live Surface on the Paint thread.
SurfRgbaTextureFactory SurfFindRgbaTextureFactory();
void __declspec(noinline) SurfSetTextureRGBA(int id, const unsigned char* rgba, int wide, int tall, int hwFilter);
bool LocalPlayWorldToScreen(const float* world, float* sx, float* sy, int sw, int sh);
int SurfMenuTrackPx();
int SurfGlyphAdvance(unsigned long font, wchar_t ch);
int SurfWrapDesign(int designY, COLORREF rgb, const wchar_t* text, int afterPad = 6);
void SurfEnsureDmgCritFont();
void SurfEnsureDmgFont();
void SurfEnsureFriendlyFireDmgFont();
unsigned long SurfMakeGameFontRaw(int tall, int weight, int flags);

// HUD layout (defs in client_runtime).
int HudClampScale(int s);
int HudScalePx(int base, int scalePct);
unsigned long HudAcquireLayoutFont(int layoutPx, unsigned long* slot, int* slotPx, int weight);
void ClampHudAbsCoord(bool abs, int* ox, int* oy, int oxLo, int oxHi);
void HudPlacePanel(int sw, int sh, int pw, int ph, int align, int ox, int oy, int* x, int* y);
void HudFinalizePos(bool* abs, int* ox, int* oy, int align, int sw, int sh, int pw, int ph, int* x, int* y);


// Paint-thread drawing lease. It shares the outer Paint drawing scope when present.
struct SurfDrawingLease {
    bool owned = false;
    bool ready = false;
    SurfDrawingLease();
    ~SurfDrawingLease();
};
bool SurfEnsureDrawingFns();
bool SurfUiFontsHeld();
int SurfUiFontEpoch();
unsigned long SurfCreateEscMenuFont(int tall, int weight);
bool SurfResizeEscMenuFont(unsigned long font, int tall, int weight);
