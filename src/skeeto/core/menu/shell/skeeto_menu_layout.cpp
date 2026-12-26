#include "menu/shell/skeeto_menu_layout.h"
#include <algorithm>
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "bus/helpers/skeeto_surf_helpers.h"

int MenuSx(int x) { return g_menuOx + (int)(x * g_menuScale + 0.5f); }
int MenuSy(int y) { return g_menuOy + (int)(y * g_menuScale + 0.5f); }

int MenuDesignLineH() {
	const float s = g_menuScale > 0.01f ? g_menuScale : 1.f;
	const int px = g_menuFontTall > 0 ? g_menuFontTall : g_uiFont;
	int h = (int)(px / s + 0.5f) + 4;
	if (h < 18) h = 18;
	if (h > 42) h = 42;
	return h;
}

int MenuHintGap() {
	return (g_uiFont >= 24) ? 4 : 8;
}

int MenuFooterReserve() {
	return MenuDesignLineH() + 24;
}

void MenuNoteBottom(int designY) {
	if (designY > g_menuContentBottom)
		g_menuContentBottom = designY;
}

int MenuFrameDesignW() {
	return g_menuFrameDesignW > 0 ? g_menuFrameDesignW : kMenuDesignW;
}

int MenuTextDesignW(const wchar_t* text) {
	if (!text || !text[0]) return 0;
	const float s = g_menuScale > 0.01f ? g_menuScale : 1.f;
	return (int)(SurfTextW(text) / s + 0.5f);
}

void MenuNoteTextDesign(int designX, const wchar_t* text) {
	if (!text || !text[0]) return;
	const int r = designX + MenuTextDesignW(text);
	if (r > g_menuContentRight)
		g_menuContentRight = r;
}

void MenuCommitWidthFromContent() {
	const int rightPad = g_uiOutline ? 26 : 22;
	int w = g_menuContentRight + rightPad;
	if (g_menuContentRight < 80)
		w = kMenuDesignW;
	if (w < kMenuDesignW)
		w = kMenuDesignW;
	int maxW = kMenuDesignW;
	if (g_menuClientCw > 40 && g_menuScale > 0.01f) {
		maxW = (int)((g_menuClientCw - 2 * kMenuMargin) / g_menuScale);
		if (maxW < kMenuDesignW)
			maxW = kMenuDesignW;
	}
	if (w > maxW)
		w = maxW;
	g_menuFrameDesignW = w;
}

void MenuPlacePanelXY() {
	if (g_menuClientCw < 80 || g_menuClientCh < 80) {
		g_menuOx = 10;
		g_menuOy = 10;
		return;
	}
	// A manual position is a fraction of the available travel. Keep that
	// fraction intact when a long page temporarily uses the whole screen.
	auto place = [](int span, int align, int position) {
		if (position >= 0) return MulDiv((std::max)(0, span), position, kMenuPositionUnit);
		return (std::max)(kMenuMargin, align == 0 ? kMenuMargin : align == 1 ? span / 2 : span - kMenuMargin);
	};
	g_menuOx = place(g_menuClientCw - g_menuW, g_uiAlignX, g_uiMenuPosX);
	g_menuOy = place(g_menuClientCh - g_menuH, g_uiAlignY, g_uiMenuPosY);
}

bool MenuMovePanelBy(int dx, int dy) {
	// Move from the last painted bounds (including any theme header).
	auto move = [](int& position, int origin, int delta, int span) {
		if (!delta || span <= 0) return false;
		const int target = std::clamp(origin + delta, 0, span);
		if (target == origin) return false;
		position = MulDiv(target, kMenuPositionUnit, span);
		return true;
	};
	const bool movedX = move(g_uiMenuPosX, g_menuOx, dx, g_menuClientCw - g_menuW);
	const bool movedY = move(g_uiMenuPosY, g_menuOy, dy, g_menuClientCh - g_menuH);
	if (movedX || movedY) MenuPlacePanelXY();
	return movedX || movedY;
}
