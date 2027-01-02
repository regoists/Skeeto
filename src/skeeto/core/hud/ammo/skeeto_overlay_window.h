#pragma once

#include <Windows.h>
#include <atomic>
#include <optional>

struct HudLayerSnapshot;

void XhairGdiplusInit();
bool XhairGdiplusReady();
void XhairGdiplusShutdown();

// The Surface texture bake borrows the overlay session until it finishes with GDI+.
struct XhairGdiBorrow {
	bool live;
	XhairGdiBorrow();
	~XhairGdiBorrow();
	XhairGdiBorrow(const XhairGdiBorrow&) = delete;
	XhairGdiBorrow& operator=(const XhairGdiBorrow&) = delete;
};

// Each presentation owns a separate timer on the shared overlay thread.
// A refused timer stays suspended until hide/cleanup instead of spinning on sync.
class OverlayRenderRetry {
public:
	bool Pending() const { return timer.has_value(); }
	void Schedule();
	void Cancel();
	bool Consume(const MSG& msg);
private:
	std::optional<UINT_PTR> timer;
};

// The overlay UI thread owns presentation and its retry timer.
void HudLayerPresent(const HudLayerSnapshot& frame, const std::atomic_bool& wantShown, std::atomic_bool& canDraw);
void HudLayerDestroyPresentation();
void HudLayerCancelRenderRetry();
bool HudLayerConsumeRenderRetry(const MSG& msg);
