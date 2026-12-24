#pragma once

extern bool g_optWorldHudPerspective;

// Screen-space HUD only. Use the same view-space depth as the perspective
// divide, not radial distance from the local pawn (spectators, third person).
struct WorldHudScale {
	float factor = 1.f;

	void FromDepth(float w) {
		if (!g_optWorldHudPerspective || !(w > 0.f)) return;
		// 320 Source units is the authored size. Protect the crosshair at
		// point-blank range and keep small marks legible across long streets.
		const float ratio = 320.f / w;
		factor = ratio < .5f ? .5f : (ratio > 1.25f ? 1.25f : ratio);
	}

	// Keep thin badge details readable while the anchor follows the full depth.
	WorldHudScale Badge() const {
		return { factor < .75f ? .75f : factor };
	}

	int Px(int pixels) const {
		if (factor == 1.f || !pixels) return pixels;
		const int mag = int((pixels < 0 ? -pixels : pixels) * factor + .5f);
		return pixels < 0 ? -mag : mag;
	}

	// Match the established six-size name font pool. Never create a font
	// for every distinct distance, or retain a resource across an epoch.
	int NamePx(int tall) const {
		const int scaled = Px(tall);
		return scaled < 12 ? 12 : (scaled >= 22 ? 22 : (scaled + 1) & ~1);
	}
};

// The matrix is borrowed only for this call. Optional scale lets line endpoints
// and screen-space consumers reuse the identical projection without HUD work.
inline bool ProjectWorldHudPoint(const float* m, const float* world, float* outSx, float* outSy,
	int sw, int sh, WorldHudScale* scale) {
	const float x = world[0], y = world[1], z = world[2];
	const float w = m[12] * x + m[13] * y + m[14] * z + m[15];
	if (w < 0.001f) return false;
	if (scale) scale->FromDepth(w);
	const float inv = 1.f / w;
	const float nx = (m[0] * x + m[1] * y + m[2] * z + m[3]) * inv;
	const float ny = (m[4] * x + m[5] * y + m[6] * z + m[7]) * inv;
	*outSx = (sw * 0.5f) + (0.5f * nx * sw) + 0.5f;
	*outSy = (sh * 0.5f) - (0.5f * ny * sh) + 0.5f;
	return *outSx > -80.f && *outSx < sw + 80.f && *outSy > -80.f && *outSy < sh + 80.f;
}

bool WorldHudProject(const float* world, float* x, float* y, int sw, int sh, WorldHudScale& scale);
