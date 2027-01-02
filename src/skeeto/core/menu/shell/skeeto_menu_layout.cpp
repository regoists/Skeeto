#include "menu/shell/skeeto_menu_layout.h"
#include <algorithm>
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "bus/skeeto_game_window.h"

// Design size (logical). Scale fit uses this reference; painted panel height is content-driven.
int g_menuW = kMenuDesignW;
int g_menuH = kMenuDesignH;
float g_menuScale = 1.f;
int g_menuFrameDesignH = kMenuDesignH; // this frame's panel height in design units
int g_menuFrameDesignW = kMenuDesignW; // this frame's panel width in design units
int g_menuClientCw = 0;
int g_menuClientCh = 0;
bool g_menuLayoutDry = false;
int g_menuContentBottom = 0;
int g_menuContentRight = 0;

int g_menuOx = 10;
int g_menuOy = 10;

unsigned long g_menuFont = 0;
int g_menuFontTall = 0;
int g_menuFontFlags = -1;

int UiBgA() {
	int a = g_uiBgAlpha * 255 / 100;
	if (a < 40) a = 40;
	if (a > 255) a = 255;
	return a;
}

void MenuShellInvalidateFont() {
	g_menuFont = 0;
	g_menuFontTall = 0;
	g_menuFontFlags = -1;
}

// Resolution-aware menu scale. 100% means the established 1080p size; higher
// resolutions grow proportionally, while the design fit remains a hard cap for
// small/windowed clients.
void MenuUpdateScale() {
	int cw = 0, ch = 0;
	const HWND game = ResolveGameWindow(GameWindowLookup::Refresh);
	RECT crc{};
	if (game && GetClientRect(game, &crc)) {
		cw = crc.right - crc.left;
		ch = crc.bottom - crc.top;
	}
	if (cw < 80 || ch < 80) {
		if (MenuEnsureSurf())
			SurfGetScreenSize(&cw, &ch);
	}
	g_menuClientCw = cw;
	g_menuClientCh = ch;
	if (cw < 80 || ch < 80) {
		g_menuScale = 1.f;
		g_menuW = MenuFrameDesignW();
		g_menuH = (int)(g_menuFrameDesignH * g_menuScale + 0.5f);
		if (g_menuH < 160) g_menuH = 160;
		g_menuOx = 10;
		g_menuOy = 10;
		return;
	}
	const float sx = (float)(cw - 2 * kMenuMargin) / (float)kMenuDesignW;
	const float sy = (float)(ch - 2 * kMenuMargin) / (float)kMenuDesignH;
	const float fit = (sx < sy) ? sx : sy;
	float s = (float)ch / 1080.f;
	if (s > fit) s = fit;
	if (s > 2.f) s = 2.f;
	if (s < 0.50f) s = 0.50f;
	s *= (float)g_uiSizePct / 100.f;
	if (s < 0.40f) s = 0.40f;
	g_menuScale = s;
	g_menuW = (int)(MenuFrameDesignW() * s + 0.5f);
	if (g_menuW > cw - 2 * kMenuMargin) g_menuW = cw - 2 * kMenuMargin;
	if (g_menuW < 200) g_menuW = 200;
	g_menuH = (int)(g_menuFrameDesignH * s + 0.5f);
	if (g_menuH > ch - 2 * kMenuMargin) g_menuH = ch - 2 * kMenuMargin;
	if (g_menuH < 160) g_menuH = 160;
	MenuPlacePanelXY();
}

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
