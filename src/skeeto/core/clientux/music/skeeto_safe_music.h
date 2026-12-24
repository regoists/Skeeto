#pragma once

#include <atomic>
#include <cstdio>

struct SkeetoSafeMusicCatalog;

enum class SafeMusicMenuAction : unsigned char {
	ToggleEnabled, ToggleRandom, OpenTrackList, AdjustVolume, CycleVolumeStep, RescanTracks, Preview, Stop,
};

struct SafeMusicMenuState {
	bool enabled;
	bool random;
	int volume;
	int volumeStep;
};

SafeMusicMenuState SafeMusicOptions();
const SkeetoSafeMusicCatalog& SafeMusicCatalog();
int SafeMusicCatalogEntryCount();
const char* SafeMusicSelectedTrack();
void SafeMusicSelectTrack(int index);
// True when the action changed a saved setting.
bool SafeMusicApplyMenuAction(SafeMusicMenuAction action, int direction = 0);
void SafeMusicLeaveMenu();
int* SafeMusicVolumePtr();
void SafeMusicAdjustVolume(int delta);


void SafeMusicPaintPump(bool menu, const char* gameDirectory, const std::atomic_bool& connected,
	const std::atomic_bool& soundHookInstalled);
bool SafeMusicHookWanted();
bool SafeMusicReplaceStockSample(const char* sample);
void SafeMusicResetChapter();
void SafeMusicRequestTransition();
