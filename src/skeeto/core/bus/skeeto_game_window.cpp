#include "bus/skeeto_game_window.h"

#include <atomic>

namespace {
// This atomic only publishes the borrowed handle, never other thread state.
std::atomic<HWND> published{nullptr};

constexpr char kGameClass[] = "Valve001";

// GetWindowThreadProcessId also fails for invalid handles. IsWindow alone
// cannot distinguish a different Source process or a recycled HWND.
DWORD LocalThread(HWND w) {
	static const DWORD processId = GetCurrentProcessId();
	DWORD pid = 0;
	const DWORD tid = w ? GetWindowThreadProcessId(w, &pid) : 0;
	return tid && pid == processId ? tid : 0;
}

BOOL CALLBACK MatchLocalGame(HWND w, LPARAM result) {
	if (!LocalThread(w))
		return TRUE;
	char name[32]{};
	if (!GetClassNameA(w, name, sizeof(name)) || lstrcmpiA(name, kGameClass))
		return TRUE;
	*reinterpret_cast<HWND*>(result) = w;
	return FALSE;
}

HWND FindGameWindow(HWND fallback, bool cold) {
	HWND first = FindWindowA(kGameClass, nullptr);
	if (!first || LocalThread(first))
		return first;
	// Another game can sit above this one. Keep a live local window during
	// GDI refreshes. Only the worker or a cold probe searches past that game.
	if (fallback != first && LocalThread(fallback))
		return fallback;
	if (!cold)
		return nullptr;
	// Skip unrelated windows in the usual multi-game case. Bound traversal
	// of the live Z order, which can change under us. On a longer list use
	// one enumeration rather than mistake a search limit for shutdown.
	HWND next = first;
	for (int i = 0; i < 8; ++i) {
		next = FindWindowExA(nullptr, next, kGameClass, nullptr);
		if (!next || LocalThread(next))
			return next;
	}
	HWND local = nullptr;
	EnumWindows(MatchLocalGame, reinterpret_cast<LPARAM>(&local));
	return local;
}

HWND ValidateOrFind(HWND observed, bool cold) {
	return LocalThread(observed) ? observed : FindGameWindow(nullptr, cold);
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
	if (lookup == GameWindowLookup::Verified)
		return LocalThread(observed) ? observed : nullptr;
	const HWND found = lookup == GameWindowLookup::Refresh
		? FindGameWindow(observed, false)
		: ValidateOrFind(observed, lookup == GameWindowLookup::Probe);
	if (lookup != GameWindowLookup::Probe)
		PublishIfUnchanged(observed, found);
	return found;
}

bool PollGameWindow(HWND& game) {
	static bool seen = false;
	const HWND observed = published.load(std::memory_order_relaxed);
	game = ValidateOrFind(observed, true);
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
	const DWORD tid = LocalThread(game);
	sample.local = tid != 0;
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
	current_ = ValidateOrFind(current_, false);
	return current_;
}

OverlayGameWindow::~OverlayGameWindow() {
	PublishIfUnchanged(observed, current_);
}
