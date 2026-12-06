#include "bus/commands/skeeto_skcmd_helpers.h"
#include "bus/commands/skeeto_skcmd_background_bus_externs.h"
#include "settings/skeeto_fast_load_settings.h"
#include "platform/skeeto_background.h"
#include "platform/skeeto_background_externs.h"
#include "settings/skeeto_settings_file_save.h"
#include <Windows.h>
#include <atomic>
#include <cstring>

inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }
inline const char* SkCmdArg(const int* cmd, int i) { return CmdArg(cmd, i); }

#include "clientux/loading/skeeto_fast_load.h"
void FastLoadGamePump();

void SkCmd_FastLoad(int* cmd) {
	int mask=0;
	if(CmdArgC(cmd)!=2 || !SkCmdParseBoundedAt(cmd,1,0,32767,&mask)) {
		ConEcho("usage: skeeto_fast_load mask (1=master, 2=paths, 4=VPK, 8=mesh and collision async, 16=background, 32=local start wait, 64=early game view, 128=local transition wait, 256=animation async, 512=reduce forced model caching, 1024=reduce model warm-up, 2048=reduce forced preloading, 4096=skip other map packs, 8192=file filter, 16384=reduce forced texture warm-up; combine; session only)");return;
	}
	g_fastLoadCommand.store(mask, std::memory_order_release);
	// Main-menu/minimized Paint can stop. Apply on the established Paint thread
	// when the engine invokes the command there; other callers only queue it.
	if (GetCurrentThreadId() == skload::g_ownerThread && !skload::g_inside) FastLoadGamePump();
}
void SkCmd_LoadProbe(int* cmd) {
	const char* arg = CmdArgC(cmd) == 2 ? CmdArg(cmd, 1) : "status";
	if (CmdArgC(cmd) > 2) { ConEcho("usage: skeeto_load_probe [0|1|reset|status]"); return; }
	if (!strcmp(arg, "0") || !strcmp(arg, "1")) g_fastLoadDiagCommand.store(arg[0] == '1' ? 1 : 0, std::memory_order_release);
	else if (!strcmp(arg, "reset")) g_fastLoadReset.store(true, std::memory_order_release);
	else if (!strcmp(arg, "status")) g_fastLoadReport.store(true, std::memory_order_release);
	else ConEcho("usage: skeeto_load_probe [0|1|reset|status]");
	if (GetCurrentThreadId() == skload::g_ownerThread && !skload::g_inside) FastLoadGamePump();
}
void SkCmd_BackgroundPause(int* cmd) {
	int value=2;
	if(CmdArgC(cmd)>2||(CmdArgC(cmd)>1&&!SkCmdParseBoundedAt(cmd,1,0,1,&value))){ConEcho("[Skeeto] Usage: skeeto_background_pause [0|1] (no argument: toggle)");return;}
	g_backgroundPauseRequest.store(value,std::memory_order_release);
}
void SkCmd_BackgroundToggle(int*) {
	g_optBackgroundEngine = !g_optBackgroundEngine;
	BackgroundApplyConfig();
	if (g_optBackgroundEngine
		&& g_backgroundCoreInitialized.load(std::memory_order_acquire)
		&& !g_backgroundShutdownPending.load(std::memory_order_acquire)
		&& SkeetoBackgroundCount() <= 0)
		SkeetoBackgroundScan();
	SaveSettings();
	ConEcho(g_optBackgroundEngine
		? "[Skeeto] Background Engine: ON"
		: "[Skeeto] Background Engine: OFF");
}
void SkCmd_BackgroundReload(int*) {
	if (!g_optBackgroundEngine
		|| !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire)) {
		ConEcho("[Skeeto] Background Engine is OFF. Enable it before scanning.");
		return;
	}
	const bool ok = SkeetoBackgroundReload();
	const char* current = SkeetoBackgroundCurrentId();
	strncpy(g_backgroundId, current ? current : "", sizeof(g_backgroundId) - 1);
	g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
	SaveSettings();
	char out[128]{};
	snprintf(out, sizeof(out), "[Skeeto] Background scan: %d asset(s)%s",
		SkeetoBackgroundCount(), ok ? "" : " (none)");
	ConEcho(out);
}
void SkCmd_BackgroundNext(int*) {
	if (!g_optBackgroundEngine
		|| !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire)) {
		ConEcho("[Skeeto] Background Engine is OFF. Enable it before selecting assets.");
		return;
	}
	if (!SkeetoBackgroundNext()) {
		ConEcho("[Skeeto] No background assets found. Use skeeto_background_reload after installing one.");
		return;
	}
	const char* current = SkeetoBackgroundCurrentId();
	strncpy(g_backgroundId, current ? current : "", sizeof(g_backgroundId) - 1);
	g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
	SaveSettings();
	char out[192]{};
	snprintf(out, sizeof(out), "[Skeeto] Background: %s", SkeetoBackgroundCurrentName());
	ConEcho(out);
}
