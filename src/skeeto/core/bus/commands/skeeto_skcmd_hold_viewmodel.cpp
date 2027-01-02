#include "bus/commands/skeeto_skcmd_hold_viewmodel.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/system/skeeto_hold_to_fire.h"
#include "view/skeeto_viewmodel_runtime.h"
#include <cstdio>
#include <cstring>

void SkCmd_HoldSemi(int* cmd) {
	const char* arg = CmdArg(cmd, 1);
	if (CmdArgC(cmd) > 2 || (arg[0] && strcmp(arg, "0") && strcmp(arg, "1") && _stricmp(arg, "status"))) {
		ConEcho("[Skeeto] skeeto_hold_semiauto 0|1|status");
		return;
	}
	if (!strcmp(arg, "0") || !strcmp(arg, "1"))
		HoldSemiEnableFromCommand(arg[0] == '1');

	const DWORD base = HoldSemiCycleBaseMs();
	char line[256];
	snprintf(line, sizeof(line),
		"[Skeeto hold semi] enabled=%d aac=%d rate_step=%d press_ms=%u-%u release_ms=%u pulses=%u failures=%u",
		g_holdToFire.enabled ? 1 : 0, g_holdToFire.aac ? 1 : 0, g_holdToFire.rate + 1,
		(unsigned)base, (unsigned)(base + HoldSemiCycleSpanMs()),
		(unsigned)HoldSemiReleaseMs(), HoldSemiClickCount(), HoldSemiClickFailCount());
	ConEcho(line);
}

void SkCmd_ViewModelMirror(int* cmd) { ViewModelConsoleMirror(cmd); }
