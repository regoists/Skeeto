#include "bus/commands/skeeto_skcmd_decls.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/system/skeeto_cfg_override_impl.h"
#include <cstdio>
#include <cstring>

static void SkCmd_CfgStatus() {
	char line[280]{};
	snprintf(line, sizeof(line),
		"[Skeeto] Config Override: %s  preset=%s  files=%d  restore=%s",
		g_optCfgOverride ? "ON" : "OFF",
		g_cfgOverridePreset[0] ? g_cfgOverridePreset : "(none)",
		g_cfgOvPresetCount,
		g_optCfgOverrideRestore ? "ON" : "OFF");
	ConEcho(line);
}

static void CfgCommandCycle(int delta, const char* missing) {
	if (!CfgOvCycle(delta)) {
		ConEcho(missing);
		return;
	}
	SaveSettings();
	SkCmd_CfgStatus();
}

static void CfgCommandApply(const char* missing) {
	if (!g_cfgOverridePreset[0]) {
		ConEcho(missing);
		return;
	}
	g_optCfgOverride = true;
	CfgOvApply(false);
	SaveSettings();
	SkCmd_CfgStatus();
}

void SkCmd_Cfg(int* cmd) {
	if (g_cfgOvNeedScan) CfgOvScanPresets();
	const int argc = CmdArgC(cmd);
	if (argc < 2) {
		SkCmd_CfgStatus();
		ConEcho("[Skeeto] skt_cfg on|off|list|next|prev|apply|reload|set <name>");
		ConEcho("[Skeeto] bind helpers: skt_cfg_next / skt_cfg_prev / skt_cfg_apply");
		return;
	}
	const char* a = CmdArg(cmd, 1);
	if (!_stricmp(a, "on") || !_stricmp(a, "1")) {
		g_optCfgOverride = true;
		CfgOvLoadCurrent();
		CfgOvApply(false);
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "off") || !_stricmp(a, "0")) {
		g_optCfgOverride = false;
		if (g_optCfgOverrideRestore)
			CfgOvRestoreTouched();
		else
			g_cfgOvTouchedCount = 0;
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "list")) {
		if (g_cfgOvPresetCount <= 0) {
			ConEcho("[Skeeto] no left4dead2/cfg/skeeto_*.cfg found");
			return;
		}
		for (int i = 0; i < g_cfgOvPresetCount; ++i) {
			char line[160]{};
			snprintf(line, sizeof(line), "  %s%s",
				g_cfgOvPresets[i],
				(i == g_cfgOvPresetIdx) ? "  <--" : "");
			ConEcho(line);
		}
		return;
	}
	if (!_stricmp(a, "next")) {
		CfgCommandCycle(1, "[Skeeto] skt_cfg next: no presets");
		return;
	}
	if (!_stricmp(a, "prev")) {
		CfgCommandCycle(-1, "[Skeeto] skt_cfg prev: no presets");
		return;
	}
	if (!_stricmp(a, "apply") || !_stricmp(a, "exec")) {
		CfgCommandApply("[Skeeto] skt_cfg apply: no preset");
		return;
	}
	if (!_stricmp(a, "reload")) {
		CfgOvScanPresets();
		CfgOvLoadCurrent();
		if (g_optCfgOverride) CfgOvApply(false);
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "set") && argc >= 3) {
		if (!CfgOvSetById(CmdArg(cmd, 2))) {
			ConEcho("[Skeeto] skt_cfg set: preset not found");
			return;
		}
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	ConEcho("[Skeeto] skt_cfg on|off|list|next|prev|apply|reload|set <name>");
}
void SkCmd_CfgNext(int*) {
	CfgCommandCycle(1, "[Skeeto] skt_cfg_next: no presets");
}
void SkCmd_CfgPrev(int*) {
	CfgCommandCycle(-1, "[Skeeto] skt_cfg_prev: no presets");
}
void SkCmd_CfgApply(int*) {
	if (g_cfgOvNeedScan) CfgOvScanPresets();
	CfgCommandApply("[Skeeto] skt_cfg_apply: no preset");
}
