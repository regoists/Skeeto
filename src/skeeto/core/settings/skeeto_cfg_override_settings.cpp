#include "settings/skeeto_cfg_override_settings.h"
#include "clientux/system/skeeto_cfg_override_impl.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

bool g_optCfgOverride = false;
bool g_optCfgOverrideRestore = false;
char g_cfgOverridePreset[kCfgOvIdMax]{};
bool g_cfgOvNeedScan = true;
bool g_cfgOvLoaded = false;

static void CfgOverrideCopyPresetValue(const char* value) {
	if (!value) return;
	while (*value == ' ' || *value == '\t') ++value;
	const char* end = value + strlen(value);
	while (end > value && (end[-1] == '\r' || end[-1] == '\n' || end[-1] == ' ' || end[-1] == '\t')) --end;
	const size_t valueLen = (size_t)(end - value);
	const size_t copyLen = valueLen < sizeof(g_cfgOverridePreset) - 1 ? valueLen : sizeof(g_cfgOverridePreset) - 1;
	memcpy(g_cfgOverridePreset, value, copyLen);
	g_cfgOverridePreset[copyLen] = 0;
	g_cfgOvNeedScan = true;
	g_cfgOvLoaded = false;
}

static void CfgOverridePresetSave(SkeetoSettingsSnapshot& out) {
	out.Print("cfg_override_preset=%s\n", g_cfgOverridePreset[0] ? g_cfgOverridePreset : "");
}

static void CfgOverridePresetLoad(const char* key, const char* value) {
	if (!_stricmp(key, "cfg_override_preset") || !_stricmp(key, "cvar_override_preset"))
		CfgOverrideCopyPresetValue(value);
}

static void CfgOverrideSettingsReset() {
	g_cfgOverridePreset[0] = 0;
	g_cfgOvNeedScan = true;
	g_cfgOvLoaded = false;
	g_cfgOvLineCount = 0;
	g_cfgOvPresetCount = 0;
	g_cfgOvPresetIdx = -1;
	g_cfgOvTouchedCount = 0;
}

static const SkeetoSettingsField kCfgOverrideFields[] = {
	SkeetoField("cfg_override", g_optCfgOverride),
	SkeetoField("cvar_override", g_optCfgOverride).Alias(),
	SkeetoCustomLines(&CfgOverridePresetSave),
	SkeetoField("cfg_override_restore", g_optCfgOverrideRestore),
};

static void CfgOverrideClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "cfg_override_preset"); }

struct CfgOverrideSettingsReg {
	CfgOverrideSettingsReg() {
		SkeetoSettingsRegisterFields("cfg_override", kCfgOverrideFields, &CfgOverridePresetLoad, &CfgOverrideSettingsReset, false, &CfgOverrideClaims);
	}
};
static CfgOverrideSettingsReg g_cfgOverrideSettingsReg;
