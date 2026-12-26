#pragma once

// Engine HUD VTF crosshair per-material tune.
enum { kTexXhairMax = 256, kTexXhairSizeMin = 20, kTexXhairSizeMax = 800, kTexXhairSizeStep = 10 };
struct TexXhairTune {
	char mat[80];
	int size;
	int full;
};

// List / refresh API: view/skeeto_xhair_texture.h
