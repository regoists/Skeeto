#pragma once
#include <Windows.h>

// Carried by value from the page to both renderers. Raw colors are plain text.
// No conversion back to COLORREF: adapters must preserve control state.
struct MenuRowStyle {
	enum Kind : unsigned char { Plain, Toggle, Adjust, Shortcut, Preview };
	COLORREF ink;
	Kind kind;
	bool active; // Toggle state, or selection for adjustments and shortcuts.
	unsigned short suffix; // Appended hint and marker, independent of the numbered prefix.

	constexpr MenuRowStyle(COLORREF color, Kind type = Plain, bool state = false, size_t tail = 0)
		: ink(color), kind(type), active(state), suffix(static_cast<unsigned short>(tail)) {}
};

inline MenuRowStyle MenuToggleStyle(bool on) {
	return {on ? RGB(50, 255, 50) : RGB(255, 50, 50), MenuRowStyle::Toggle, on};
}
