#pragma once
#include "menu/shell/skeeto_menu_row.h"
#include <cwchar>
#include "menu/shell/skeeto_menu_pages.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/menu.generated.h"

// Shared menu list/paint helpers for feature-owned settings pages.
int MenuChoiceDigit();
bool MenuSelectChoice(int digit);

// Append the localized adjustment hint and active < marker. The shared renderer draws both in orange.
inline MenuRowStyle MenuAdjustLabel(wchar_t* text, size_t capacity, bool selected, COLORREF adjust) {
	const size_t start = wcslen(text);
	wcsncat_s(text, capacity, UiText(UiId::TextXhairAdjustMark, L"  - / + 调节"), _TRUNCATE);
	if (selected) wcsncat_s(text, capacity, L"  <", _TRUNCATE);
	return {adjust, MenuRowStyle::Adjust, selected, wcslen(text + start)};
}

inline MenuRowStyle MenuChoiceLabel(wchar_t* text, size_t capacity, int digit, COLORREF adjust) {
	return MenuAdjustLabel(text, capacity, digit == MenuChoiceDigit(), adjust);
}

// A preview swatch stays beside its own value, including when it matches a control color.
inline MenuRowStyle MenuPreviewLabel(wchar_t* text, size_t capacity, int digit, COLORREF preview) {
	auto row = MenuChoiceLabel(text, capacity, digit, preview);
	row.kind = MenuRowStyle::Preview;
	return row;
}

// Scale/font rows already describe their modifier shortcuts in both languages.
inline MenuRowStyle MenuShortcutMark(wchar_t* text, size_t capacity, bool selected, COLORREF adjust) {
	const bool marked = selected && wcsncat_s(text, capacity, L"  <", _TRUNCATE) == 0;
	return {adjust, MenuRowStyle::Shortcut, selected, marked ? 3u : 0u};
}

inline MenuRowStyle MenuShortcutLabel(wchar_t* text, size_t capacity, int digit, COLORREF adjust) {
	return MenuShortcutMark(text, capacity, digit == MenuChoiceDigit(), adjust);
}

inline void MenuRenumberItem(wchar_t* text, size_t capacity, int number) {
	if (!text || capacity < 8 || text[0] != L'[') return;
	wchar_t* close = wcschr(text, L']');
	if (!close || close == text + 1 || close - text > 4 || close[1] != L' ') return;
	wchar_t label[192]{};
	wcsncpy_s(label, _countof(label), close + 2, _TRUNCATE);
	swprintf_s(text, capacity, L"[%d] %s", number, label);
}

// One ordered row table drives paint, digits, paging and search. Visible digit = position in page.
constexpr int MenuRowPagesFor(int count) {
	return count > 0 ? (count + kMenuItemsPerPage - 1) / kMenuItemsPerPage : 1;
}
template <typename Item, size_t N>
constexpr int MenuRowPages(const Item (&)[N]) {
	return MenuRowPagesFor((int)N);
}
// Painters iterate [MenuRowBegin, MenuRowEnd); a subpage outside the table yields no rows.
template <typename Item, size_t N>
constexpr int MenuRowBegin(const Item (&)[N], int subpage) {
	return subpage * kMenuItemsPerPage;
}
template <typename Item, size_t N>
constexpr int MenuRowEnd(const Item (&)[N], int subpage) {
	return (subpage + 1) * kMenuItemsPerPage < (int)N ? (subpage + 1) * kMenuItemsPerPage : (int)N;
}
constexpr int MenuRowDigit(int index) {
	return index % kMenuItemsPerPage + 1;
}
template <typename Item, size_t N>
constexpr const Item* MenuRowAt(const Item (&items)[N], int subpage, int digit) {
	if (subpage < 0 || digit < 1 || digit > kMenuItemsPerPage) return nullptr;
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return index < (int)N ? &items[index] : nullptr;
}

inline const wchar_t* MenuOnOff(bool v) {
	return v ? UiText(UiId::Text_10ffed01, L"【开】") : UiText(UiId::Text_d50b7932, L"【关】");
}

inline bool MenuFontAdjustHeld() {
	return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0;
}


inline int MenuCycleWrap(int v, int lo, int hi, int dir = 1) {
	const int n = v + dir;
	if (n > hi) return lo;
	if (n < lo) return hi;
	return n;
}

template <size_t N>
int MenuCycleValue(const int (&values)[N], int current, int dir) {
	for (int i = 0; i < (int)N; ++i)
		if (values[i] == current) return values[(i + dir + (int)N) % (int)N];
	return values[0];
}
