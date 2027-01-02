#pragma once

struct TeamWorldNameStyle {
	static constexpr int kMinSize = 12;
	static constexpr int kMaxSize = 22;
	static constexpr int kDefaultColor = 0x00FFEBD2; // COLORREF, RGB(210, 235, 255)
	static constexpr int kDefaultSize = 14;

	int color = kDefaultColor;
	int size = kDefaultSize;
};

struct TeamWorldNamesSettings {
	bool native = false; // Stock labels and replacement names are independent.
	bool enabled = false;
	TeamWorldNameStyle style;
};
extern const TeamWorldNamesSettings& g_teamWorldNames;

void NativeWorldNamesToggle();
void TeamWorldNamesToggle();
void TeamWorldNamesApplyStyle(TeamWorldNameStyle style);

bool NativeWorldNamesWanted();
bool TeamWorldNamesWanted();

// Replacement names are drawable now, so the stock target ID may be parked.
bool TeamWorldNamesReady();
void TeamWorldHudPaint();
// Game/Paint thread: installs, removes and gates the stock player-label hook.
void WorldNamesStockPaintTick();
void TeamWorldHudInvalidateFonts();
