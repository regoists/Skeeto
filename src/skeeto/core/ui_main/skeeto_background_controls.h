#pragma once

// Background actions from menu keys, the homepage and console commands.
// Each caller keeps its own feedback and immediate/deferred save policy.
bool BackgroundCanSelect();
void BackgroundToggleEngine();
bool BackgroundReloadAssets();
bool BackgroundStepAsset(int direction);
void BackgroundCycleFit(int direction);
void BackgroundToggleRandomStart(bool rememberSelection);
void BackgroundCycleMp4Advance(int direction);
void BackgroundAdjustVolume(int percent);

// The audio mixer flushes queued edits before sampling native volumes on Paint.
void RegisterSkeetoBackgroundVolumeConVar();
void BackgroundFlushVolumeConVar();
void BackgroundSyncVolumeFromConVar();
