#include "clientux/music/skeeto_safe_music.h"
#include "bus/helpers/skeeto_match_rules.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_snapshot.h"
#include "shared/skeeto_bounded_step.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "settings/skeeto_settings_save_schedule.h"

#include "platform/skeeto_music_playback.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

static bool g_optSafeMusic = false, g_safeMusicRandom = false;
static int g_safeMusicVolume = 100, g_safeMusicVolumeStep = 5;
static char g_safeMusicSelected[256]{};
static SkeetoSafeMusicCatalog g_safeMusicCatalog{};
static std::atomic_bool g_safeMusicHookWanted{false}, g_safeMusicChapterClaimed{false};
static std::atomic_bool g_safeMusicRequestBusy{false};
static std::atomic_uint g_safeMusicChapterEpoch{1};
static std::atomic_bool g_safeMusicEventPending{false};
static bool g_safeMusicPreviewPending = false;
static bool g_safeMusicConfigDirty = true;

SafeMusicMenuState SafeMusicOptions() {
	return {g_optSafeMusic, g_safeMusicRandom, g_safeMusicVolume, g_safeMusicVolumeStep};
}

const SkeetoSafeMusicCatalog& SafeMusicCatalog() { return g_safeMusicCatalog; }
int SafeMusicCatalogEntryCount() { return g_safeMusicCatalog.count; }
const char* SafeMusicSelectedTrack() { return g_safeMusicSelected; }
int* SafeMusicVolumePtr() { return &g_safeMusicVolume; }

void SafeMusicSelectTrack(int index) {
	strcpy_s(g_safeMusicSelected, g_safeMusicCatalog.names[index]);
	g_safeMusicConfigDirty = true;
}

void SafeMusicLeaveMenu() {
	g_safeMusicPreviewPending = false;
	if (!g_optSafeMusic) SkeetoSafeMusicCancel();
}

bool SafeMusicApplyMenuAction(SafeMusicMenuAction action, int direction) {
	bool persist = true;
	switch (action) {
	case SafeMusicMenuAction::ToggleEnabled:
		g_optSafeMusic = !g_optSafeMusic;
		if (!g_optSafeMusic) {
			g_safeMusicHookWanted.store(false, std::memory_order_release);
			SafeMusicResetChapter();
		}
		break;
	case SafeMusicMenuAction::ToggleRandom: g_safeMusicRandom = !g_safeMusicRandom; break;
	case SafeMusicMenuAction::OpenTrackList: persist = false; break;
	case SafeMusicMenuAction::AdjustVolume: AudioMixerPushConVars(); persist = false; break;
	case SafeMusicMenuAction::CycleVolumeStep: {
		const int steps[] = {1, 5, 10, 20};
		int index = 0;
		for (int i = 0; i < 4; ++i) if (steps[i] == g_safeMusicVolumeStep) index = i;
		g_safeMusicVolumeStep = steps[(index + direction + 4) % 4];
		break;
	}
	case SafeMusicMenuAction::RescanTracks: SkeetoSafeMusicReload(); break;
	case SafeMusicMenuAction::Preview: SkeetoSafeMusicCancel(); g_safeMusicPreviewPending = true; persist = false; break;
	case SafeMusicMenuAction::Stop: g_safeMusicPreviewPending = false; SkeetoSafeMusicCancel(); persist = false; break;
	}
	g_safeMusicConfigDirty = true;
	return persist;
}

static void SafeMusicSelectedSave(SkeetoSettingsSnapshot& out) {
	out.Print("safe_music_selected=%s\n", g_safeMusicSelected);
}

static void SafeMusicSelectedLoad(const char* key, const char* value) {
	if (strcmp(key, "safe_music_selected") != 0) return;
	strncpy_s(g_safeMusicSelected, value, _TRUNCATE);
	g_safeMusicSelected[strcspn(g_safeMusicSelected, "\r\n")] = 0;
	if (strpbrk(g_safeMusicSelected, "/\\")) g_safeMusicSelected[0] = 0;
}

static void SafeMusicSettingsReset() {
	g_safeMusicSelected[0] = 0;
}

static const SkeetoSettingsField kSafeMusicFields[] = {
	SkeetoField("safe_music_enabled", g_optSafeMusic),
	SkeetoField("safe_music_random", g_safeMusicRandom),
	SkeetoField("safe_music_volume", g_safeMusicVolume).Clamp(0, 100),
	SkeetoField("safe_music_volume_step", g_safeMusicVolumeStep).Normalize([](int v) -> int { return (v == 1 || v == 5 || v == 10 || v == 20) ? v : 5; }),
	SkeetoCustomLines(&SafeMusicSelectedSave),
};

static void SafeMusicClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "safe_music_selected"); }

struct SafeMusicSettingsReg {
	SafeMusicSettingsReg() {
		SkeetoSettingsRegisterFields("safe_music", kSafeMusicFields, &SafeMusicSelectedLoad, &SafeMusicSettingsReset, true, &SafeMusicClaims);
	}
};
static SafeMusicSettingsReg g_safeMusicSettingsReg;
static bool SafeMusicSampleMatches(const char* sample) {
	if (!sample) return false;
	int prefix = 0;
	while (*sample && strchr("@#*^)$!?", *sample) && prefix++ < 16) ++sample;
	char normalized[128]{};
	int length = 0;
	for (; length < (int)sizeof(normalized) - 1 && sample[length]; ++length)
		normalized[length] = sample[length] == '\\' ? '/' : sample[length];
	if (sample[length]) return false;
	return !_stricmp(normalized, "music/safe/themonsterswithout.wav")
		|| !_stricmp(normalized, "music/safe/themonsterswithout_l4d1.wav");
}

static bool SafeMusicRequestChapter() {
	if (!g_safeMusicHookWanted.load(std::memory_order_acquire)) return false;
	if (g_safeMusicChapterClaimed.load(std::memory_order_acquire)) return true;
	if (g_safeMusicRequestBusy.exchange(true, std::memory_order_acq_rel)) return false;
	const unsigned epoch = g_safeMusicChapterEpoch.load(std::memory_order_acquire);
	const bool queued = SkeetoSafeMusicQueuePlay();
	const bool success = queued && epoch == g_safeMusicChapterEpoch.load(std::memory_order_acquire)
		&& g_safeMusicHookWanted.load(std::memory_order_acquire);
	if (success) g_safeMusicChapterClaimed.store(true, std::memory_order_release);
	if (epoch != g_safeMusicChapterEpoch.load(std::memory_order_acquire))
		g_safeMusicChapterClaimed.store(false, std::memory_order_release);
	g_safeMusicRequestBusy.store(false, std::memory_order_release);
	return success;
}

void SafeMusicResetChapter() {
	g_safeMusicChapterEpoch.fetch_add(1, std::memory_order_acq_rel);
	g_safeMusicChapterClaimed.store(false, std::memory_order_release);
	g_safeMusicEventPending.store(false, std::memory_order_release);
	SkeetoSafeMusicCancel();
}

void SafeMusicPaintPump(bool menu, const char* gameDirectory, const std::atomic_bool& connected,
	const std::atomic_bool& soundHookInstalled) {
	const bool feature = g_optSafeMusic && SkeetoFeaturesOn();
	static bool lastMenu = false, lastFeature = false;
	// Once disabled configuration is applied, leave the module at a flags-only gate.
	if (!feature && !menu && !lastMenu && !lastFeature && !g_safeMusicConfigDirty) return;
	static DWORD modeAt = 0;
	static bool scavenge = true;
	const DWORD now = GetTickCount();
	if (feature && (!modeAt || (LONG)(now - modeAt) >= 0)) {
		modeAt = now + 1000;
		const auto mode = ReadMatchMode();
		scavenge = !mode.name[0] || strstr(mode.name, "scavenge") != nullptr;
	}
	const bool hookWanted = feature && !scavenge && connected.load(std::memory_order_acquire);
	const bool wasWanted = g_safeMusicHookWanted.exchange(hookWanted, std::memory_order_acq_rel);
	if (wasWanted && !hookWanted) SafeMusicResetChapter();
	static DWORD configureAt = 0;
	if (g_safeMusicConfigDirty || lastMenu != menu || lastFeature != feature
		|| !configureAt || (LONG)(now - configureAt) >= 0) {
		g_safeMusicConfigDirty = false;
		lastMenu = menu; lastFeature = feature;
		configureAt = now + 100;
		SkeetoSafeMusicConfigure(gameDirectory, feature || menu, g_safeMusicVolume,
			g_safeMusicRandom, g_safeMusicSelected);
	}
	SkeetoSafeMusicResourcePump(!g_paintLoading.load(std::memory_order_relaxed));
	if (menu) SkeetoSafeMusicGetCatalog(&g_safeMusicCatalog);
	// Event is only a fallback: do not replace stock music when the existing ABI hook failed.
	if (g_safeMusicEventPending.exchange(false, std::memory_order_acq_rel)
		&& soundHookInstalled.load(std::memory_order_acquire)) SafeMusicRequestChapter();
	if (g_safeMusicPreviewPending) {
		if (!menu) g_safeMusicPreviewPending = false;
		else if (SkeetoSafeMusicQueuePlay()) g_safeMusicPreviewPending = false;
	}
}

void SafeMusicAdjustVolume(int delta) {
	g_safeMusicVolume = ClampAdd(g_safeMusicVolume, delta, 0, 100);
	AudioMixerPushConVars();
	RequestDeferredSettingsSave(GetTickCount() + 400);
}

bool SafeMusicHookWanted() {
	return g_safeMusicHookWanted.load(std::memory_order_acquire);
}

bool SafeMusicReplaceStockSample(const char* sample) {
	return SafeMusicHookWanted() && SafeMusicSampleMatches(sample) && SafeMusicRequestChapter();
}

void SafeMusicRequestTransition() {
	if (SafeMusicHookWanted())
		g_safeMusicEventPending.store(true, std::memory_order_release);
}
