#pragma once

struct GunFeelSettings {
	static constexpr int kLastPreset = 3;
	static constexpr int NormalizePreset(int v) { return v >= 0 && v <= kLastPreset ? v : 0; }

	int preset = 0;
	int gain = 55;
};

extern GunFeelSettings g_gunFeel;

// The audio hook supplies a normalized, classified gunfire path.
void GunFeelPublishSample(const char* sample);

// Paint owns shot detection, delayed playback and cancellation.
void GunFeelPump();
void GunFeelOnLocalShot();
void GunFeelStop();
