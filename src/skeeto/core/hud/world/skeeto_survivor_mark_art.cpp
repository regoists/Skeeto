#include "hud/world/skeeto_survivor_mark_art.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "platform/skeeto_gdiplus_session.h"
#include "hud/satellite/skeeto_hud.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/team/skeeto_team_world_hud.h"
#include "bus/skeeto_world_state.h"

#include <gdiplus.h>
#include <objidl.h>
#include <algorithm>
#include <cstring>
#include <memory>

namespace survivor_mark_art {
namespace {
using namespace Gdiplus;

const wchar_t* ResourceName(Mark key) {
	return key == Downed ? L"SKEETO_MARK_DOWNED" : L"SKEETO_MARK_CORPSE";
}

int ScaledWidth(int srcW, int srcH, int markH) {
	if (srcW <= 0 || srcH <= 0 || markH <= 0) return 0;
	return (std::max)(1, (srcW * markH + srcH / 2) / srcH);
}

bool Pack(Atlas& a, Bitmap* sources[Count], int spread) {
	for (auto& level : a.marks)
		for (auto& mark : level) mark = {};
	struct Shelf { int y, h, used; };
	Shelf rows[Levels * Count]{};
	int count = 0, nextY = 2;
	auto pack = [&](Region& r, int w, int h) {
		if (w <= 0 || h <= 0) return false;
		for (int i = 0; i < count; ++i) {
			auto& row = rows[i];
			if (h > row.h || row.used + w + 2 > a.width) continue;
			r = {row.used, row.y, w, h};
			row.used += w + 2;
			return true;
		}
		if (count == _countof(rows) || nextY + h + 2 > a.height || w + 4 > a.width) return false;
		rows[count++] = {nextY, h, w + 4};
		r = {2, nextY, w, h};
		nextY += h + 2;
		return true;
	};
	// Tallest first so shorter rows fit the same shelves.
	for (int i = Native + spread; i >= Native - spread; --i) {
		const int h = (a.markH * (12 + i) + 8) / 16;
		for (int key = 0; key < Count; ++key) {
			const int w = ScaledWidth(sources[key]->GetWidth(), sources[key]->GetHeight(), h);
			if (!pack(a.marks[i][key], w, h)) return false;
		}
	}
	return true;
}

HMODULE SelfModule() {
	HMODULE self = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>(&SelfModule), &self);
	return self;
}

bool LoadPng(Mark key, std::unique_ptr<Bitmap>& out) {
	out.reset();
	const HMODULE self = SelfModule();
	if (!self) return false;
	const HRSRC resource = FindResourceW(self, ResourceName(key), MAKEINTRESOURCEW(10));
	const DWORD bytes = resource ? SizeofResource(self, resource) : 0;
	const void* image = resource ? LockResource(LoadResource(self, resource)) : nullptr;
	if (!image || bytes < 8 || bytes > 2u * 1024u * 1024u) return false;
	const HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
	if (!mem) return false;
	void* locked = GlobalLock(mem);
	if (!locked) {
		GlobalFree(mem);
		return false;
	}
	memcpy(locked, image, bytes);
	GlobalUnlock(mem);
	IStream* stream = nullptr;
	if (FAILED(CreateStreamOnHGlobal(mem, TRUE, &stream)) || !stream) {
		GlobalFree(mem);
		return false;
	}
	Bitmap* loaded = Bitmap::FromStream(stream);
	if (!loaded || loaded->GetLastStatus() != Ok || loaded->GetWidth() < 8 || loaded->GetHeight() < 8) {
		delete loaded;
		stream->Release();
		return false;
	}
	std::unique_ptr<Bitmap> copy(new Bitmap(
		INT(loaded->GetWidth()), INT(loaded->GetHeight()), PixelFormat32bppARGB));
	if (!copy || copy->GetLastStatus() != Ok) {
		delete loaded;
		stream->Release();
		return false;
	}
	Graphics g(copy.get());
	const bool drawn = g.GetLastStatus() == Ok
		&& g.DrawImage(loaded, 0, 0, INT(loaded->GetWidth()), INT(loaded->GetHeight())) == Ok;
	delete loaded;
	stream->Release();
	if (!drawn) return false;
	out = std::move(copy);
	return true;
}

bool BakeMark(BYTE* atlas, const Atlas& a, Region r, Bitmap& source) {
	Bitmap scaled(r.w, r.h, PixelFormat32bppARGB);
	if (scaled.GetLastStatus() != Ok) return false;
	Graphics g(&scaled);
	if (g.GetLastStatus() != Ok) return false;
	g.SetCompositingMode(CompositingModeSourceCopy);
	g.Clear(Color(0, 0, 0, 0));
	g.SetCompositingMode(CompositingModeSourceOver);
	g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
	g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
	g.SetSmoothingMode(SmoothingModeHighQuality);
	if (g.DrawImage(&source, Rect(0, 0, r.w, r.h), 0, 0,
			INT(source.GetWidth()), INT(source.GetHeight()), UnitPixel) != Ok)
		return false;
	BitmapData bits{};
	const Rect area(0, 0, r.w, r.h);
	if (scaled.LockBits(&area, ImageLockModeRead, PixelFormat32bppARGB, &bits) != Ok) return false;
	for (int y = 0; y < r.h; ++y) {
		const BYTE* src = static_cast<const BYTE*>(bits.Scan0) + y * bits.Stride;
		BYTE* dst = atlas + 4 * ((r.y + y) * a.width + r.x);
		for (int x = 0; x < r.w; ++x) {
			dst[0] = src[2];
			dst[1] = src[1];
			dst[2] = src[0];
			dst[3] = src[3];
			src += 4;
			dst += 4;
		}
	}
	scaled.UnlockBits(&bits);
	return true;
}

bool Bake(BYTE* data, const Atlas& a, Bitmap* sources[Count]) {
	std::fill(data, data + a.width * a.height * 4, BYTE(0));
	for (int key = 0; key < Count; ++key) {
		for (const auto& level : a.marks) {
			const Region& r = level[key];
			if (r.h && !BakeMark(data, a, r, *sources[key])) return false;
		}
	}
	return true;
}

bool Upload(const Atlas& a, BYTE* data) {
	__try {
		SurfSetTextureRGBA(a.id, data, a.width, a.height, 1);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	int w = 0, h = 0;
	return SurfTryTextureSize(a.id, &w, &h) && w == a.width && h == a.height;
}

int Slot(int pot) {
	int slot = 0;
	for (int size = 128; size < pot; size <<= 1) ++slot;
	return slot;
}
} // namespace

const Atlas* Acquire(int markH) {
	static Atlas a{};
	static int ids[5] = {-1, -1, -1, -1, -1};
	static int lastH = 0, lastSpread = 0, epoch = -1;
	static void* surface = nullptr;
	static bool ready = false, stale = false;
	if (markH <= 0) {
		stale = true;
		ready = false;
		return nullptr;
	}
	markH = std::clamp(markH, 24, 48);
	const int spread = g_worldDisplay.perspective ? Native : 0;
	const int current = SurfUiFontEpoch();
	if (!stale && surface == g_surf && epoch == current && markH == lastH && spread == lastSpread)
		return ready ? &a : nullptr;
	stale = false;
	if (surface != g_surf) {
		for (int& id : ids) id = -1;
	}
	surface = g_surf;
	epoch = current;
	lastH = markH;
	lastSpread = spread;
	ready = false;
	a.markH = markH;
	const auto factory = SurfFindRgbaTextureFactory();
	if (!factory.create) return nullptr;
	std::unique_ptr<BYTE[]> pixels;
	int pot = 128;
	{
		GdiPlusInit();
		GdiPlusBorrow borrow;
		if (!borrow.live) return nullptr;
		std::unique_ptr<Bitmap> owned[Count];
		Bitmap* sources[Count]{};
		for (int key = 0; key < Count; ++key) {
			if (!LoadPng(Mark(key), owned[key])) return nullptr;
			sources[key] = owned[key].get();
		}
		bool packed = false;
		for (; pot <= 512; pot <<= 1) {
			a.width = a.height = pot;
			if (Pack(a, sources, spread)) { packed = true; break; }
		}
		if (!packed) return nullptr;
		pixels.reset(new (std::nothrow) BYTE[a.width * a.height * 4]);
		if (!pixels || !Bake(pixels.get(), a, sources)) return nullptr;
	}
	const int slot = Slot(pot);
	if (slot < 0 || slot >= 5) return nullptr;
	if (ids[slot] < 0) ids[slot] = factory.create(factory.surface, true);
	a.id = ids[slot];
	ready = a.id >= 0 && Upload(a, pixels.get());
	return ready ? &a : nullptr;
}

int StackClearance() {
	int stack = 12;
	if (g_worldHudRealism) return stack;
	const bool names = TeamWorldNamesWanted();
	const bool health = HudWantsDraw(g_optTeamWorldHud, kMenuPageWorldHud);
	int nameH = 16;
	if (names) {
		int line = 14;
		if (SurfAcquireWorldNamesFont(g_teamWorldNames.style.size, &line))
			nameH = line + 2;
	}
	if (health && names) stack = 38 + nameH + 6;
	else if (health) stack = 44;
	else if (names) stack = 14 + nameH + 4;
	return stack;
}
} // namespace survivor_mark_art
