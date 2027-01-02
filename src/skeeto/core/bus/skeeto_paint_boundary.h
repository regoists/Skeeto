#pragma once
#include <Windows.h>

struct PaintRenderProbeScope {
	bool active = false;
	bool origOpen = false;
	LARGE_INTEGER start{};
	LARGE_INTEGER origStart{};
	LONGLONG origTicks = 0;
	PaintRenderProbeScope();
	void OrigBegin();
	void OrigEnd();
	~PaintRenderProbeScope();
};

void PaintCacheLocalPawn();
void PumpGameThreadMapEnterReset();
void PumpBoundaryOverlayClear();
void ClientUxApplyMapStableCvars();
void HudPostMissionQuietBegin(const char* why);
void HudMapEnterStableArm(const char* why);

extern bool g_hudPostMissionQuiet;
extern bool g_worldHudRealism;
extern char g_elimLastMap[64];
