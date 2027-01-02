#include "ui_main/skeeto_background_controls.h"
#include "ui_main/skeeto_mainui_background.h"
#include "platform/skeeto_background.h"
#include "settings/skeeto_background_settings.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_owned_cvar.h"
#include "menu/shell/skeeto_menu_page.h"

#include <atomic>

bool BackgroundCanSelect() {
	return g_optBackgroundEngine
		&& !g_backgroundShutdownPending.load(std::memory_order_acquire)
		&& g_backgroundCoreInitialized.load(std::memory_order_acquire);
}

void BackgroundToggleEngine() {
	g_optBackgroundEngine = !g_optBackgroundEngine;
	BackgroundApplyConfig();
	if (BackgroundCanSelect() && SkeetoBackgroundCount() <= 0)
		SkeetoBackgroundScan();
}

bool BackgroundReloadAssets() {
	const bool found = SkeetoBackgroundReload();
	// Explicit reload clears a vanished selection, unlike automatic scanning.
	BackgroundRememberAsset(SkeetoBackgroundCurrentId());
	return found;
}

bool BackgroundStepAsset(int direction) {
	if (!SkeetoBackgroundStep(direction)) return false;
	BackgroundRememberAsset(SkeetoBackgroundCurrentId());
	return true;
}

void BackgroundCycleFit(int direction) {
	g_backgroundFit = MenuCycleWrap(g_backgroundFit, -1, SKEETO_BG_STRETCH, direction);
	SkeetoBackgroundSetFit(g_backgroundFit);
}

void BackgroundToggleRandomStart(bool rememberSelection) {
	g_optBackgroundRandomStart = !g_optBackgroundRandomStart;
	if (g_backgroundShutdownPending.load(std::memory_order_acquire)) return;
	if (g_backgroundCoreInitialized.load(std::memory_order_acquire)) {
		SkeetoBackgroundSetRandomStart(g_optBackgroundRandomStart);
	} else if (g_optBackgroundEngine) {
		// A reopen queued for Paint has no selection yet. Keep the saved ID.
		return;
	}
	if (rememberSelection) BackgroundRememberAsset(SkeetoBackgroundCurrentId());
}

void BackgroundCycleMp4Advance(int direction) {
	g_optBackgroundMp4Advance = MenuCycleWrap(g_optBackgroundMp4Advance,
		SKEETO_BG_MP4_LOOP, SKEETO_BG_MP4_RANDOM, direction);
	if (BackgroundCanSelect())
		SkeetoBackgroundSetMp4Advance(g_optBackgroundMp4Advance);
}

static void* g_backgroundVolumeVar = nullptr;
static std::atomic<int> g_backgroundVolumePending{-1};

// UI changes update playback immediately. Only Paint publishes them to ICvar.
void BackgroundAdjustVolume(int percent) {
	g_backgroundVolume = percent;
	SkeetoBackgroundSetVolume(percent);
	g_backgroundVolumePending.store(percent, std::memory_order_release);
}

void RegisterSkeetoBackgroundVolumeConVar() {
	if (g_backgroundVolumeVar) return;
	g_backgroundVolumeVar = RegisterSkeetoOwnedIntConVar("skeeto_background_volume",
		"Global Skeeto MP4 background volume (0-100)", g_backgroundVolume, "100", 0, 100);
}

void BackgroundFlushVolumeConVar() {
	const int value = g_backgroundVolumePending.exchange(-1, std::memory_order_acq_rel);
	if (value >= 0) SkeetoOwnedConVarSetInt(g_backgroundVolumeVar, value);
}

void BackgroundSyncVolumeFromConVar() {
	if (!g_backgroundVolumeVar) return;
	int volume = ConVarReadIntBounded(g_backgroundVolumeVar, 0, 100);
	if (volume < 0 || volume > 100 || volume == g_backgroundVolume) return;
	g_backgroundVolume = volume;
	SkeetoBackgroundSetVolume(volume);
	// Persist the native ConVar change into the existing Skeeto settings too,
	// but coalesce disk I/O through the established deferred-save path.
	RequestDeferredSettingsSave(GetTickCount() + 800);
}
