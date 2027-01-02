#pragma once

#include "bus/helpers/skeeto_engine_view.h"
#include "settings/skeeto_hud_visibility.h"

// Screen-space HUD only. Use the same view-space depth as the perspective
// divide, not radial distance from the local pawn (spectators, third person).
struct WorldHudScale {
	float factor = 1.f;

	void FromDepth(float w) {
		if (!g_worldDisplay.perspective || !(w > 0.f)) return;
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

// Use depth even when clipping rejects the projected screen coordinates.
// A missing matrix or a point behind the eye publishes no depth.
inline bool WorldHudProject(const float* world, float* x, float* y, int sw, int sh, WorldHudScale& scale) {
	float depth = 0.f;
	const bool visible = EngWorldToScreen(world, x, y, sw, sh, &depth);
	scale.FromDepth(depth);
	return visible;
}
