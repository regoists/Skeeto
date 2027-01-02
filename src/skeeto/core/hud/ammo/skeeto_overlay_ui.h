#pragma once

#include <Windows.h>
#include <atomic>

struct HudLayerSnapshot;

// Request an owner without waiting. HasThread means its queue is ready.
void OverlayUiTryStart(DWORD now);
bool OverlayUiHasThread();
bool OverlayUiRunning();
bool OverlayUiCanDraw();
DWORD OverlayUiLastShutdownWait();
void OverlayUiShutdown();

void OverlayUiPostSync();
void OverlayUiPostHudSync();
void OverlayUiDestroyHud();
void OverlayUiPresentHud(const HudLayerSnapshot& frame, const std::atomic_bool& wantShown);

// Called by the owner thread to apply host visibility decisions and the latest snapshot.
void OverlayUiApplyHostState();
