// Surface drawing context, text, primitives and screen access.
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_memread.h"
#include "platform/skeeto_vgui_panel.h"
#include "shared/skeeto_fcvar_bits.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string_view>
#include <tuple>

void* g_surf = nullptr;
SurfDefaultText g_surfDefaultText{};

thread_local SurfPaintDrawingScope* g_surfPaintDrawingScope = nullptr;

bool MenuEnsureSurf() {
	if (g_surf) return true;
	g_surf = GetIface("vguimatsurface.dll", "VGUI_Surface031");
	return g_surf && IfaceAlive(g_surf);
}

static thread_local bool g_surfScreenPaintCacheActive = false;
static thread_local bool g_surfScreenPaintCacheKnown = false;
static thread_local int g_surfScreenPaintCacheW = 0;
static thread_local int g_surfScreenPaintCacheH = 0;

SurfScreenPaintCacheScope::SurfScreenPaintCacheScope()
	: prevActive(g_surfScreenPaintCacheActive), prevKnown(g_surfScreenPaintCacheKnown),
	prevW(g_surfScreenPaintCacheW), prevH(g_surfScreenPaintCacheH) {
	g_surfScreenPaintCacheActive = true;
	g_surfScreenPaintCacheKnown = false;
}
SurfScreenPaintCacheScope::~SurfScreenPaintCacheScope() {
	g_surfScreenPaintCacheActive = prevActive;
	g_surfScreenPaintCacheKnown = prevKnown;
	g_surfScreenPaintCacheW = prevW;
	g_surfScreenPaintCacheH = prevH;
}

// CMatSystemSurface::StartDrawing / FinishDrawing are non-virtual. During
// V_RenderVGuiOnly (loading image) EngineVGui::Paint closes the surface context
// before returning, so post-Paint ISurface draws are no-ops unless we reopen it.
// Resolved once from vguimatsurface.dll (L4D2 binary layout verified locally).
using SurfDrawingFn = void(__thiscall*)(void*);
static SurfDrawingFn g_surfStartDrawing = nullptr;
static SurfDrawingFn g_surfFinishDrawing = nullptr;
static volatile uint8_t* g_surfInDrawing = nullptr;
static int g_surfDrawingResolved = 0; // 0 unknown, 1 ok, -1 fail
using SurfGetPanelFn = unsigned int(__thiscall*)(void*);
using SurfPushPanelFn = void(__thiscall*)(void*, unsigned int, bool);
using SurfPopPanelFn = void(__thiscall*)(void*, unsigned int);
static SurfGetPanelFn g_surfGetDrawingPanel = nullptr;
static SurfPushPanelFn g_surfPushDrawingPanel = nullptr;
static SurfPopPanelFn g_surfPopDrawingPanel = nullptr;
static SurfDrawingFn g_surfFlushDrawingText = nullptr;
static int g_surfDrawingPanelResolved = 0;
static thread_local unsigned int g_surfOwnedDrawingPanel = 0;

static bool SurfEnsureDrawingPanelFns() {
	if (g_surfDrawingPanelResolved) return g_surfDrawingPanelResolved > 0;
	g_surfDrawingPanelResolved = -1;
	HMODULE mod = GetModuleHandleA("vguimatsurface.dll");
	if (!mod || !g_surf) return false;
	__try {
		auto* base = reinterpret_cast<const uint8_t*>(mod);
		auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
		auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
		if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
		const size_t imageBytes = nt->OptionalHeader.SizeOfImage;
		const int slots[] = { kSurfGetEmbeddedPanel, 8, 9, 24 };
		const size_t spans[] = { 7, 0x13E, 0x9B, 0x83 };
		const uint8_t* fn[4]{};
		for (int i = 0; i < 4; ++i) {
			fn[i] = reinterpret_cast<const uint8_t*>(VGet(g_surf, slots[i]));
			const uintptr_t addr = reinterpret_cast<uintptr_t>(fn[i]);
			const uintptr_t first = reinterpret_cast<uintptr_t>(base);
			if (!fn[i] || addr < first || addr - first >= imageBytes
				|| spans[i] > imageBytes - (addr - first) || !IsExec((void*)fn[i])) return false;
		}
		// Verified retail x86 root getter / PushMakeCurrent / PopMakeCurrent /
		// DrawFlushText. Older L4D2 has no SDK-2013 Get/SetClippingRect extension.
		static const uint8_t root[] = { 0x8B,0x81,0x44,0x02,0,0,0xC3 };
		static const uint8_t push[] = { 0x55,0x8B,0xEC,0x83,0xEC,0x3C,0xA1 };
		static const uint8_t pop[] = { 0x56,0x57,0x8B,0xF9,0x83,0xBF,0xA4,0x02,0x01,0,0 };
		static const uint8_t flush[] = { 0x55,0x8B,0xEC,0x51,0x56,0x8B,0xF1,0x83,0xBE,0xA4,0x02,0x01,0,0 };
		static const uint8_t ret8[] = { 0xC2,8,0 }, ret4[] = { 0xC2,4,0 };
		if (memcmp(fn[0], root, sizeof(root)) || memcmp(fn[1], push, sizeof(push))
			|| memcmp(fn[2], pop, sizeof(pop)) || memcmp(fn[3], flush, sizeof(flush))
			|| memcmp(fn[1] + 0x13B, ret8, sizeof(ret8))
			|| memcmp(fn[2] + 0x98, ret4, sizeof(ret4)) || fn[3][0x82] != 0xC3) return false;
		g_surfGetDrawingPanel = reinterpret_cast<SurfGetPanelFn>(const_cast<uint8_t*>(fn[0]));
		g_surfPushDrawingPanel = reinterpret_cast<SurfPushPanelFn>(const_cast<uint8_t*>(fn[1]));
		g_surfPopDrawingPanel = reinterpret_cast<SurfPopPanelFn>(const_cast<uint8_t*>(fn[2]));
		g_surfFlushDrawingText = reinterpret_cast<SurfDrawingFn>(const_cast<uint8_t*>(fn[3]));
		g_surfDrawingPanelResolved = 1;
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static uint8_t* SurfDrawingSharedFlag(const uint8_t* start, const uint8_t* finish,
	const uint8_t* base, size_t imageBytes) {
	uint8_t* found = nullptr;
	for (size_t i = 0; i + 7 <= 0x100; ++i) {
		if (start[i] != 0xC6 || start[i + 1] != 0x05 || start[i + 6] != 1) continue;
		uint32_t address = 0;
		memcpy(&address, start + i + 2, sizeof(address));
		if ((uintptr_t)address < (uintptr_t)base || (uintptr_t)address - (uintptr_t)base >= imageBytes) continue;
		for (size_t j = 0; j + 7 <= 0xC0; ++j) {
			if (finish[j] != 0xC6 || finish[j + 1] != 0x05 || finish[j + 6] != 0) continue;
			uint32_t other = 0;
			memcpy(&other, finish + j + 2, sizeof(other));
			if (other != address) continue;
			if (found && found != (uint8_t*)(uintptr_t)address) return nullptr;
			found = (uint8_t*)(uintptr_t)address;
		}
	}
	return found;
}

bool SurfEnsureDrawingFns() {
	if (g_surfDrawingResolved) return g_surfDrawingResolved > 0;
	g_surfDrawingResolved = -1;
	HMODULE mod = GetModuleHandleA("vguimatsurface.dll");
	if (!mod) return false;
	auto* dos = (IMAGE_DOS_HEADER*)mod;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
	auto* nt = (IMAGE_NT_HEADERS*)((uint8_t*)mod + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
	uint8_t* base = (uint8_t*)mod;
	const size_t n = nt->OptionalHeader.SizeOfImage;
	// Prologue shared by several nearby helpers; the real StartDrawing also
	// stores g_bInDrawing=1 (C6 05 .. 01). First hit alone is a FALSE match.
	static const uint8_t kStart[] = {
		0x55, 0x8B, 0xEC, 0x6A, 0xFF, 0x68, 0, 0, 0, 0,
		0x64, 0xA1, 0, 0, 0, 0, 0x50, 0x83, 0xEC, 0x14, 0x56, 0x57
	};
	static const char kStartMask[] = "xxxxxx????xx????xxxxxx";
	const size_t m = sizeof(kStart);
	const uint8_t* start = nullptr;
	const uint8_t* finish = nullptr;
	uint8_t* flag = nullptr;
	const auto* sections = IMAGE_FIRST_SECTION(nt);
	for (unsigned int si = 0; si < nt->FileHeader.NumberOfSections; ++si) {
		const auto& section = sections[si];
		if (!(section.Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
		const size_t first = section.VirtualAddress;
		if (first >= n) continue;
		const size_t span = section.Misc.VirtualSize < n - first ? section.Misc.VirtualSize : n - first;
		// Only executable sections; every function-body read remains inside it.
		for (size_t i = first; i + 0x4C0 <= first + span; ++i) {
			bool ok = true;
			for (size_t j = 0; j < m; ++j) {
				if (kStartMask[j] == 'x' && base[i + j] != kStart[j]) { ok = false; break; }
			}
			if (!ok) continue;
			const uint8_t* cand = base + i;
			if (!IsExec((void*)cand)) continue;
			for (const uint8_t* p = cand + 0x100; p < cand + 0x400; ++p) {
				if (p[0] != 0x55 || p[1] != 0x8B || p[2] != 0xEC || p[3] != 0x6A || p[4] != 0xFF)
					continue;
				if (!IsExec((void*)p)) continue;
				uint8_t* shared = SurfDrawingSharedFlag(cand, p, base, n);
				if (!shared) continue;
				MEMORY_BASIC_INFORMATION mbi{};
				if (!skmem::Query(shared, &mbi, (uintptr_t)_ReturnAddress()) || mbi.State != MEM_COMMIT
					|| (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))
					|| !(mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) continue;
				// Reject ambiguous function pairs instead of accepting the first SEH.
				if (start && (start != cand || finish != p || flag != shared)) return false;
				start = cand; finish = p; flag = shared;
			}
		}
	}
	if (!start || !finish || !flag) {
		Log("surf: unique StartDrawing/FinishDrawing/shared flag not found");
		return false;
	}
	g_surfStartDrawing = (SurfDrawingFn)start;
	g_surfFinishDrawing = (SurfDrawingFn)finish;
	g_surfInDrawing = flag;
	g_surfDrawingResolved = 1;
	Log("chapstats: StartDrawing=%p FinishDrawing=%p", start, finish);
	return true;
}

static bool SurfDrawingBegin(bool* owned) {
	if (!owned) return false;
	*owned = false;
	if (!MenuEnsureSurf() || !SurfEnsureDrawingFns() || !g_surfInDrawing
		|| !SurfEnsureDrawingPanelFns()) return false;
	__try {
		// Retail PaintTraverseEx uses this same ownership rule: an already open
		// context is borrowed, never restarted or finished by the nested caller.
		if (*g_surfInDrawing) return true;
		// Query the current factory-owned root each acquisition; never retain its
		// VPANEL across maps. StartDrawing alone leaves the old software clip bounds.
		const unsigned int panel = g_surfGetDrawingPanel(g_surf);
		if (!panel) return false;
		g_surfStartDrawing(g_surf);
		*owned = *g_surfInDrawing != 0;
		if (*owned) {
			g_surfPushDrawingPanel(g_surf, panel, false);
			g_surfOwnedDrawingPanel = panel;
		}
		return *owned;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_surfDrawingResolved = -1;
		return false;
	}
}

static void SurfDrawingEnd(bool owned) {
	if (!owned || !g_surf || !g_surfFinishDrawing || !g_surfInDrawing) return;
	const unsigned int panel = g_surfOwnedDrawingPanel;
	g_surfOwnedDrawingPanel = 0;
	// Retail Pop submits pending glyphs before changing the panel coordinates.
	__try { if (*g_surfInDrawing && panel) g_surfPopDrawingPanel(g_surf, panel); }
	__except (EXCEPTION_EXECUTE_HANDLER) { g_surfDrawingResolved = -1; }
	__try { if (*g_surfInDrawing) g_surfFinishDrawing(g_surf); }
	__except (EXCEPTION_EXECUTE_HANDLER) { g_surfDrawingResolved = -1; }
}

static void SurfDrawingFlushText() {
	if (!g_surf || !g_surfFlushDrawingText || !g_surfInDrawing) return;
	__try { if (*g_surfInDrawing) g_surfFlushDrawingText(g_surf); }
	__except (EXCEPTION_EXECUTE_HANDLER) { g_surfDrawingResolved = -1; }
}

SurfPaintDrawingScope::SurfPaintDrawingScope() : previous(g_surfPaintDrawingScope) {
	g_surfPaintDrawingScope = this;
}
bool SurfPaintDrawingScope::Touch() {
	if (!active || ready) return true;
	ready = SurfDrawingBegin(&owned);
	return ready;
}
void SurfPaintDrawingScope::Suspend() {
	SurfFillFlush();
	if (ready && !owned) SurfDrawingFlushText();
	SurfDrawingEnd(owned);
	SurfDrawColorInvalidate();
	ready = owned = false;
}
SurfPaintDrawingScope::~SurfPaintDrawingScope() {
	Suspend();
	g_surfPaintDrawingScope = previous;
}

SurfDrawingLease::SurfDrawingLease() { ready = SurfDrawingTouch() && SurfDrawingBegin(&owned); }
SurfDrawingLease::~SurfDrawingLease() { SurfFillFlush(); SurfDrawingEnd(owned); SurfDrawColorInvalidate(); }

bool SurfGetScreenSize(int* sw, int* sh) {
	if (!g_surf || !sw || !sh) return false;
	if (g_surfScreenPaintCacheActive && g_surfScreenPaintCacheKnown) {
		*sw = g_surfScreenPaintCacheW;
		*sh = g_surfScreenPaintCacheH;
		return true;
	}
	using SzFn = void(__thiscall*)(void*, int*, int*);
	static SzFn s_fn = nullptr;
	if (!s_fn) {
		s_fn = (SzFn)VGet(g_surf, kVmtSurfGetScreenSize);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return false;
		}
	}
	s_fn(g_surf, sw, sh);
	const bool valid = *sw >= 80 && *sh >= 80;
	if (valid && g_surfScreenPaintCacheActive) {
		g_surfScreenPaintCacheW = *sw;
		g_surfScreenPaintCacheH = *sh;
		g_surfScreenPaintCacheKnown = true;
	}
	return valid;
}

// Bounded same-color queue preserves layering across text/icons and color changes.
// Retail DrawFilledRectArray ignores failed clipping and emits inverted rects;
// submit through DrawFilledRect, which skips fully clipped geometry.
static constexpr int kSurfFillBatchMax = 32;
struct SurfFillRect { int x0, y0, x1, y1; };
// Keep each thread's queued rectangles and color state together.
static thread_local SurfFillRect g_surfFillBatch[kSurfFillBatchMax];
static thread_local int g_surfFillBatchN = 0;
static thread_local bool g_surfDrawColorValid = false;
static thread_local int g_surfDrawColorR = 0;
static thread_local int g_surfDrawColorG = 0;
static thread_local int g_surfDrawColorB = 0;
static thread_local int g_surfDrawColorA = 0;

static void SurfFillEmitImmediate(int x0, int y0, int x1, int y1) {
	if (!g_surf || !SurfDrawingTouch()) return;
	using Fn = void(__thiscall*)(void*, int, int, int, int);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!g_surf) return;
		s_fn = (Fn)VGet(g_surf, kVmtSurfDrawFilledRect);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return;
		}
	}
	s_fn(g_surf, x0, y0, x1, y1);
}

void SurfFillFlush() {
	const int n = g_surfFillBatchN;
	if (n <= 0) return;
	g_surfFillBatchN = 0;
	if (!g_surf || !SurfDrawingTouch()) return;
	for (int i = 0; i < n; ++i)
		SurfFillEmitImmediate(g_surfFillBatch[i].x0, g_surfFillBatch[i].y0,
			g_surfFillBatch[i].x1, g_surfFillBatch[i].y1);
}

void SurfDrawColorInvalidate() {
	g_surfDrawColorValid = false;
}

void SurfColor(int r, int g, int b, int a) {
	if (!g_surf || !SurfDrawingTouch()) return;
	if (g_surfDrawColorValid && g_surfDrawColorR == r && g_surfDrawColorG == g
		&& g_surfDrawColorB == b && g_surfDrawColorA == a)
		return;
	SurfFillFlush();
	using Fn = void(__thiscall*)(void*, int, int, int, int);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!g_surf) return;
		s_fn = (Fn)VGet(g_surf, kVmtSurfDrawSetColor);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return;
		}
	}
	s_fn(g_surf, r, g, b, a);
	g_surfDrawColorValid = true;
	g_surfDrawColorR = r;
	g_surfDrawColorG = g;
	g_surfDrawColorB = b;
	g_surfDrawColorA = a;
}

void SurfClearTexture() {
	SurfFillFlush();
	if (!g_surf || !SurfDrawingTouch()) return;
	using Fn = void(__thiscall*)(void*, int);
	static Fn s_checked = nullptr;
	static bool s_valid = false;
	auto fn = (Fn)VGet(g_surf, kVmtSurfDrawSetTexture);
	if (fn != s_checked) {
		s_checked = fn;
		s_valid = fn && IsExec((void*)fn);
	}
	if (s_valid) fn(g_surf, 0);
}

void SurfFill(int x0, int y0, int x1, int y1) {
	if (!g_surf || !SurfDrawingTouch()) return;
	if (g_surfFillBatchN >= kSurfFillBatchMax)
		SurfFillFlush();
	SurfFillRect& slot = g_surfFillBatch[g_surfFillBatchN++];
	slot.x0 = x0;
	slot.y0 = y0;
	slot.x1 = x1;
	slot.y1 = y1;
}
void SurfOutline(int x0, int y0, int x1, int y1) {
	SurfFillFlush();
	if (!g_surf || !SurfDrawingTouch()) return;
	using Fn = void(__thiscall*)(void*, int, int, int, int);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!g_surf) return;
		s_fn = (Fn)VGet(g_surf, kVmtSurfDrawOutlinedRect);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return;
		}
	}
	s_fn(g_surf, x0, y0, x1, y1);
}

void SurfLine(int x0, int y0, int x1, int y1) {
	SurfFillFlush();
	if (!g_surf || !SurfDrawingTouch()) return;
	using Fn = void(__thiscall*)(void*, int, int, int, int);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!g_surf) return;
		s_fn = (Fn)VGet(g_surf, kVmtSurfDrawLine);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return;
		}
	}
	s_fn(g_surf, x0, y0, x1, y1);
}

// L4D2 ClientScheme "Default" uses Tahoma. L4N remaps SetFontGlyphSet("Tahoma")
// to the user-picked system face — so SKT must request Tahoma on the ISurface
// path (never hardcode YaHei), otherwise L4N font changes are bypassed.
static const char kGameUiFontFace[] = "Tahoma";

int SurfGlyphAdvance(unsigned long font, wchar_t ch) {
	using SzFn = void(__thiscall*)(void*, unsigned long, const wchar_t*, int*, int*);
	static SzFn s_sz = nullptr;
	static bool s_init = false;
	if (!s_init) {
		s_init = true;
		if (!g_surf) {
			s_init = false;
			return 0;
		}
		s_sz = (SzFn)VGet(g_surf, kVmtSurfGetTextSize);
		if (s_sz && !IsExec((void*)s_sz)) s_sz = nullptr;
	}
	if (s_sz) {
		wchar_t one[2] = { ch, 0 };
		int w = 0, h = 0;
		s_sz(g_surf, font, one, &w, &h);
		if (w > 0) return w;
	}
	return (g_surfDefaultText.tall > 0 ? g_surfDefaultText.tall : 16);
}

void SurfTextAt(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text) {
	SurfTextAtAlpha(font, x, y, rgb, text, 255);
}

void SurfTextAtAlpha(unsigned long font, int x, int y, COLORREF rgb, const wchar_t* text, int alpha) {
	if (!text || !text[0]) return;
	SurfFillFlush();
	if (!font || !g_surf || !SurfDrawingTouch()) return;
	using FontFn = void(__thiscall*)(void*, unsigned long);
	using ColFn = void(__thiscall*)(void*, int, int, int, int);
	using PosFn = void(__thiscall*)(void*, int, int);
	using PrintFn = void(__thiscall*)(void*, const wchar_t*, int, int);
	auto setFont = (FontFn)VGet(g_surf, kVmtSurfDrawSetTextFont);
	auto setCol = (ColFn)VGet(g_surf, kVmtSurfDrawSetTextColor);
	auto setPos = (PosFn)VGet(g_surf, kVmtSurfDrawSetTextPos);
	auto print = (PrintFn)VGet(g_surf, kVmtSurfDrawPrintText);
	if (!setFont || !setCol || !setPos || !print) return;
	setFont(g_surf, font);
	setCol(g_surf, GetRValue(rgb), GetGValue(rgb), GetBValue(rgb), alpha);
	const int track = (font == g_surfDefaultText.font) ? g_surfDefaultText.trackPx : 0;
	if (track <= 0 || !text[1]) {
		setPos(g_surf, x, y);
		print(g_surf, text, (int)wcslen(text), 0);
		return;
	}
	int cx = x;
	wchar_t one[2] = { 0, 0 };
	for (const wchar_t* p = text; *p; ++p) {
		one[0] = *p;
		setPos(g_surf, cx, y);
		print(g_surf, one, 1, 0);
		cx += SurfGlyphAdvance(font, *p) + track;
	}
}

void SurfText(int x, int y, COLORREF rgb, const wchar_t* text) {
	SurfTextAt(g_surfDefaultText.font, x, y, rgb, text);
}

int SurfTextWFont(unsigned long font, const wchar_t* text) {
	if (!text) return 0;
	if (!font) return 0;
	using Fn = void(__thiscall*)(void*, unsigned long, const wchar_t*, int*, int*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		const int em = (g_surfDefaultText.tall > 0) ? g_surfDefaultText.tall : 16;
		if (!g_surf) return (int)wcslen(text) * em;
		s_fn = (Fn)VGet(g_surf, kVmtSurfGetTextSize);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return (int)wcslen(text) * em;
		}
	}
	int w = 0, h = 0;
	s_fn(g_surf, font, text, &w, &h);
	if (font == g_surfDefaultText.font) {
		const int n = (int)wcslen(text);
		const int tr = g_surfDefaultText.trackPx;
		if (n > 1 && tr > 0)
			w += tr * (n - 1);
	}
	return w;
}

int SurfTextW(const wchar_t* text) {
	return SurfTextWFont(g_surfDefaultText.font, text);
}

bool SurfApplyGlyphFace(void* surf,
	bool(__thiscall* glyph)(void*, unsigned long, const char*, int, int, int, int, int, int, int),
	unsigned long font, int tall, int weight, int flags, const char* face) {
	if (!surf || !glyph || !font) return false;
	// Tahoma first = stock ClientScheme + L4N remap key. FontManager still amalgamates
	// a CJK fallback for schinese when the face lacks those glyphs.
	if (glyph(surf, font, face ? face : kGameUiFontFace, tall, weight, 0, 0, flags, 0, 0))
		return true;
	static const char* const kFallback[] = { "Verdana", "Microsoft YaHei", "Arial" };
	for (int i = 0; i < (int)(sizeof(kFallback) / sizeof(kFallback[0])); ++i) {
		if (glyph(surf, font, kFallback[i], tall, weight, 0, 0, flags, 0, 0))
			return true;
	}
	return false;
}

unsigned long SurfMakeGameFontRaw(int tall, int weight, int flags, const char* face) {
	if (!g_surf) return 0;
	using CreateFn = unsigned long(__thiscall*)(void*);
	using GlyphFn = bool(__thiscall*)(void*, unsigned long, const char*, int, int, int, int, int, int, int);
	auto create = (CreateFn)VGet(g_surf, kVmtSurfCreateFont);
	auto glyph = (GlyphFn)VGet(g_surf, kVmtSurfSetFontGlyphSet);
	if (!create || !IsExec((void*)create) || !glyph || !IsExec((void*)glyph)) return 0;
	__try {
		unsigned long f = create(g_surf);
		if (f && SurfApplyGlyphFace(g_surf, glyph, f, tall, weight, flags, face)) return f;
	} __except (EXCEPTION_EXECUTE_HANDLER) {}
	return 0;
}

// Hold the font requests while a display-mode bounce is settling.
bool g_sktUiFontsHold = false;
int g_sktFontEpoch = 1;

bool SurfUiFontsHeld() { return g_sktUiFontsHold; }
int SurfUiFontEpoch() { return g_sktFontEpoch; }

unsigned long SurfCreateEscMenuFont(int tall, int weight) {
    return SurfMakeGameFontRaw(tall, weight, kFontFlagAntiAlias | kFontFlagDropShadow);
}

static bool SurfReconfigureOwnedFont(unsigned long font, int tall, int weight, int flags, const char* face = nullptr) {
    using GlyphFn = bool(__thiscall*)(void*, unsigned long, const char*, int, int, int, int, int, int, int);
    auto glyph = (GlyphFn)VGet(g_surf, kVmtSurfSetFontGlyphSet);
    if (!font || !glyph || !IsExec((void*)glyph)) return false;
    __try {
        return SurfApplyGlyphFace(g_surf, glyph, font, tall, weight, flags, face);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool SurfResizeEscMenuFont(unsigned long font, int tall, int weight) {
    return SurfReconfigureOwnedFont(font, tall, weight, kFontFlagAntiAlias | kFontFlagDropShadow);
}

static int SurfOwnedFontLinePx(unsigned long font, int requestedPx) {
	using Fn = int(__thiscall*)(void*, unsigned long);
	auto fn = (Fn)VGet(g_surf, kVmtSurfGetFontTall);
	if (!fn || !IsExec((void*)fn)) return requestedPx;
	const int linePx = fn(g_surf, font);
	return linePx > 0 ? linePx : requestedPx;
}

unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont& slot, int tall, int weight, int flags, const char* face) {
	if (!g_surf || g_sktUiFontsHold) return 0;
	const int px = std::clamp(tall, kSurfOwnedFontMinPx, kSurfOwnedFontMaxPx);
	if (slot.epoch == g_sktFontEpoch && slot.px == px && slot.weight == weight
		&& slot.flags == flags && slot.face == face)
		return slot.handle;

	// Surface may retain the rasterized glyphs of an HFont after SetFontGlyphSet.
	// Share identical specifications and never change a handle to another size/style.
	// The feature-local slot makes the steady Paint path a lookup-free fast path.
	using Key = std::tuple<int, int, int, std::string_view>;
	struct Raster {
		unsigned long handle = 0;
		int linePx = 0;
		int epoch = 0;
	};
	static std::map<Key, Raster> fonts;
	auto& raster = fonts[{px, weight, flags, face ? face : ""}];
	if (raster.epoch != g_sktFontEpoch) {
		raster.epoch = g_sktFontEpoch;
		if (!raster.handle || !SurfReconfigureOwnedFont(raster.handle, px, weight, flags, face))
			raster.handle = SurfMakeGameFontRaw(px, weight, flags, face);
		raster.linePx = raster.handle ? SurfOwnedFontLinePx(raster.handle, px) : 0;
	}
	slot.handle = raster.handle;
	slot.linePx = raster.linePx;
	slot.px = px;
	slot.weight = weight;
	slot.flags = flags;
	slot.face = face;
	slot.epoch = g_sktFontEpoch;
	return slot.handle;
}

unsigned long HudAcquireLayoutFont(int layoutPx, SurfOwnedHudFont& slot, int weight) {
	return SurfAcquireOwnedHudFont(slot, layoutPx, weight, kFontFlagAntiAlias | kFontFlagDropShadow);
}

unsigned long SurfAcquireWorldNamesFont(int tall, int* linePx) {
	if (tall < 12 || tall > 22 || (tall & 1)) return 0;
	static SurfOwnedHudFont sizes[6];
	auto& slot = sizes[(tall - 12) / 2];
	const unsigned long font = SurfAcquireOwnedHudFont(slot, tall, 700,
		kFontFlagAntiAlias | kFontFlagDropShadow, "Microsoft YaHei");
	if (font) *linePx = slot.linePx;
	return font;
}


void SurfDrawArc(int cx, int cy, int r, float a0, float a1, int segs, int rr, int gg, int bb, int aa) {
	if (r < 4 || segs < 3) return;
	if (segs > 32) segs = 32;
	SurfColor(rr, gg, bb, aa);
	float step = (a1 - a0) / (float)segs;
	int px = cx + (int)(cosf(a0) * r + 0.5f);
	int py = cy + (int)(sinf(a0) * r + 0.5f);
	for (int i = 1; i <= segs; ++i) {
		const float a = a0 + step * (float)i;
		const int nx = cx + (int)(cosf(a) * r + 0.5f);
		const int ny = cy + (int)(sinf(a) * r + 0.5f);
		SurfLine(px, py, nx, ny);
		px = nx;
		py = ny;
	}
}

void SurfColorSwatch(int x, int y, int w, int h, COLORREF fill) {
	if (w < 4 || h < 4) return;
	SurfColor(220, 220, 220, 255);
	SurfFill(x - 1, y - 1, x + w + 1, y + h + 1);
	SurfColor(GetRValue(fill), GetGValue(fill), GetBValue(fill), 255);
	SurfFill(x, y, x + w, y + h);
}
