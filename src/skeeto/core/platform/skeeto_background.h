#pragma once

#include <Windows.h>

enum SkeetoBackgroundType : int {
	SKEETO_BG_IMAGE = 1,
	SKEETO_BG_VIDEO_MP4 = 2,
	SKEETO_BG_VIDEO_BIK = 3,
};

enum SkeetoBackgroundFit : int {
	SKEETO_BG_COVER = 0,
	SKEETO_BG_CONTAIN = 1,
	SKEETO_BG_STRETCH = 2,
};

// MP4 end-of-stream only. Images and BIK keep their existing one-shot / native loop.
enum SkeetoBackgroundMp4Advance : int {
	SKEETO_BG_MP4_LOOP = 0,
	SKEETO_BG_MP4_SEQUENTIAL = 1,
	SKEETO_BG_MP4_RANDOM = 2,
};

struct SkeetoBackgroundFrame {
	// Media Foundation/WIC native 32-bit order: B, G, R, A in memory.
	const unsigned char* bgra;
	int width;
	int height;
	unsigned int serial;
	int fit;
};

struct SkeetoBackgroundNativeVideo {
	// Absolute loose/cache path consumed by the game's native VBik001 player.
	char path[520];
	unsigned int generation;
	int fit;
};

using SkeetoBackgroundLogFn = void(*)(const char* format, ...);

// All public control functions except SignalStop/Shutdown run on Skeeto's Paint
// thread. Source IFileSystem access therefore never escapes to the decoder worker.
void SkeetoBackgroundInitialize(const char* gameLeft4Dead2Dir, SkeetoBackgroundLogFn logFn);
void SkeetoBackgroundSignalStop();
void SkeetoBackgroundShutdown();

void SkeetoBackgroundSetEnabled(bool enabled);
bool SkeetoBackgroundEnabled();
void SkeetoBackgroundSetMenuActive(bool active);

// Startup-only loose-file preload.  It avoids showing the stock BIK while a
// selected MP4 is first discovered/decoded.  No Source filesystem calls.
bool SkeetoBackgroundPreloadLoose();
bool SkeetoBackgroundScan();
bool SkeetoBackgroundReload();
bool SkeetoBackgroundStep(int dir);
bool SkeetoBackgroundNext();
int SkeetoBackgroundCount();
int SkeetoBackgroundCurrentType();
const char* SkeetoBackgroundCurrentId();
const char* SkeetoBackgroundCurrentName();
void SkeetoBackgroundSelect(const char* id);
void SkeetoBackgroundSetRandomStart(bool enabled);
bool SkeetoBackgroundRandomStart();
void SkeetoBackgroundSetMp4Advance(int mode);
int SkeetoBackgroundMp4Advance();
// Paint only: consume an MP4 end request and queue the next MP4 (order / random).
bool SkeetoBackgroundPumpMp4Advance();

void SkeetoBackgroundSetFit(int fit);
int SkeetoBackgroundFitMode();
void SkeetoBackgroundSetVolume(int volumePercent);
int SkeetoBackgroundVolume();

struct SkeetoBackgroundPlayback {
	bool available = false, paused = false, seekable = false;
	LONGLONG position = 0, duration = 0; // source time, 100 ns
};
SkeetoBackgroundPlayback SkeetoBackgroundGetPlayback();
bool SkeetoBackgroundSetPaused(bool paused);
bool SkeetoBackgroundSeek(LONGLONG position);

// Returns the renderer-owned latest frame. The pointer remains valid on the
// Paint thread until the next AcquireFrame/Shutdown call.
bool SkeetoBackgroundAcquireFrame(SkeetoBackgroundFrame* out);
bool SkeetoBackgroundAcquireNativeVideo(SkeetoBackgroundNativeVideo* out);
bool SkeetoBackgroundHasFrame();
bool SkeetoBackgroundLoadFailed();
// Paint-thread diagnostics, updated at most once per second. FPS is multiplied
// by ten so callers do not need floating-point synchronization.
int SkeetoBackgroundPresentedFps10();
int SkeetoBackgroundPlaybackRatePercent();
int SkeetoBackgroundQueueDepth();
int SkeetoBackgroundQueueCapacity();
int SkeetoBackgroundQueueMinimum();
int SkeetoBackgroundQueueUnderruns();
