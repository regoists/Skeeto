#include "bus/skeeto_game_window.h"

#include <atomic>

namespace {
// This atomic only publishes the borrowed handle, never other thread state.
std::atomic<HWND> published{nullptr};

HWND FindGameWindow() {
	HWND w = FindWindowA("Valve001", nullptr);
	return w && IsWindow(w) ? w : nullptr;
}

HWND ValidateOrFind(HWND observed) {
	return observed && IsWindow(observed) ? observed : FindGameWindow();
}

// Keep the handle chosen for this operation. A slow search or delayed overlay
// must not restore it over a different window published in the meantime.
void PublishIfUnchanged(HWND observed, HWND found) {
	if (found != observed)
		published.compare_exchange_strong(observed, found, std::memory_order_relaxed);
}
} // namespace

HWND ResolveGameWindow(GameWindowLookup lookup) {
	const HWND observed = published.load(std::memory_order_relaxed);
	if (lookup == GameWindowLookup::Published || (lookup == GameWindowLookup::IfMissing && observed))
		return observed;
	const HWND found = lookup == GameWindowLookup::Refresh ? FindGameWindow() : ValidateOrFind(observed);
	if (lookup != GameWindowLookup::Probe)
		PublishIfUnchanged(observed, found);
	return found;
}

bool PollGameWindow(HWND& game) {
	static bool seen = false;
	const HWND observed = published.load(std::memory_order_relaxed);
	game = ValidateOrFind(observed);
	if (!game)
		return !seen; // Do not change the published handle on the shutdown path.
	PublishIfUnchanged(observed, game);
	seen = true;
	return true;
}

bool GameWindowCursor(int width, int height, int& x, int& y) {
	const HWND game = ResolveGameWindow(GameWindowLookup::Published);
	POINT p{};
	RECT client{};
	if (!game || !GetCursorPos(&p) || !ScreenToClient(game, &p)
		|| !GetClientRect(game, &client) || client.right <= 0 || client.bottom <= 0)
		return false;
	x = MulDiv(p.x, width, client.right);
	y = MulDiv(p.y, height, client.bottom);
	return true;
}

GameInputFocus InputFocusSample(HWND game) {
	GameInputFocus sample{};
	sample.foreground = GetForegroundWindow();
	const DWORD tid = game ? GetWindowThreadProcessId(game, nullptr) : 0;
	GUITHREADINFO gi{};
	gi.cbSize = sizeof(gi);
	if (tid && GetGUIThreadInfo(tid, &gi)) {
		sample.available = true;
		sample.focus = gi.hwndFocus;
		sample.capture = gi.hwndCapture;
		sample.flags = gi.flags;
	}
	return sample;
}

OverlayGameWindow::OverlayGameWindow()
	: observed(ResolveGameWindow(GameWindowLookup::Published)), current_(observed) {}

HWND OverlayGameWindow::ForPresent() {
	current_ = ValidateOrFind(current_);
	return current_;
}

OverlayGameWindow::~OverlayGameWindow() {
	PublishIfUnchanged(observed, current_);
}
