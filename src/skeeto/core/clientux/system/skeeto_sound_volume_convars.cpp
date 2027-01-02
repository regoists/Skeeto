#include "clientux/system/skeeto_sound_volume_defs.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_owned_cvar.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "clientux/music/skeeto_safe_music.h"
#include "clientux/music/skeeto_last_music.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include "ui_main/skeeto_mainui_background.h"

#include <algorithm>

bool g_optSound = false;
int g_optSfxVol = kSoundVolumeMax;

static constexpr int kAudioMixerLastMusic = kAudioMixerSafeMusic + 1;
static constexpr int kAudioMixerConVarCount = kAudioMixerLastMusic + 1;
static void* g_audioMixerVars[kAudioMixerConVarCount]{};

static int* MixerSlot(int index) {
	if (index >= 1 && index <= kSoundVolumeSliderCount)
		return &g_classifiedVolumes[index - 1];
	if (index == kAudioMixerHit) return &g_optSfxVol;
	if (index == kAudioMixerSafeMusic) return SafeMusicVolumePtr();
	if (index == kAudioMixerLastMusic) return LastMusicVolumePtr();
	return nullptr;
}

const int* AudioMixerPercentPtr(int index) {
	return MixerSlot(index);
}

static std::atomic_bool g_audioMixerPushPending{false};
static std::atomic<int> g_backgroundVolumePending{-1};

void AudioMixerPushConVars() {
	// Menu/model callers can be outside Paint. Do not call ICvar or run its
	// change callbacks there. The next Paint applies the current UI settings.
	g_audioMixerPushPending.store(true, std::memory_order_release);
}

void BackgroundPushVolumeConVar(int value) {
	g_backgroundVolumePending.store(value, std::memory_order_release);
}

static void BackgroundFlushVolumeConVar() {
	const int value = g_backgroundVolumePending.exchange(-1, std::memory_order_acq_rel);
	if (value >= 0) SkeetoOwnedConVarSetInt(g_backgroundVolumeVar, value);
}

static void AudioMixerFlushConVars() {
	if (!g_audioMixerPushPending.exchange(false, std::memory_order_acq_rel)) return;
	SkeetoOwnedConVarSetInt(g_audioMixerVars[0], g_optClientSoundVolume ? 1 : 0);
	for (int i = 1; i < kAudioMixerConVarCount; ++i)
		if (const int* value = MixerSlot(i)) SkeetoOwnedConVarSetInt(g_audioMixerVars[i], *value);
}

void AudioMixerSyncFromConVars() {
	if (!g_run.load(std::memory_order_relaxed)) return;
	AudioMixerFlushConVars();
	BackgroundFlushVolumeConVar();
	const DWORD now = GetTickCount();
	static DWORD nextSyncAt = 0;
	if (nextSyncAt && (LONG)(now - nextSyncAt) < 0) return;
	nextSyncAt = now + 100;
	BackgroundSyncVolumeFromConVar();
	bool changed = false;
	if (g_audioMixerVars[0]) {
		const int enabled = ConVarReadIntBounded(g_audioMixerVars[0], 0, 1);
		if (enabled >= 0 && (enabled != 0) != g_optClientSoundVolume) {
			g_optClientSoundVolume = enabled != 0;
			changed = true;
		}
	}
	for (int i = 1; i < kAudioMixerConVarCount; ++i) {
		int* value = MixerSlot(i);
		if (!value || !g_audioMixerVars[i]) continue;
		const int volume = ConVarReadIntBounded(g_audioMixerVars[i], 0, kSoundVolumeMax);
		if (volume >= 0 && volume != *value) {
			*value = volume;
			changed = true;
		}
	}
	if (changed) {
		RequestDeferredSettingsSave(now + 800);
	}
}

void AudioMixerToggleCategories() {
	g_optClientSoundVolume = !g_optClientSoundVolume;
	AudioMixerPushConVars();
}

void AudioMixerToggleFeedback() {
	g_optSound = !g_optSound;
	if (!g_optSound) CfThrowVoiceInvalidate();
}

bool AudioMixerEdit(int index, int percent, AudioMixerInput input) {
	int* volume = MixerSlot(index);
	if (!volume) return false;
	percent = std::clamp(percent, 0, kSoundVolumeMax);
	// A held main-menu slider skips unchanged values. An explicit key press
	// still republishes at the limits, including a reset to the default.
	if (input == AudioMixerInput::Slider && *volume == percent) return false;
	*volume = percent;
	if (input == AudioMixerInput::HitFeedback && !percent) CfThrowVoiceInvalidate();
	AudioMixerPushConVars();
	return true;
}

void CycleSoundVolStep(int dir) {
	static const int kSteps[4] = { 1, 5, 10, 20 };
	int idx = 2;
	for (int i = 0; i < 4; ++i) {
		if (kSteps[i] == g_optClientSoundVolStep) { idx = i; break; }
	}
	idx = (idx + (dir >= 0 ? 1 : 3)) % 4;
	g_optClientSoundVolStep = kSteps[idx];
}

void RegisterSkeetoAudioMixerConVars() {
	static_assert(kAudioMixerConVarCount + 1 <= kSkeetoOwnedConVarCapacity);
	static const char* const names[kAudioMixerConVarCount] = {
		"skeeto_audio_mixer_enabled",
		"skeeto_audio_gunfire_volume", "skeeto_audio_weapon_handling_volume",
		"skeeto_audio_melee_volume", "skeeto_audio_chainsaw_volume",
		"skeeto_audio_footstep_volume", "skeeto_audio_survivor_voice_volume",
		"skeeto_audio_special_infected_volume", "skeeto_audio_common_infected_volume",
		"skeeto_audio_tank_volume", "skeeto_audio_witch_volume",
		"skeeto_audio_explosion_volume", "skeeto_audio_throwable_volume",
		"skeeto_audio_ambient_volume", "skeeto_audio_ui_volume",
		"skeeto_audio_vehicle_volume", "skeeto_audio_item_volume",
		"skeeto_audio_script_cue_volume",
		"skeeto_audio_hit_sfx_volume",
		"skeeto_safe_music_volume",
		"skeeto_last_music_volume",
	};
	static const char* const help[kAudioMixerConVarCount] = {
		"Enable Skeeto Audio Mixer category processing (0-1)",
		"Skeeto gunfire volume (0-100)", "Skeeto weapon handling volume (0-100)",
		"Skeeto melee volume (0-100)", "Skeeto chainsaw volume (0-100)",
		"Skeeto footstep volume (0-100)", "Skeeto survivor voice volume (0-100)",
		"Skeeto special infected volume (0-100)", "Skeeto common infected volume (0-100)",
		"Skeeto Tank volume (0-100)", "Skeeto Witch volume (0-100)",
		"Skeeto explosion volume (0-100)", "Skeeto throwable volume (0-100)",
		"Skeeto ambient volume (0-100)", "Skeeto UI volume (0-100)",
		"Skeeto vehicle volume (0-100)", "Skeeto item volume (0-100)",
		"Skeeto ammo cue volume for dry fire, low ammo and magazine drops (0-100)",
		"Skeeto hit feedback SFX volume (0-100)",
		"Skeeto custom safe-room completion music volume (0-100)",
		"Skeeto last-survivor Rainie Love music volume (0-100)",
	};
	g_audioMixerVars[0] = RegisterSkeetoOwnedIntConVar(names[0], help[0],
		g_optClientSoundVolume ? 1 : 0, "0", 0, 1);
	for (int i = 1; i < kAudioMixerConVarCount; ++i) {
		const int* value = MixerSlot(i);
		g_audioMixerVars[i] = RegisterSkeetoOwnedIntConVar(names[i], help[i],
			value ? *value : kSoundVolumeMax, "100", 0, kSoundVolumeMax);
	}
}
