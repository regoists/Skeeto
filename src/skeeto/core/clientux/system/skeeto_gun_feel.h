#pragma once

struct GunFeelSettings {
	static constexpr int kLastPreset = 3;
	static constexpr int NormalizePreset(int v) { return v >= 0 && v <= kLastPreset ? v : 0; }

	int preset = 0;
	int gain = 55;
};

extern GunFeelSettings g_gunFeel;

// Snapshot before resolving the sound name. Zero means no sampling.
unsigned GunFeelCaptureSession();
void GunFeelPublishSample(unsigned session, const char* sample);

// Paint owns shot detection, delayed playback and cancellation.
void GunFeelStart();
void GunFeelPump();
void GunFeelOnLocalShot();
void GunFeelStop();
