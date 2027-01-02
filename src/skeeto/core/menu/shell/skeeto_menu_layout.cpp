#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_style.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/art/skeeto_menu_themes.h"
#include "shared/skeeto_bounded_step.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_game_window.h"

#include <algorithm>

// Design size (logical). Scale fit uses this reference; painted panel height is content-driven.
int g_menuW = kMenuDesignW;
int g_menuH = kMenuDesignH;
float g_menuScale = 1.f;
int g_menuFrameDesignH = kMenuDesignH; // this frame's panel height in design units
static int g_menuFrameDesignW = kMenuDesignW; // this frame's panel width in design units
int g_menuClientCw = 0;
int g_menuClientCh = 0;
bool g_menuLayoutDry = false;
int g_menuContentBottom = 0;
static int g_menuContentRight = 0;

int g_menuOx = 10;
int g_menuOy = 10;
static int s_menuBodyY = 10;

int UiBgA() {
	return g_menuStyle.bgAlpha * 255 / 100;
}

void MenuShellInvalidateFont() {
	g_surfDefaultText = {};
}

void MenuToggleOutline() {
	g_menuStyle.outline = !g_menuStyle.outline;
	MenuShellInvalidateFont();
}

bool MenuAdjustStyle(MenuStyleAction action, int dir) {
	auto& style = g_menuStyle;
	switch (action) {
	case MenuStyleAction::CycleTheme:
		style.theme = MenuCycleWrap(style.theme, 0, skmenuart::lastTheme, dir);
		break;
	case MenuStyleAction::CycleSize:
		style.sizePct = ClampAdd(style.sizePct, dir * 10, kMenuMinSizePct, 100);
		break;
	case MenuStyleAction::CycleAlignX:
		style.posX = -1;
		style.alignX = MenuCycleWrap(style.alignX, 0, 2, dir);
		break;
	case MenuStyleAction::CycleAlignY:
		style.posY = -1;
		style.alignY = MenuCycleWrap(style.alignY, 0, 2, dir);
		break;
	case MenuStyleAction::CycleBackgroundAlpha:
		style.bgAlpha = ClampAdd(style.bgAlpha, dir * 10, kMenuMinAlphaPct, 100);
		break;
	case MenuStyleAction::CycleBackground:
		style.background = MenuCycleWrap(style.background, 0, kUiBgCount - 1, dir);
		break;
	case MenuStyleAction::CycleTextColor:
		style.text = MenuCycleWrap(style.text, 0, kUiTextCount - 1, dir);
		break;
	case MenuStyleAction::CycleTitleColor:
		style.title = MenuCycleWrap(style.title, 0, kUiTitleCount - 1, dir);
		break;
	case MenuStyleAction::CycleFont:
		style.font = ClampAdd(style.font, dir * 2, kMenuMinFont, kMenuMaxFont);
		MenuShellInvalidateFont();
		break;
	default:
		return false;
	}
	return true;
}

static int MenuTrackingPx() {
	if (!g_menuStyle.outline) return 0;
	const int t = g_menuStyle.font;
	if (t >= 22) return 2;
	if (t >= 20) return 1;
	return 0;
}

void MenuShellEnsureFont(int tall) {
	if (tall < 12) tall = 12;
	// Menu scale is based on a 1080p reference. 2K/4K must be allowed to grow
	// the font together with the panel instead of stopping at the old 32px cap.
	if (tall > 64) tall = 64;
	const int flags = g_menuStyle.outline ? kFontFlagOutline : kFontFlagAntiAlias;
	static SurfOwnedHudFont menuFont;
	g_surfDefaultText.font = SurfAcquireOwnedHudFont(menuFont, tall, 700, flags);
	if (!g_surfDefaultText.font) return;
	g_surfDefaultText.tall = tall;
	g_surfDefaultText.flags = flags;
	g_surfDefaultText.trackPx = MenuTrackingPx();
}

// 多页菜单的翻页提示统一使用本字体和 RGB(255, 56, 56)，独占底部提示行。
// 新模块同时预留测量高度；不能仅在灰色操作说明里写“左右键翻页”。
// MenuPaintEngine 的 pageNav 可复用这一绘制约定。
unsigned long MenuOutlineTipFont() {
	static SurfOwnedHudFont tip;
	const auto font = tip.epoch == g_sktFontEpoch ? tip.handle :
		SurfAcquireOwnedHudFont(tip, 22, 800, kFontFlagAntiAlias | kFontFlagDropShadow | kFontFlagOutline);
	return font ? font : g_surfDefaultText.font;
}

static void PlaceScaledPanel(int minHeight) {
	g_menuW = int(MenuFrameDesignW() * g_menuScale + .5f);
	if (g_menuClientCw > 40) g_menuW = (std::min)(g_menuW, g_menuClientCw - 2 * kMenuMargin);
	g_menuW = (std::max)(g_menuW, 200);
	g_menuH = int(g_menuFrameDesignH * g_menuScale + .5f);
	if (g_menuClientCh > 40) g_menuH = (std::min)(g_menuH, g_menuClientCh - 2 * kMenuMargin);
	g_menuH = (std::max)(g_menuH, minHeight);
	MenuPlacePanelXY();
}

// Resolution-aware menu scale. 100% means the established 1080p size; higher
// resolutions grow proportionally, while the design fit remains a hard cap for
// small/windowed clients.
void MenuUpdateScale() {
	g_menuLayoutDry = false;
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
		MenuPlacePanelXY();
		return;
	}
	const float sx = (float)(cw - 2 * kMenuMargin) / (float)kMenuDesignW;
	const float sy = (float)(ch - 2 * kMenuMargin) / (float)kMenuDesignH;
	const float fit = (sx < sy) ? sx : sy;
	float s = (float)ch / 1080.f;
	if (s > fit) s = fit;
	if (s > 2.f) s = 2.f;
	if (s < 0.50f) s = 0.50f;
	s *= (float)g_menuStyle.sizePct / 100.f;
	if (s < 0.40f) s = 0.40f;
	g_menuScale = s;
	PlaceScaledPanel(160);
}

int MenuSx(int x) { return g_menuOx + (int)(x * g_menuScale + 0.5f); }
int MenuSy(int y) { return s_menuBodyY + (int)(y * g_menuScale + 0.5f); }

int MenuDesignLineH() {
	const float s = g_menuScale > 0.01f ? g_menuScale : 1.f;
	const int px = g_surfDefaultText.tall > 0 ? g_surfDefaultText.tall : g_menuStyle.font;
	int h = (int)(px / s + 0.5f) + 4;
	if (h < 18) h = 18;
	if (h > 42) h = 42;
	return h;
}

int MenuHintGap() {
	return (g_menuStyle.font >= 24) ? 4 : 8;
}

int MenuFooterReserve() {
	return MenuDesignLineH() + 24;
}

void MenuNoteBottom(int designY) {
	if (designY > g_menuContentBottom)
		g_menuContentBottom = designY;
}

static int ContentRightPad() {
	return g_menuStyle.outline ? 26 : 22;
}

void MenuNotePanelSize(int designW, int designH) {
	// Fixed artwork includes the panel's right padding. The footer still
	// participates in the same measurement as it does for regular pages.
	g_menuContentRight = (std::max)(g_menuContentRight, designW - ContentRightPad());
	MenuNoteBottom(designH);
}

int MenuFrameDesignW() {
	return g_menuFrameDesignW;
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

int SurfWrapDesign(int designY, COLORREF rgb, const wchar_t* text, int afterPad) {
	if (!text || !text[0]) return designY;
	if (g_menuStyle.font >= 24 && afterPad > 4) afterPad = 4;
	const int x0 = MenuSx(14);
	int maxW = MenuSx(MenuFrameDesignW() - ContentRightPad()) - x0;
	if (maxW < 80) maxW = 80;
	int indentN = 0;
	while (text[indentN] == L' ' && indentN < 8)
		++indentN;
	int y = MenuSy(designY);
	const int lineH = (g_surfDefaultText.tall > 0 ? g_surfDefaultText.tall : 18) + 4;
	const int track = MenuTrackingPx();
	int spaceW = SurfGlyphAdvance(g_surfDefaultText.font, L' ');
	if (spaceW < 1) spaceW = 8;
	const int indentW = indentN * spaceW;
	wchar_t line[256]{};
	int n = 0;
	int curW = 0;
	auto emit = [&]() {
		if (n <= 0) return;
		line[n] = 0;
		if (g_menuLayoutDry)
			MenuNoteTextDesign(14, line);
		else
			SurfText(x0, y, rgb, line);
		y += lineH;
		n = 0;
		curW = 0;
	};
	auto startCont = [&]() {
		n = 0;
		curW = 0;
		if (indentN <= 0) return;
		for (int i = 0; i < indentN && i < 250; ++i)
			line[n++] = L' ';
		curW = indentW;
	};
	for (const wchar_t* p = text; *p; ++p) {
		if (n >= 250) {
			emit();
			startCont();
		}
		const int glyph = SurfGlyphAdvance(g_surfDefaultText.font, *p);
		const int extra = (n > 0) ? track : 0;
		if (n > indentN && curW + extra + glyph > maxW) {
			emit();
			startCont();
		}
		const int extra2 = (n > 0) ? track : 0;
		line[n++] = *p;
		curW += extra2 + glyph;
	}
	emit();
	if (afterPad < 0) afterPad = 0;
	const int outY = (int)((y - s_menuBodyY) / (g_menuScale > 0.01f ? g_menuScale : 1.f) + 0.5f) + afterPad;
	MenuNoteBottom(outY);
	return outY;
}

// Both passes start with clean bounds. The first discovers a page width,
// the second uses that width for wrapping and may tighten it again.
static void BeginMeasureAtWidth(int width) {
	g_menuLayoutDry = true;
	g_menuFrameDesignW = width;
	g_menuContentRight = 0;
	g_menuContentBottom = 0;
}

static int MeasuredWidth() {
	const int width = (std::max)(kMenuDesignW, g_menuContentRight + ContentRightPad());
	if (g_menuClientCw <= 40 || g_menuScale <= .01f) return kMenuDesignW;
	const int available = int((g_menuClientCw - 2 * kMenuMargin) / g_menuScale);
	return (std::min)(width, (std::max)(kMenuDesignW, available));
}

void MenuBeginMeasurement() {
	// A failed themed frame may have reserved space before falling back.
	s_menuBodyY = g_menuOy;
	BeginMeasureAtWidth(kMenuDesignW);
}

void MenuReflowContent() {
	BeginMeasureAtWidth(MeasuredWidth());
}

void MenuCommitContentLayout() {
	g_menuFrameDesignW = MeasuredWidth();
	// Empty measurements keep the full reference height.
	const int height = g_menuContentBottom < 48 ? kMenuDesignH : g_menuContentBottom + MenuFooterReserve();
	const int available = g_menuClientCh > 40 && g_menuScale > .01f
		? int((g_menuClientCh - 2 * kMenuMargin) / g_menuScale) : kMenuDesignH;
	constexpr int minHeight = 220;
	g_menuFrameDesignH = std::clamp(height, minHeight, (std::max)(minHeight, available));
	PlaceScaledPanel(120);
	g_menuLayoutDry = false;
}

int MenuReserveHeader(int maxPixels) {
	// Grow only into spare vertical space. Never move the measured footer.
	const int spare = g_menuClientCh - 2 * kMenuMargin - g_menuH;
	const int inset = std::clamp(spare, 0, maxPixels);
	if (inset) {
		g_menuH += inset;
		MenuPlacePanelXY();
		s_menuBodyY = g_menuOy + inset;
	}
	return inset;
}

void MenuPlacePanelXY() {
	if (g_menuClientCw < 80 || g_menuClientCh < 80) {
		g_menuOx = 10;
		g_menuOy = 10;
		s_menuBodyY = g_menuOy;
		return;
	}
	// A manual position is a fraction of the available travel. Keep that
	// fraction intact when a long page temporarily uses the whole screen.
	auto place = [](int span, int align, int position) {
		if (position >= 0) return MulDiv((std::max)(0, span), position, kMenuPositionUnit);
		return (std::max)(kMenuMargin, align == 0 ? kMenuMargin : align == 1 ? span / 2 : span - kMenuMargin);
	};
	g_menuOx = place(g_menuClientCw - g_menuW, g_menuStyle.alignX, g_menuStyle.posX);
	g_menuOy = place(g_menuClientCh - g_menuH, g_menuStyle.alignY, g_menuStyle.posY);
	s_menuBodyY = g_menuOy;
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
	const bool movedX = move(g_menuStyle.posX, g_menuOx, dx, g_menuClientCw - g_menuW);
	const bool movedY = move(g_menuStyle.posY, g_menuOy, dy, g_menuClientCh - g_menuH);
	if (movedX || movedY) MenuPlacePanelXY();
	return movedX || movedY;
}
