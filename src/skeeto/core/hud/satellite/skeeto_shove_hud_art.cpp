#include "hud/satellite/skeeto_shove_hud_art.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "bus/helpers/skeeto_surf_helpers.h"

#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <memory>

namespace shove_art {
namespace {
using namespace Gdiplus;

bool ready = false;

float coverage(float d) { return std::clamp(d + .5f, 0.f, 1.f); }

bool Pack(Atlas& a) {
	for (auto& mark : a.marks) mark = {};
	for (auto& digit : a.digits) digit = {};
	struct Shelf { int y, h, used; };
	Shelf rows[24]{};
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
	a.corner = (std::max)(4, a.railH);
	a.digitW = (std::max)(7, (a.digitH * 5 + 4) / 8);
	a.digitAdvance = a.digitW + (std::max)(1, a.digitH / 12);
	const int plate = 3 * a.corner;
	const int railW = (std::max)(3 * a.railH, 12);
	if (!pack(a.marks[Plate], plate, plate)) return false;
	if (!pack(a.marks[Edge], plate, plate)) return false;
	if (!pack(a.marks[Pip], a.pipW, a.pipH)) return false;
	if (!pack(a.marks[PipSpent], a.pipW, a.pipH)) return false;
	if (!pack(a.marks[Rail], railW, a.railH)) return false;
	if (!pack(a.marks[RailFill], railW, a.railH)) return false;
	for (auto& digit : a.digits)
		if (!pack(digit, a.digitW, a.digitH)) return false;
	return true;
}

void Write(BYTE* data, const Atlas& a, Region r, int x, int y, float alpha) {
	if (alpha <= 0.f) return;
	BYTE* p = data + 4 * ((r.y + y) * a.width + r.x + x);
	p[0] = p[1] = p[2] = 255;
	p[3] = BYTE(255.f * std::clamp(alpha, 0.f, 1.f) + .5f);
}

float chamfer(float px, float py, float w, float h, float cut) {
	const float dx = (std::min)(px, w - px);
	const float dy = (std::min)(py, h - py);
	return (std::min)((std::min)(dx, dy), dx + dy - cut);
}

void Finishes(BYTE* data, const Atlas& a) {
	const float cut = float(a.corner);
	const float stroke = (std::max)(1.f, a.corner * .28f);
	for (Mark key : {Plate, Edge, Pip, PipSpent, Rail, RailFill}) {
		const auto r = a.marks[key];
		for (int y = 0; y < r.h; ++y) {
			const float py = y + .5f, v = py / r.h;
			for (int x = 0; x < r.w; ++x) {
				const float px = x + .5f;
				float alpha = 0.f;
				switch (key) {
				case Plate: {
					const float d = chamfer(px, py, float(r.w), float(r.h), cut);
					alpha = coverage(d) * (.82f + .18f * v);
					break;
				}
				case Edge: {
					const float d = chamfer(px, py, float(r.w), float(r.h), cut);
					alpha = coverage(d) - coverage(d - stroke);
					break;
				}
				case Pip:
				case PipSpent: {
					const float rake = .30f * r.h;
					const float along = px + rake * (1.f - v);
					const float side = (std::min)(along - .7f, r.w - .7f - along);
					const float cap = (std::min)(py, r.h - py);
					const float body = (std::min)(side, cap);
					if (key == Pip) {
						alpha = coverage(body);
					} else {
						const float inner = body - (std::max)(1.1f, r.w * .22f);
						alpha = coverage(body) - coverage(inner);
					}
					break;
				}
				case Rail:
				case RailFill: {
					const float rad = r.h * .5f;
					const float cx = std::clamp(px, rad, r.w - rad);
					const float dx = px - cx, dy = py - rad;
					const float d = rad - sqrtf(dx * dx + dy * dy);
					alpha = coverage(d);
					if (key == Rail) alpha *= .55f;
					break;
				}
				default:
					break;
				}
				Write(data, a, r, x, y, alpha);
			}
		}
	}
}

bool Digits(BYTE* atlas, const Atlas& a) {
	constexpr int ss = 4;
	const int cellW = a.digits[0].w, cellH = a.digits[0].h;
	const int pitch = ss * cellW, rows = ss * cellH;
	std::unique_ptr<BYTE[]> tile(new (std::nothrow) BYTE[pitch * rows * 4]);
	if (!tile) return false;
	Bitmap bitmap(pitch, rows, pitch * 4, PixelFormat32bppARGB, tile.get());
	if (bitmap.GetLastStatus() != Ok) return false;
	Graphics g(&bitmap);
	if (g.GetLastStatus() != Ok) return false;
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	SolidBrush ink(Color::White), hole(Color(0, 255, 255, 255));
	g.SetCompositingMode(CompositingModeSourceCopy);
	auto poly = [&](std::initializer_list<Point> p, bool cut = false) {
		g.FillPolygon(cut ? &hole : &ink, p.begin(), int(p.size()));
	};
	const int pad = cellH >= 16 ? 1 : 0;
	for (int i = 0; i < 10; ++i) {
		const auto r = a.digits[i];
		g.ResetTransform();
		g.SetClip(Rect(0, 0, pitch, rows));
		g.FillRectangle(&hole, 0, 0, pitch, rows);
		Matrix m(ss * float(cellW - 2 * pad) / 56.f, 0, 0, ss * float(cellH - 2 * pad) / 96.f,
			ss * float(pad), ss * float(pad));
		g.SetTransform(&m);
		switch (i) {
		case 0: case 8:
			poly({{10,0},{46,0},{56,10},{56,86},{46,96},{10,96},{0,86},{0,10}});
			if (i == 0) {
				poly({{22,18},{38,18},{38,78},{34,82},{18,82},{18,20}}, true);
			} else {
				poly({{18,16},{38,16},{38,38},{18,38}}, true);
				poly({{18,56},{38,56},{38,80},{18,80}}, true);
			}
			break;
		case 1:
			poly({{8,18},{26,0},{42,0},{42,96},{20,96},{20,26},{8,36}});
			break;
		case 2:
			poly({{0,10},{10,0},{46,0},{56,10},{56,42},{20,70},{20,78},{56,78},
				{56,96},{0,96},{0,60},{36,32},{36,18},{20,18},{20,30},{0,30}});
			break;
		case 3:
			poly({{0,10},{10,0},{46,0},{56,10},{56,38},{48,48},{56,56},{56,86},{46,96},
				{10,96},{0,86},{0,68},{20,68},{20,78},{36,78},{36,56},{16,56},{16,40},
				{36,40},{36,18},{20,18},{20,28},{0,28}});
			break;
		case 4:
			poly({{24,0},{44,0},{18,56},{34,56},{34,32},{52,32},{52,56},{56,56},
				{56,74},{52,74},{52,96},{32,96},{32,74},{0,74},{0,54}});
			break;
		case 5:
			poly({{0,0},{56,0},{56,18},{20,18},{20,36},{46,36},{56,46},{56,86},{46,96},
				{10,96},{0,86},{0,66},{20,66},{20,78},{36,78},{36,54},{0,54}});
			break;
		case 9:
			g.RotateTransform(180);
			g.TranslateTransform(-56, -96);
			[[fallthrough]];
		case 6:
			poly({{0,10},{10,0},{46,0},{56,10},{56,28},{36,28},{36,18},{20,18},
				{20,38},{46,38},{56,48},{56,86},{46,96},{10,96},{0,86}});
			poly({{20,54},{36,54},{36,78},{20,78}}, true);
			break;
		case 7:
			poly({{0,0},{56,0},{56,18},{28,96},{6,96},{36,18},{0,18}});
			break;
		}
		g.Flush(FlushIntentionSync);
		if (g.GetLastStatus() != Ok) return false;
		for (int y = 0; y < cellH; ++y) for (int x = 0; x < cellW; ++x) {
			int sum = 0;
			for (int j = 0; j < ss; ++j) {
				const BYTE* p = tile.get() + 4 * ((ss * y + j) * pitch + ss * x) + 3;
				for (int k = 0; k < ss; ++k) sum += p[4 * k];
			}
			auto dst = atlas + 4 * ((r.y + y) * a.width + r.x + x);
			dst[0] = dst[1] = dst[2] = 255;
			dst[3] = BYTE((sum + ss * ss / 2) / (ss * ss));
		}
	}
	return true;
}

bool Bake(BYTE* data, const Atlas& a) {
	XhairGdiplusInit();
	XhairGdiBorrow borrow;
	if (!borrow.live) return false;
	std::fill(data, data + a.width * a.height * 4, BYTE(0));
	if (!Digits(data, a)) return false;
	Finishes(data, a);
	for (int i = 0; i < 10; ++i) {
		const auto r = a.digits[i];
		for (int y = 0; y < r.h; ++y) {
			auto p = data + 4 * ((r.y + y) * a.width + r.x);
			for (int x = 0; x < r.w; ++x, p += 4) p[0] = p[1] = p[2] = 255;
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

const Atlas* Acquire(int digitH, int pipW, int pipH, int railH) {
	static Atlas a{};
	static int ids[5] = {-1, -1, -1, -1, -1};
	static int lastDigit = 0, lastPipW = 0, lastPipH = 0, lastRail = 0;
	static int epoch = -1;
	static void* surface = nullptr;
	static bool stale = false;
	if (digitH <= 0 || pipW <= 0 || pipH <= 0 || railH <= 0) {
		stale = true;
		ready = false;
		return nullptr;
	}
	digitH = std::clamp(digitH, 10, 288);
	pipW = std::clamp(pipW, 5, 48);
	pipH = std::clamp(pipH, 8, 72);
	railH = std::clamp(railH, 3, 24);
	const int current = SurfUiFontEpoch();
	if (!stale && surface == g_surf && epoch == current && digitH == lastDigit && pipW == lastPipW
		&& pipH == lastPipH && railH == lastRail)
		return ready ? &a : nullptr;
	stale = false;
	if (surface != g_surf) {
		for (int& id : ids) id = -1;
	}
	surface = g_surf;
	epoch = current;
	lastDigit = digitH;
	lastPipW = pipW;
	lastPipH = pipH;
	lastRail = railH;
	ready = false;
	a.digitH = digitH;
	a.pipW = pipW;
	a.pipH = pipH;
	a.railH = railH;
	const auto factory = SurfFindRgbaTextureFactory();
	if (!factory.create) return nullptr;
	int pot = 128;
	bool packed = false;
	for (; pot <= 2048; pot <<= 1) {
		a.width = a.height = pot;
		if (Pack(a)) { packed = true; break; }
	}
	if (!packed) return nullptr;
	std::unique_ptr<BYTE[]> pixels(new (std::nothrow) BYTE[a.width * a.height * 4]);
	if (!pixels || !Bake(pixels.get(), a)) return nullptr;
	const int slot = Slot(pot);
	if (slot < 0 || slot >= 5) return nullptr;
	if (ids[slot] < 0) ids[slot] = factory.create(factory.surface, true);
	a.id = ids[slot];
	ready = a.id >= 0 && Upload(a, pixels.get());
	return ready ? &a : nullptr;
}

void Invalidate() {
	Acquire(0, 0, 0, 0);
}

void RetireFaulted() {
	// Keep the failed cache key until the surface, epoch or dimensions change.
	ready = false;
}
} // namespace shove_art
