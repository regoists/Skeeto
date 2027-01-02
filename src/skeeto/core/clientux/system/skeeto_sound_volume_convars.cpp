#include "clientux/system/skeeto_sound_volume_runtime.h"
#include "clientux/system/skeeto_sound_volume_bus_externs.h"
#include "settings/skeeto_clientux_settings.h"
#include "bus/helpers/skeeto_owned_cvar.h"
#include "menu/pages/skeeto_sound_volume_menu.h"

// Audio mixer ConVar registration and state; push/sync live in skeeto_sound_volume_runtime.cpp.
void* g_audioMixerVars[kAudioMixerConVarCount]{};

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
		int* value = AudioMixerPercentPtr(i);
		g_audioMixerVars[i] = RegisterSkeetoOwnedIntConVar(names[i], help[i],
			value ? *value : 100, "100", 0, 100);
	}
}
