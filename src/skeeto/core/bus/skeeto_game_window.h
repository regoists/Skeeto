#pragma once
#include <Windows.h>

// All HWNDs are borrowed. One decision must use the same handle for its
// foreground check, coordinates and actions. Never retain it across callbacks.
enum class GameWindowLookup {
	Published, // No Win32 calls, including when the window is missing.
	Verified,  // Local cached owner only. No discovery for messages or clipboard.
	IfMissing, // Bootstrap only. Keep a non-null handle until a validating poll.
	Validate,  // Rediscover on loss.
	Refresh,   // GDI crosshair and menu scaling follow the current Valve001.
	Probe,     // Cold, non-publishing search for dialogs and window-mode detection.
};

HWND ResolveGameWindow(GameWindowLookup lookup = GameWindowLookup::Validate);

// Worker only. Startup may precede window creation. Loss after discovery is
// the shutdown signal even when the engine and client DLLs are still loaded.
bool PollGameWindow(HWND& game);

struct GameInputFocus {
	HWND foreground{};
	HWND focus{};
	HWND capture{};
	DWORD flags{};
	bool local{};
	bool available{};
};

GameInputFocus InputFocusSample(HWND game);

// Coordinates in the caller's draw space. Keep positions outside the client
// for drag operations. A failed sample leaves both outputs untouched.
bool GameWindowCursor(int width, int height, int& x, int& y);

// Overlay thread only. A frame can render multiple layers. Check the window
// after rendering each bitmap, then publish any replacement at frame end.
class OverlayGameWindow {
public:
	OverlayGameWindow();
	~OverlayGameWindow();
	OverlayGameWindow(const OverlayGameWindow&) = delete;
	const HWND observed;
	HWND ForPresent();
private:
	HWND current_;
};
