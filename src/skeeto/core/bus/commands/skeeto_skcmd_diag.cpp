#include "clientux/system/skeeto_hold_to_fire_externs.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "view/skeeto_xhair_texture.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_ui_worker.h"
#include "clientux/system/skeeto_render_probe.h"
#include "hud/satellite/skeeto_stock_hud.h"
#include "hud/ammo/skeeto_overlay_ui.h"
#include "clientux/system/skeeto_throw_land_externs.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/skeeto_paint_boundary.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include <Windows.h>
#include <atomic>
#include <cstdio>

inline int SkCmdArgC(const int* cmd) { return CmdArgC(cmd); }
inline const char* SkCmdArg(const int* cmd, int i) { return CmdArg(cmd, i); }

void SkCmd_RenderProbe(int* cmd) {
	if (CmdArgC(cmd) >= 2 && !_stricmp(CmdArg(cmd, 1), "off")) {
		g_renderProbeUntil.store(0, std::memory_order_relaxed);
		ConEcho("[Skeeto] Render probe: OFF");
		return;
	}
	LARGE_INTEGER freq{};
	if (!QueryPerformanceFrequency(&freq) || freq.QuadPart <= 0) {
		g_renderProbeUntil.store(0, std::memory_order_relaxed);
		ConEcho("[Skeeto] Render probe unavailable: QPC frequency query failed");
		return;
	}
	const bool watch = CmdArgC(cmd) >= 2 && !_stricmp(CmdArg(cmd, 1), "watch");
	render_probe::sample.Start(GetTickCount(),freq.QuadPart,watch);
	g_throwPredictDiag.probeMaxUs.store(0, std::memory_order_relaxed);
	ConEcho(watch ? "[Skeeto] Watching Paint for 30 minutes. Run skeeto_dump_render_state after the slowdown."
		: "[Skeeto] Render probe: sampling 10 seconds; run skeeto_dump_render_state afterwards");
}
void SkCmd_DumpRenderState(int*) {
	using render_probe::Ms;
	const auto& probe = render_probe::sample;
	char out[300]{};
	const DWORD now = GetTickCount();
	const DWORD until = g_renderProbeUntil.load(std::memory_order_relaxed);
	const DWORD remain = (until && (LONG)(until - now) > 0) ? (until - now) : 0;
	snprintf(out, sizeof(out),
		"[Skeeto] map ingame=%d loading=%d quiet=%d resetPending=%d cvarPending=%d paintDt=%lums",
		g_paintInGame.load(std::memory_order_relaxed) ? 1 : 0,
		g_paintLoading.load(std::memory_order_relaxed) ? 1 : 0,
		g_hudPostMissionQuiet ? 1 : 0,
		g_mapEnterGameThreadResetPending.load(std::memory_order_relaxed) ? 1 : 0,
		g_mapEnterCvarReapplyPending.load(std::memory_order_relaxed) ? 1 : 0,
		(unsigned long)g_paintLastDtMs.load(std::memory_order_relaxed));
	ConEcho(out);
	snprintf(out, sizeof(out),
		"[Skeeto] textures cache=%d creates=%d drawFaults=%u queryFaults=%u createFaults=%u invalid=%u xhairInvalid=%u",
		g_hudMatN, g_hudMatCreateTotal, g_surfTextureDrawFaults,
		g_surfTextureQueryFaults, g_surfTextureCreateFaults,
		g_hudMatInvalidations, g_texXhairInvalidations);
	ConEcho(out);
	const auto hudHide = HudHideDiagnostics();
	snprintf(out, sizeof(out),
		"[Skeeto] vgui bags=%d/%d/%d/%d/%d/%d searches=%u faults=%u visibleWrites=%u staleDrops=%u overlayOwned=%d",
		hudHide.team, hudHide.weapon, hudHide.pickup, hudHide.script, hudHide.progress, hudHide.tips,
		hudHide.searches, hudHide.faults, hudHide.bags.visibleCalls,
		hudHide.bags.totalIdentityDrops, g_overlayClearAt ? 1 : 0);
	ConEcho(out);
	snprintf(out, sizeof(out),
		"[Skeeto] probe frames=%u slow25ms=%u maxTotal=%.3fms maxOrig=%.3fms maxSkeeto=%.3fms remaining=%lums",
		probe.frames, probe.slowFrames,
		Ms(probe.maxTotal),
		Ms(probe.maxOrig),
		Ms(probe.maxSkeeto),
		(unsigned long)remain);
	ConEcho(out);
	const auto& w = probe.worst;
	if (w.intervals) {
		using namespace render_probe;
		const double interval = Ms(w.elapsed)/w.intervals;
		auto avg = [&](Stage i) { return Ms(w.cost[i])/w.intervals; };
		const double sk = avg(NavPump)+avg(NavDraw)+avg(Cache)+avg(Hud)+avg(Other);
		snprintf(out, sizeof(out),
			"[Skeeto] slowest gameplay second: n=%u slow25ms=%u avg ms: interval=%.2f outsidePaint=%.2f orig=%.2f skeeto=%.2f "
			"(navPump=%.2f navDraw=%.2f cache=%.2f hud=%.2f other=%.2f)",
			w.intervals,w.slow,interval,interval-avg(Original)-sk,avg(Original),sk,
			avg(NavPump),avg(NavDraw),avg(Cache),avg(Hud),avg(Other));
		ConEcho(out);
	} else if (probe.watch) {
		ConEcho("[Skeeto] No complete gameplay second recorded. Menus, loads and gaps over 250 ms are excluded.");
	}
	snprintf(out, sizeof(out),
		"[Skeeto] throw preview simulations=%u tracesLast=%u tracesMax=%u candidatesLast=%u limited=%u probeMax=%.3fms onAttack=%d throwTimeOffset=%d handleLookup=%d",
		g_throwPredictDiag.simulations.load(std::memory_order_relaxed),
		g_throwPredictDiag.lastTraces.load(std::memory_order_relaxed),
		g_throwPredictDiag.maxTraces.load(std::memory_order_relaxed),
		g_throwPredictDiag.lastCandidates.load(std::memory_order_relaxed),
		g_throwPredictDiag.limited.load(std::memory_order_relaxed),
		(double)g_throwPredictDiag.probeMaxUs.load(std::memory_order_relaxed) / 1000.0,
		g_throwLandOnAttack ? 1 : 0, g_offThrowTime, g_handleLookupState);
	ConEcho(out);
	snprintf(out, sizeof(out), "[Skeeto] client threads: waitFaults=%u overlayShutdownWait=%lu inputAlive=%d",
		g_clientUiWaitFaults.load(), OverlayUiLastShutdownWait(), g_holdSemiHookAlive.load() ? 1 : 0);
	ConEcho(out);
}
