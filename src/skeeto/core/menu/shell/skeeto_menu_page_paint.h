#pragma once
#include "menu/shell/skeeto_menu_row.h"

struct MenuChrome;

// One stack instance per menu paint. The same page body runs for both
// measurement passes, drawing, and a classic retry after a failed frame.
struct MenuPagePaint {
	MenuChrome& chrome;
	bool themed; // Active layout, independent of the palette retained after a failed frame.
	COLORREF background, cText, cHint, cMuted, cTitle, cAccent, cSection, cHudOff, cAdjust;

	void Line(int y, MenuRowStyle row, const wchar_t* text, COLORREF inlineSwatch = CLR_INVALID) const;
	void Rule() const;
	void Footer();
	void PageNav(int pages);

	int footerPages = 1;
	bool hasFooter = false;
	bool pageNavDrawn = false;
};
