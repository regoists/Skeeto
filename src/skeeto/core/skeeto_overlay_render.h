#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace Gdiplus { class Graphics; }

// Paint publishes this value snapshot. The UI thread renders its copy.
struct HudLayerSnapshot {
	int screenW = 0, screenH = 0;
	bool ammoRoute = false, ammoShow = false, ammoPreview = false;
	int ammoOffX = 0, ammoOffY = 0, ammoRadius = 0, ammoThick = 0;
	int ammoClip = -1, ammoMaxClip = 0;
	float ammoA0 = 0.f, ammoA1 = 0.f, ammoFrac = 0.f;
	int ammoR = 255, ammoG = 255, ammoB = 255;
    int cursorColor = 1, reloadColor = 0;
	bool reloadRoute = false, reloadShow = false, reloadPreview = false;
	int reloadOffX = 0, reloadOffY = 0, reloadRadius = 0, reloadThick = 0;
	float reloadFrac = 0.f;
    bool fireRoute = false, fireShow = false, firePreview = false;
    int fireOffX = 0, fireOffY = 0, fireRadius = 0, fireSide = 0;
    bool fireReloading = false;
    bool fireReloadEnabled=false,fireShotEnabled=false;
    float fireReloadFrac = 0.f, fireRemainFrac = 0.f;
};

enum class HudLayerKind { Ammo, Reload, FireGate };
struct HudLayerBounds { int left, top, width, height, centerX, centerY; };

COLORREF OverlayHudColor(int index);
bool HudLayerCalcBounds(const HudLayerSnapshot& frame, HudLayerKind kind, HudLayerBounds* out);
bool HudLayerRenderEqual(const HudLayerSnapshot& a, const HudLayerSnapshot& b, HudLayerKind kind);
bool HudLayerRender(Gdiplus::Graphics& gfx, HudLayerKind kind, const HudLayerSnapshot& frame,
	const HudLayerBounds& bounds);

// Release on the owning UI thread before ending its GDI+ session.
void HudLayerReleaseFont();
