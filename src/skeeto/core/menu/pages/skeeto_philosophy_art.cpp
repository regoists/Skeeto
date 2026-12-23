#include "menu/pages/skeeto_philosophy_art.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "bus/helpers/skeeto_surf_helpers.h"

#include <gdiplus.h>
#include <shlwapi.h>
#include <algorithm>
#include <cmath>
#include <memory>

#pragma comment(lib, "shlwapi.lib")

namespace philosophy_art {
namespace {
using namespace Gdiplus;

int Px(float scale, int units) { return (std::max)(1, int(units * scale + .5f)); }

constexpr int kGlow = 64; // a gradient; stretched with bilinear filtering

bool Pack(Atlas& a, float scale, int width) {
	const int logoW = Px(scale, kLogoW), logoH = Px(scale, kLogoH);
	const int ring = Px(scale, kRing), icon = Px(scale, kIcon);
	a.logo = {2, 2, logoW, logoH};
	a.ring = {logoW + 4, 2, ring, ring};
	a.glow = {logoW + ring + 6, 2, kGlow, kGlow};
	const int row = (std::max)((std::max)(logoH, ring), kGlow) + 4;
	for (int i = 0; i < IconCount; ++i) a.icons[i] = {2 + i * (icon + 2), row, icon, icon};
	return a.glow.x + a.glow.w + 2 <= width && row + icon + 2 <= width / 2;
}

BYTE* At(BYTE* data, int pitch, const Region& r, int x, int y) {
	return data + 4 * ((r.y + y) * pitch + r.x + x);
}

void White(BYTE* p, float alpha) {
	p[0] = p[1] = p[2] = 255;
	p[3] = BYTE(255.f * std::clamp(alpha, 0.f, 1.f) + .5f);
}

// The segmented reticle that replaces the O in the logo.
void Ring(BYTE* data, int pitch, const Region& r) {
	const float outer = r.w * .5f - 1.f, inner = outer * .86f, gap = r.w * .022f;
	for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x) {
		const float dx = x + .5f - r.w * .5f, dy = y + .5f - r.h * .5f;
		const float dist = sqrtf(dx * dx + dy * dy);
		const float band = (std::min)(outer - dist, dist - inner);
		const float cut = (std::min)(fabsf(dx), fabsf(dy)) - gap;
		White(At(data, pitch, r, x, y), (std::min)(band, cut) + .5f);
	}
}

void Glow(BYTE* data, int pitch, const Region& r) {
	for (int y = 0; y < r.h; ++y) for (int x = 0; x < r.w; ++x) {
		const float dx = (x + .5f) * 2 / r.w - 1, dy = (y + .5f) * 2 / r.h - 1;
		const float t = (std::max)(0.f, 1.f - dx * dx - dy * dy);
		White(At(data, pitch, r, x, y), t * t);
	}
}

// Copy a baked ARGB tile into the atlas as straight RGBA. `mask` keeps only its coverage.
bool Blit(BYTE* data, int pitch, const Region& r, Bitmap& tile, bool mask) {
	BitmapData bits{};
	const Rect area(0, 0, r.w, r.h);
	if (tile.LockBits(&area, ImageLockModeRead, PixelFormat32bppARGB, &bits) != Ok) return false;
	for (int y = 0; y < r.h; ++y) {
		const BYTE* src = static_cast<const BYTE*>(bits.Scan0) + y * bits.Stride;
		BYTE* dst = At(data, pitch, r, 0, y);
		for (int x = 0; x < r.w; ++x, src += 4, dst += 4) {
			dst[0] = mask ? 255 : src[2];
			dst[1] = mask ? 255 : src[1];
			dst[2] = mask ? 255 : src[0];
			dst[3] = src[3];
		}
	}
	tile.UnlockBits(&bits);
	return true;
}

bool Logo(BYTE* data, int pitch, const Region& r) {
	HMODULE self = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>(&Logo), &self);
	const HRSRC resource = FindResourceW(self, L"SKEETO_LOGO", MAKEINTRESOURCEW(10));
	const void* image = resource ? LockResource(LoadResource(self, resource)) : nullptr;
	IStream* stream = image ? SHCreateMemStream(static_cast<const BYTE*>(image), SizeofResource(self, resource)) : nullptr;
	if (!stream) return false;
	bool ok = false;
	{
		Bitmap source(stream);
		Bitmap tile(r.w, r.h, PixelFormat32bppPARGB);
		Graphics g(&tile);
		g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
		g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
		ok = source.GetLastStatus() == Ok && g.DrawImage(&source, 0, 0, r.w, r.h) == Ok
			&& Blit(data, pitch, r, tile, false);
	}
	stream->Release();
	return ok;
}

// Line icons on a 48-unit grid with one stroke weight and round joins.
void DrawIcon(Graphics& g, Icon icon) {
	Pen pen(Color::White, 3.2f);
	pen.SetStartCap(LineCapRound);
	pen.SetEndCap(LineCapRound);
	pen.SetLineJoin(LineJoinRound);
	SolidBrush fill(Color::White);
	auto dot = [&](float x, float y, float r) { g.FillEllipse(&fill, x - r, y - r, 2 * r, 2 * r); };
	auto circle = [&](float x, float y, float r) { g.DrawEllipse(&pen, x - r, y - r, 2 * r, 2 * r); };
	switch (icon) {
	case Choice: // one path in, two ways out, one taken
		g.DrawLine(&pen, 24.f, 44.f, 24.f, 32.f);
		g.DrawBezier(&pen, 24.f, 32.f, 24.f, 24.f, 10.f, 26.f, 10.f, 15.f);
		g.DrawBezier(&pen, 24.f, 32.f, 24.f, 24.f, 38.f, 26.f, 38.f, 17.f);
		circle(10.f, 9.f, 5.f);
		dot(38.f, 10.f, 7.f);
		break;
	case Simple: // many strands resolve into one
		g.DrawBezier(&pen, 4.f, 8.f, 18.f, 8.f, 16.f, 24.f, 29.f, 24.f);
		g.DrawBezier(&pen, 4.f, 40.f, 18.f, 40.f, 16.f, 24.f, 29.f, 24.f);
		g.DrawLine(&pen, 4.f, 24.f, 34.f, 24.f);
		dot(39.f, 24.f, 6.f);
		break;
	case Restraint: // power
		g.DrawArc(&pen, 7.f, 9.f, 34.f, 34.f, -55.f, 290.f);
		g.DrawLine(&pen, 24.f, 4.f, 24.f, 23.f);
		break;
	case Quality: { // cut gem
		const PointF outline[] = {{13, 7}, {35, 7}, {45, 19}, {24, 43}, {3, 19}};
		const PointF facet[] = {{16, 19}, {24, 7}, {32, 19}, {24, 43}, {16, 19}};
		g.DrawPolygon(&pen, outline, 5);
		g.DrawLines(&pen, facet, 5);
		g.DrawLine(&pen, 3.f, 19.f, 45.f, 19.f);
		break;
	}
	case Source: { // code
		const PointF left[] = {{14, 12}, {3, 24}, {14, 36}}, right[] = {{34, 12}, {45, 24}, {34, 36}};
		g.DrawLines(&pen, left, 3);
		g.DrawLines(&pen, right, 3);
		g.DrawLine(&pen, 28.f, 8.f, 20.f, 40.f);
		break;
	}
	case Free: { // open lock
		const PointF body[] = {{8, 22}, {40, 22}, {40, 44}, {8, 44}};
		g.DrawPolygon(&pen, body, 4);
		g.DrawArc(&pen, 15.f, 4.f, 18.f, 18.f, 180.f, 165.f);
		g.DrawLine(&pen, 15.f, 13.f, 15.f, 22.f);
		dot(24.f, 33.f, 3.6f);
		break;
	}
	case Accessible: // open-armed figure
		circle(24.f, 24.f, 21.f);
		dot(24.f, 13.f, 3.6f);
		g.DrawLine(&pen, 13.f, 20.f, 35.f, 20.f);
		g.DrawLine(&pen, 24.f, 20.f, 24.f, 28.f);
		g.DrawLine(&pen, 24.f, 28.f, 18.f, 37.f);
		g.DrawLine(&pen, 24.f, 28.f, 30.f, 37.f);
		break;
	case Open: { // conversation
		const PointF bubble[] = {{4, 7}, {44, 7}, {44, 34}, {24, 34}, {14, 43}, {14, 34}, {4, 34}};
		g.DrawPolygon(&pen, bubble, 7);
		for (float x : {15.f, 24.f, 33.f}) dot(x, 20.5f, 2.6f);
		break;
	}
	default:
		break;
	}
}

bool Icons(BYTE* data, int pitch, const Atlas& a) {
	for (int i = 0; i < IconCount; ++i) {
		const Region& r = a.icons[i];
		Bitmap tile(r.w, r.h, PixelFormat32bppARGB);
		Graphics g(&tile);
		g.SetSmoothingMode(SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(PixelOffsetModeHalf);
		g.ScaleTransform(r.w / 48.f, r.h / 48.f);
		DrawIcon(g, Icon(i));
		if (g.GetLastStatus() != Ok || !Blit(data, pitch, r, tile, true)) return false;
	}
	return true;
}

bool Bake(BYTE* data, int pitch, const Atlas& a) {
	XhairGdiplusInit();
	XhairGdiBorrow borrow;
	if (!borrow.live || !Logo(data, pitch, a.logo) || !Icons(data, pitch, a)) return false;
	Ring(data, pitch, a.ring);
	Glow(data, pitch, a.glow);
	return true;
}

bool UploadGuarded(int id, const BYTE* rgba, int width, int height) {
	__try {
		SurfSetTextureRGBA(id, rgba, width, height, 1);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	int w = 0, h = 0;
	return SurfTryTextureSize(id, &w, &h) && w == width && h == height;
}
} // namespace

bool Sheet::Upload(int size, const BYTE* rgba) {
	if (surface != g_surf) for (int& slot : ids) slot = -1;
	surface = g_surf;
	const auto factory = SurfFindRgbaTextureFactory();
	if (!factory.create) return false;
	if (ids[size] < 0) ids[size] = factory.create(factory.surface, true);
	id = ids[size];
	width = Width(size);
	height = width / 2;
	return id >= 0 && UploadGuarded(id, rgba, width, height);
}

const Atlas* Acquire(float scale) {
	static Atlas a;
	static void* surface = nullptr;
	static int epoch = -1;
	static float baked = 0.f;
	static bool ready = false;
	if (surface == g_surf && epoch == SurfUiFontEpoch() && baked == scale) return ready ? &a : nullptr;
	surface = g_surf;
	epoch = SurfUiFontEpoch();
	baked = scale;
	ready = false;
	for (int size = 0; size < Sheet::kSizes; ++size) {
		const int width = Sheet::Width(size);
		if (!Pack(a, scale, width)) continue;
		const std::unique_ptr<BYTE[]> pixels(new (std::nothrow) BYTE[width * width * 2]());
		ready = pixels && Bake(pixels.get(), width, a) && a.sheet.Upload(size, pixels.get());
		break;
	}
	return ready ? &a : nullptr;
}
} // namespace philosophy_art
