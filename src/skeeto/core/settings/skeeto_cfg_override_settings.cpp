#include "settings/skeeto_cfg_override_settings.h"
#include "clientux/system/skeeto_cfg_override_impl.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

CfgOverrideStatus g_cfgOvStatus{};
const CfgOverrideStatus& g_cfgOverride = g_cfgOvStatus;

static void CfgOverridePresetSave(SkeetoSettingsSnapshot& out) {
	out.Print("cfg_override_preset=%s\n", g_cfgOvStatus.preset);
}

static void CfgOverridePresetLoad(const char* key, const char* value) {
	if (!_stricmp(key, "cfg_override_preset") || !_stricmp(key, "cvar_override_preset"))
		CfgOvLoadPresetSetting(value);
}

static const SkeetoSettingsField kCfgOverrideFields[] = {
	SkeetoField("cfg_override", g_cfgOvStatus.enabled),
	SkeetoField("cvar_override", g_cfgOvStatus.enabled).Alias(),
	SkeetoCustomLines(&CfgOverridePresetSave),
	SkeetoField("cfg_override_restore", g_cfgOvStatus.restore),
};

static void CfgOverrideClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	visit(ctx, "cfg_override_preset");
	visit(ctx, "cvar_override_preset");
}

struct CfgOverrideSettingsReg {
	CfgOverrideSettingsReg() {
		SkeetoSettingsRegisterFields("cfg_override", kCfgOverrideFields, &CfgOverridePresetLoad, &CfgOvResetForSettings, false, &CfgOverrideClaims);
	}
};
static CfgOverrideSettingsReg g_cfgOverrideSettingsReg;
