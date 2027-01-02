#include "settings/skeeto_clientux_settings.h"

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
int g_optClientGunfireVol = 100;
int g_optClientWeaponHandlingVol = 100;
int g_optClientMeleeVol = 100;
int g_optClientChainsawVol = 100;
int g_optClientFootstepVol = 100;
int g_optClientSurvivorVoiceVol = 100;
int g_optClientSpecialInfectedVol = 100;
int g_optClientCommonInfectedVol = 100;
int g_optClientTankVol = 100;
int g_optClientWitchVol = 100;
int g_optClientExplosionVol = 100;
int g_optClientThrowableVol = 100;
int g_optClientAmbientVol = 100;
int g_optClientUiVol = 100;
int g_optClientVehicleVol = 100;
int g_optClientItemVol = 100;
int g_optClientScriptCueVol = 100;


void ClientUxSettingsClampVolumes() {
	int* values[] = {
		&g_optClientGunfireVol, &g_optClientWeaponHandlingVol,
		&g_optClientMeleeVol, &g_optClientChainsawVol, &g_optClientFootstepVol,
		&g_optClientSurvivorVoiceVol, &g_optClientSpecialInfectedVol,
		&g_optClientCommonInfectedVol, &g_optClientTankVol, &g_optClientWitchVol,
		&g_optClientExplosionVol, &g_optClientThrowableVol, &g_optClientAmbientVol,
		&g_optClientUiVol, &g_optClientVehicleVol, &g_optClientItemVol,
		&g_optClientScriptCueVol,
	};
	for (int* value : values) {
		if (*value < 0) *value = 0;
		if (*value > kSoundVolumeMax) *value = kSoundVolumeMax;
	}
}

void ClientUxSettingsClampVolStep() {
	if (g_optClientSoundVolStep != 1 && g_optClientSoundVolStep != 5
		&& g_optClientSoundVolStep != 10 && g_optClientSoundVolStep != 20)
		g_optClientSoundVolStep = 1;
}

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
	SkeetoField("client_gunfire_volume", g_optClientGunfireVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_weapon_handling_volume", g_optClientWeaponHandlingVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_melee_volume", g_optClientMeleeVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_chainsaw_volume", g_optClientChainsawVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_footstep_volume", g_optClientFootstepVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_survivor_voice_volume", g_optClientSurvivorVoiceVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_special_infected_volume", g_optClientSpecialInfectedVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_common_infected_volume", g_optClientCommonInfectedVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_tank_volume", g_optClientTankVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_witch_volume", g_optClientWitchVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_explosion_volume", g_optClientExplosionVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_throwable_volume", g_optClientThrowableVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_ambient_volume", g_optClientAmbientVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_ui_volume", g_optClientUiVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_vehicle_volume", g_optClientVehicleVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_item_volume", g_optClientItemVol).Clamp(0, kSoundVolumeMax),
	SkeetoField("client_script_cue_volume", g_optClientScriptCueVol).Clamp(0, kSoundVolumeMax),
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
