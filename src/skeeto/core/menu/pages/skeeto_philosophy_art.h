#pragma once
// Baked art for the Philosophy and Vision page: logo sticker, reticle ring, glow and line icons.
#include <Windows.h>

namespace philosophy_art {
struct Region { int x, y, w, h; };
enum Icon { Choice, Simple, Restraint, Quality, Source, Free, Accessible, Open, IconCount };

// Page units; the atlas holds each piece at its display size.
constexpr int kLogoW = 400, kLogoH = 286, kRing = 216, kIcon = 36;

// White RGBA sheets twice as wide as tall. One reusable texture per size,
// so a resolution or language change never resizes a live ID.
class Sheet {
public:
	static constexpr int kSizes = 4;
	static constexpr int Width(int size) { return 512 << size; }
	bool Upload(int size, const BYTE* rgba);
	int id = -1, width = 0, height = 0;
private:
	int ids[kSizes] = {-1, -1, -1, -1};
	void* surface = nullptr;
};

struct Atlas {
	Sheet sheet;
	Region logo{}, ring{}, glow{}, icons[IconCount]{};
};

// Paint thread only. Bakes once per scale and Surface epoch; null while unavailable.
const Atlas* Acquire(float scale);
} // namespace philosophy_art
