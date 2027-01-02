#pragma once

constexpr int kUiBgCount = 6;
constexpr int kUiTextCount = 5;
constexpr int kUiTitleCount = 5;
constexpr int kMenuPositionUnit = 1000000;
constexpr int kMenuMinSizePct = 50;
constexpr int kMenuMinAlphaPct = 30;
constexpr int kMenuMinFont = 14;
constexpr int kMenuMaxFont = 28;

enum class MenuStyleAction : unsigned char {
	SetLanguage,
	CycleSize,
	CycleAlignX,
	CycleAlignY,
	CycleBackgroundAlpha,
	CycleBackground,
	CycleTextColor,
	CycleTitleColor,
	CycleFont,
	ToggleForceBind,
	ToggleOutline,
	ToggleKbListSection,
	CycleTheme,
	TogglePositionEdit,
};

// Registration bounds loaded values. Layout owns live edits, movement and font invalidation.
// A negative position tracks the selected alignment on that axis.
struct MenuStyle {
	int sizePct = 100;
	int alignX = 0;
	int alignY = 1;
	int theme = 5; // RUSH
	int posX = -1;
	int posY = -1;
	int bgAlpha = 90;
	int background = 0;
	int text = 0;
	int title = 0;
	int font = 20;
	int outline = 1;
};

extern MenuStyle g_menuStyle;

bool MenuAdjustStyle(MenuStyleAction action, int dir);
void MenuToggleOutline();
