#pragma once
// Surface drawing context, screen, textures and text.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

constexpr int kFontFlagAntiAlias = 0x010;
constexpr int kFontFlagDropShadow = 0x080;
constexpr int kFontFlagOutline = 0x200;

constexpr int kPaintUiPanels = (1 << 0);
constexpr int kVmtSurfCreateFont = 63;
constexpr int kVmtSurfSetFontGlyphSet = 64;
constexpr int kVmtSurfDrawSetColor = 11;
constexpr int kVmtSurfDrawFilledRect = 12;
constexpr int kVmtSurfDrawOutlinedRect = 14;
constexpr int kVmtSurfDrawLine = 15;
constexpr int kVmtSurfDrawSetTextFont = 17;
constexpr int kVmtSurfDrawSetTextColor = 19;
constexpr int kVmtSurfDrawSetTextPos = 20;
constexpr int kVmtSurfDrawPrintText = 22;
constexpr int kVmtSurfDrawSetTextureFile = 27;
constexpr int kVmtSurfDrawSetTextureRGBA = 28;
constexpr int kVmtSurfDrawSetTexture = 29;
constexpr int kVmtSurfDrawGetTextureSize = 30;
constexpr int kVmtSurfDrawTexturedRect = 31;
constexpr int kVmtSurfDrawTexturedSubRect = 98;
constexpr int kVmtSurfDrawSetTextureRGBAEx = 116;
constexpr int kVmtSurfDrawSetTextureMaterial = 158;
constexpr int kVmtSurfIsTextureIDValid = 32;
constexpr int kVmtSurfCreateNewTextureID = 34;
constexpr int kVmtSurfGetScreenSize = 35;
constexpr int kVmtSurfGetFontTall = 66;
constexpr int kVmtSurfGetTextSize = 72;

// Borrowed by native VGUI consumers on the Paint thread.
extern void* g_surf;

bool MenuEnsureSurf();
bool SurfGetScreenSize(int* w, int* h);
void SurfColor(int r, int g, int b, int a);
void SurfLine(int x0, int y0, int x1, int y1);
void SurfFill(int x0, int y0, int x1, int y1);

// Menu layout selects the default text style on Paint. All users of its exact
// HFont share the same tracking when measuring and drawing, including HUDs.
struct SurfDefaultText {
	unsigned long font = 0;
	int tall = 0;
	int flags = -1;
	int trackPx = 0;
};
extern SurfDefaultText g_surfDefaultText;

void SurfText(int x, int y, COLORREF rgb, const wchar_t* text);
void SurfTextAt(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text);
void SurfTextAtAlpha(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text, int alpha);
int SurfTextW(const wchar_t* text);
int SurfTextWFont(unsigned long font, const wchar_t* text);
void SurfDrawColorInvalidate();
void SurfFillFlush();
struct SurfRgbaTextureFactory {
	using CreateId = int(__thiscall*)(void*, bool);
	CreateId create = nullptr;
	void* surface = nullptr;
};
// The caller has already acquired a live Surface on the Paint thread.
SurfRgbaTextureFactory SurfFindRgbaTextureFactory();
void __declspec(noinline) SurfSetTextureRGBA(int id, const unsigned char* rgba, int wide, int tall, int hwFilter);
// Paint-only filtered upload for an existing texture. A stale ID can fail in the renderer.
bool SurfTryUploadRgba(int id, const unsigned char* data, int width, int height);
int SurfGlyphAdvance(unsigned long font, wchar_t ch);
void SurfColorSwatch(int x, int y, int w, int h, COLORREF fill);
unsigned long SurfMakeGameFontRaw(int tall, int weight, int flags, const char* face = nullptr);
bool SurfTryTextureSize(int id, int* tw, int* th);
bool SurfSetTextureBGRX(int id, const unsigned char* bgrx, int wide, int tall);
void SurfClearTexture();
bool SurfApplyGlyphFace(void* surf,
	bool(__thiscall* glyph)(void*, unsigned long, const char*, int, int, int, int, int, int, int),
	unsigned long font, int tall, int weight, int flags, const char* face = nullptr);
extern bool g_sktUiFontsHold;

struct SurfPaintDrawingScope {
	SurfPaintDrawingScope* previous;
	bool active = false;
	bool ready = false;
	bool owned = false;
	SurfPaintDrawingScope();
	~SurfPaintDrawingScope();
	bool Touch();
	void Suspend();
};
extern thread_local SurfPaintDrawingScope* g_surfPaintDrawingScope;
inline bool SurfDrawingTouch() {
	return !g_surfPaintDrawingScope || g_surfPaintDrawingScope->Touch();
}

struct SurfScreenPaintCacheScope {
	SurfScreenPaintCacheScope();
	~SurfScreenPaintCacheScope();
private:
	bool prevActive;
	bool prevKnown;
	int prevW;
	int prevH;
};

void SurfOutline(int x0, int y0, int x1, int y1);
// For a caller-owned ID outside the HUD material cache. Skipping an
// unavailable Surface is distinct from a fault during the engine draw.
enum class SurfTextureDrawResult { Skipped, Drawn, Fault };
SurfTextureDrawResult SurfDrawOwnedTexture(int x0, int y0, int x1, int y1, int id);
void SurfDrawTextured(int x0, int y0, int x1, int y1, int id);
bool SurfDrawTexturedUv(int x0, int y0, int x1, int y1, int id, float s0, float t0, float s1, float t1);
void SurfDrawArc(int cx, int cy, int r, float a0, float a1, int segs, int rr, int gg, int bb, int aa);
int SurfHudMat(const char* mat);
bool SurfHudMatSize(int id, int* tw, int* th);
unsigned long SurfAcquireWorldNamesFont(int tall, int* linePx);

// Paint-thread drawing lease. It shares the outer Paint drawing scope when present.
struct SurfDrawingLease {
    bool owned = false;
    bool ready = false;
    SurfDrawingLease();
    ~SurfDrawingLease();
};
bool SurfEnsureDrawingFns();
bool SurfUiFontsHeld();
extern int g_sktFontEpoch;
int SurfUiFontEpoch();
unsigned long SurfCreateEscMenuFont(int tall, int weight);
constexpr int kSurfOwnedFontMinPx = 12;
constexpr int kSurfOwnedFontMaxPx = 192;

// Per-role fast lookup of an exact Surface font. A custom face must have static lifetime.
struct SurfOwnedHudFont {
	unsigned long handle = 0;
	int px = 0;
	int linePx = 0;
	int weight = 0;
	int flags = 0;
	int epoch = 0;
	const char* face = nullptr;
};
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont& slot, int tall, int weight, int flags, const char* face = nullptr);
unsigned long HudAcquireLayoutFont(int layoutPx, SurfOwnedHudFont& slot, int weight);

// Equal fixed font specifications share a handle across translation units.
template<int Px, int Weight, int Flags>
unsigned long SurfAcquireFixedFont() {
	static_assert(Px >= kSurfOwnedFontMinPx && Px <= kSurfOwnedFontMaxPx);
	static SurfOwnedHudFont font;
	return SurfAcquireOwnedHudFont(font, Px, Weight, Flags);
}

bool SurfResizeEscMenuFont(unsigned long font, int tall, int weight);
