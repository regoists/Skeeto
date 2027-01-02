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
		g_cfgOverride.enabled ? "ON" : "OFF",
		g_cfgOverride.preset[0] ? g_cfgOverride.preset : "(none)",
		g_cfgPresets.count,
		g_cfgOverride.restore ? "ON" : "OFF");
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
	if (!CfgOvApplyNow()) {
		ConEcho(missing);
		return;
	}
	SaveSettings();
	SkCmd_CfgStatus();
}

void SkCmd_Cfg(int* cmd) {
	CfgOvScanIfNeeded();
	const int argc = CmdArgC(cmd);
	if (argc < 2) {
		SkCmd_CfgStatus();
		ConEcho("[Skeeto] skt_cfg on|off|list|next|prev|apply|reload|set <name>");
		ConEcho("[Skeeto] bind helpers: skt_cfg_next / skt_cfg_prev / skt_cfg_apply");
		return;
	}
	const char* a = CmdArg(cmd, 1);
	if (!_stricmp(a, "on") || !_stricmp(a, "1")) {
		CfgOvSetEnabled(true);
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "off") || !_stricmp(a, "0")) {
		CfgOvSetEnabled(false);
		SaveSettings();
		SkCmd_CfgStatus();
		return;
	}
	if (!_stricmp(a, "list")) {
		if (g_cfgPresets.count <= 0) {
			ConEcho("[Skeeto] no left4dead2/cfg/skeeto_*.cfg found");
			return;
		}
		for (int i = 0; i < g_cfgPresets.count; ++i) {
			char line[160]{};
			snprintf(line, sizeof(line), "  %s%s",
				g_cfgPresets.ids[i],
				(i == g_cfgOverride.presetIndex) ? "  <--" : "");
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
		CfgOvRescanPresets(CfgOvRescan::ApplyIfEnabled);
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
	CfgOvScanIfNeeded();
	CfgCommandApply("[Skeeto] skt_cfg_apply: no preset");
}
