#pragma once

#include <atomic>
#include <Windows.h>

struct MainUiLayoutSlot;
struct MainUiSlotPaintState {
	const unsigned long (&fonts)[4];
	const int (&fontPx)[4];
	const std::atomic_bool& underlay;
	bool mouseMode;
	int focus;
	int pressed;
	int backdrop;
};

inline bool MainUiSlotArrow(int action) {
	return (action>=100&&action<=108)||action==200||action==204||action==206||action==903;
}

void MainUiPaintSlot(const MainUiLayoutSlot& slot, const MainUiSlotPaintState& paint, int id,
	int x, int y, int w, int h, int hoverId, const wchar_t* titleOverride, unsigned titleVersion);

// Existing Paint-owned sources of slot presentation data.
int MainUiAddonsRead();
COLORREF MainUiBackdropColor(COLORREF accent);
