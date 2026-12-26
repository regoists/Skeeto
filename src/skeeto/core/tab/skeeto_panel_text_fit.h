#pragma once
#include "hud/shared/skeeto_hud_text_fit.h"
#include "bus/helpers/skeeto_surf_helpers.h"

// TAB and chapter panels both disambiguate duplicate players with " (n)".
// Reserve that suffix before clipping the base name, even in narrow cards.
namespace panel_text {
inline void Fit(wchar_t* text, int width, unsigned long font) {
	hud_text::FitText(text, width, [font](const wchar_t* s) { return SurfTextWFont(font, s); });
}

inline void Player(wchar_t (&out)[48], const wchar_t* name, const wchar_t* display,
		int width, unsigned long font) {
	const wchar_t* base = *name ? name : L"?";
	const size_t length = wcslen(base);
	const bool numbered = !wcsncmp(base, display, length) && display[length] == L' ';
	if (!numbered) {
		wcscpy_s(out, *display ? display : base);
		Fit(out, width, font);
		return;
	}
	const wchar_t* suffix = display + length;
	const int suffixW = SurfTextWFont(font, suffix);
	if (suffixW >= width) {
		wcscpy_s(out, suffix + 1);
		Fit(out, width, font);
		return;
	}
	wcscpy_s(out, base);
	Fit(out, width - suffixW, font);
	wcscat_s(out, suffix);
}
}
