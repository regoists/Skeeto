#pragma once
#include <Windows.h>
#include <cwchar>
#include "shared/skeeto_ui_text.h"

// Shared menu list/paint helpers for feature-owned settings pages.

inline void MenuRenumberItem(wchar_t* text, size_t capacity, int number) {
	if (!text || capacity < 8 || text[0] != L'[') return;
	wchar_t* close = wcschr(text, L']');
	if (!close || close == text + 1 || close - text > 4 || close[1] != L' ') return;
	wchar_t label[192]{};
	wcsncpy_s(label, _countof(label), close + 2, _TRUNCATE);
	swprintf_s(text, capacity, L"[%d] %s", number, label);
}

template <typename Item, size_t N>
constexpr int SinglePageMenuItemCount(const Item (&)[N]) {
	return (int)N;
}

template <typename Item, size_t N>
const Item* SinglePageMenuItemAt(const Item (&items)[N], int subpage, int digit) {
	return subpage == 0 && digit >= 1 && digit <= SinglePageMenuItemCount(items) ? &items[digit - 1] : nullptr;
}

inline const wchar_t* MenuOnOff(bool v) {
	return v ? UiText(UiId::Text_10ffed01, L"【开】") : UiText(UiId::Text_d50b7932, L"【关】");
}

inline COLORREF MenuToggleRgb(bool v) {
	return v ? RGB(50, 255, 50) : RGB(255, 50, 50);
}

inline bool MenuFontAdjustHeld() {
	return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0
		|| (GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0;
}

inline int MenuHudScaleCycle(int v, int lo, int hi, int step) {
	int n = v + step;
	if (n > hi) n = lo;
	return n;
}

inline int MenuCycleWrap(int v, int lo, int hi) {
	int n = v + 1;
	if (n > hi) n = lo;
	return n;
}

inline int MenuCycleStep(int v, int lo, int hi, int step) {
	int n = v + step;
	if (n > hi) n = lo;
	return n;
}