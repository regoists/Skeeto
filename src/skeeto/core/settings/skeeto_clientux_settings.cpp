#include "settings/skeeto_clientux_settings.h"

#include "clientux/system/skeeto_sound_volume_defs.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

int g_soundVolumeMenuSel = 0; // category index across the mixer pages
int g_soundVolumeAuxSel = -1; // hit / background / safe / last, or none

bool g_optBossHitActiveOnly = true;

bool g_optClientSilentSi = false;
bool g_optClientSilentSiProximity = true;
int g_optClientSilentSiSource = 0;

bool g_optWModelScale = false;
float g_optWModelScaleSi = 1.f;
float g_optWModelScaleCommon = 1.f;

bool g_optClientHideBackItems = false;
bool g_optClientBackItemHidden[(int)ClientBackItemCategory::Count]{};

bool g_optClientSoundVolume = false;
int g_optClientSoundVolStep = 1;
static constexpr ClassifiedVolumes DefaultClassifiedVolumes() {
	ClassifiedVolumes values{};
	for (int& value : values) value = kSoundVolumeMax;
	return values;
}
ClassifiedVolumes g_classifiedVolumes = DefaultClassifiedVolumes();

static void ClampWModelScaleFloat(float* value) {
	if (!(*value == *value)) *value = 1.f;
	if (*value < 0.10f) *value = 0.10f;
	if (*value > 5.00f) *value = 5.00f;
}

static void ClientUxWModelScaleSave(SkeetoSettingsSnapshot& out) {
	out.Print("wmodel_scale_si=%.3f\n", g_optWModelScaleSi);
	out.Print("wmodel_scale_common=%.3f\n", g_optWModelScaleCommon);
}

static int ClientUxNormalizeSilentSiSource(int v) { return v == 1 ? 1 : 0; }
static int ClientUxNormalizeVolStep(int v) { return v == 5 || v == 10 || v == 20 ? v : 1; }

static const SkeetoSettingsField kClientUxFields[] = {
	SkeetoField("client_silent_si", g_optClientSilentSi),
	SkeetoField("client_silent_si_proximity", g_optClientSilentSiProximity),
	SkeetoField("client_silent_si_source", g_optClientSilentSiSource).Normalize(&ClientUxNormalizeSilentSiSource),
	SkeetoField("wmodel_scale", g_optWModelScale),
	SkeetoCustomLines(&ClientUxWModelScaleSave),
	SkeetoField("boss_hit_active_only", g_optBossHitActiveOnly),
	SkeetoField("client_flashlight_brightness_q", g_clientFlashlightBrightnessQ).Clamp(0, 12),
	SkeetoField("client_hide_back_items", g_optClientHideBackItems),
	SkeetoField("client_hide_back_medicine", g_optClientBackItemHidden[(int)ClientBackItemCategory::Medicine]),
	SkeetoField("client_hide_back_medical", g_optClientBackItemHidden[(int)ClientBackItemCategory::Medical]),
	SkeetoField("client_hide_back_throwables", g_optClientBackItemHidden[(int)ClientBackItemCategory::Throwables]),
	SkeetoField("client_hide_back_tongue", g_optClientBackItemHidden[(int)ClientBackItemCategory::Tongue]),
	SkeetoField("client_sound_volume", g_optClientSoundVolume),
	SkeetoField("client_sound_volume_step", g_optClientSoundVolStep).Normalize(&ClientUxNormalizeVolStep),
	SkeetoField("client_gunfire_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Gunfire)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_weapon_handling_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::WeaponHandling)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_melee_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Melee)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_chainsaw_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Chainsaw)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_footstep_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Footsteps)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_survivor_voice_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::SurvivorVoice)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_special_infected_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::SpecialInfected)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_common_infected_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::CommonInfected)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_tank_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Tank)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_witch_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Witch)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_explosion_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Explosions)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_throwable_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Throwables)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_ambient_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Ambient)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_ui_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Ui)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_vehicle_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Vehicles)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_item_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::Items)]).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_script_cue_volume", g_classifiedVolumes[SoundVolumeIndex(SoundVolumeGroup::ScriptCue)]).Clamp(0, kSoundVolumeMax),
};

// World-model scales are floats with their own format and NaN guard.
static void ClientUxSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	float* target = !_stricmp(key, "wmodel_scale_si") ? &g_optWModelScaleSi
		: !_stricmp(key, "wmodel_scale_common") ? &g_optWModelScaleCommon : nullptr;
	float scale = 0.f;
	if (!target || sscanf(value, "%f", &scale) != 1) return;
	ClampWModelScaleFloat(&scale);
	*target = scale;
}

static void ClientUxSettingsReset() {
	g_optWModelScaleSi = 1.f;
	g_optWModelScaleCommon = 1.f;
	g_soundVolumeMenuSel = 0;
	g_soundVolumeAuxSel = -1;
}

static void ClientUxClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	visit(ctx, "wmodel_scale_si");
	visit(ctx, "wmodel_scale_common");
}

struct ClientUxSettingsReg {
	ClientUxSettingsReg() {
		SkeetoSettingsRegisterFields("client_ux", kClientUxFields, &ClientUxSettingsLoad, &ClientUxSettingsReset, false, &ClientUxClaims);
	}
};
static ClientUxSettingsReg g_clientUxSettingsReg;
