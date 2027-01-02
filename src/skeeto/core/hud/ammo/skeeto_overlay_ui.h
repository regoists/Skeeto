#pragma once

#include <Windows.h>
#include <atomic>

struct HudLayerSnapshot;

// Start requests an owner without waiting. HasThread means its queue is ready.
bool OverlayUiStart();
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
