#pragma once
#include "menu/shell/skeeto_menu_row.h"
#include "nativeui/skeeto_nativeui_menu.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "shared/ui_ids/interface.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif

struct GameUiMenuItem { UiToken label; const wchar_t* chinese; int page; };
static constexpr GameUiMenuItem kGameUiMenuItems[] = {
	{UiId::GameUiMainEntry, L"[1] 自定义主菜单UI 【进入设置】", kMenuPageMainMenuUi},
	{UiId::GameUiEscEntry, L"[2] 自定义ESC菜单UI 【进入设置】", kMenuPageEscMenuUi},
	{UiId::GameUiChatEntry, L"[3] 自定义聊天框 【进入设置】", kMenuPageChatUi},
	{UiId::GameUiConsoleEntry, L"[4] 自定义控制台面板 【进入设置】", kMenuPageConsoleUi},
};

inline bool GameUiHubMenuKey(int digit) {
	if (g_menuPage != kMenuPageGameUi) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		return true;
	}
	if (const auto* item = MenuRowAt(kGameUiMenuItems, g_menuSub, digit)) {
		MenuNavigate(item->page);
		return true;
	}
	return false;
}

enum class ChatUiPositionMenuAction : unsigned char { ResetPosition };
struct ChatUiPositionMenuItem { ChatUiPositionMenuAction action; };
static constexpr ChatUiPositionMenuItem kChatUiPositionMenuItems[] = { {ChatUiPositionMenuAction::ResetPosition} };

// X is the sole entry to the chat position editor. Its parent follows the
// filtered chat rows even when a direct menu link has no navigation history.
inline constexpr int ChatPositionParentSubpage() {
	int index = 0;
	for (const auto& row : kNativeUiMenuItems) {
		if (!(row.targets & 1)) continue;
		if (row.field == sknativeui::X) return index / kMenuItemsPerPage;
		++index;
	}
	return -1;
}
static_assert(ChatPositionParentSubpage() >= 0);

inline bool NativeUiPagesMenuKey(int digit) {
	if (g_menuPage == kMenuPageChatUiPosition) {
		if (digit == 0) {
			MenuNavigate(kMenuPageChatUi, ChatPositionParentSubpage());
			return true;
		}
		const auto* item = MenuRowAt(kChatUiPositionMenuItems, 0, digit);
		if (!item) return false;
		switch (item->action) {
		case ChatUiPositionMenuAction::ResetPosition:
			NativeUiMenuResetPosition();
			break;
		}
		return true;
	}
	const int target = NativeUiMenuTarget(g_menuPage);
	if (target < 0) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageGameUi);
		return true;
	}
	if (digit >= 1 && digit <= kMenuItemsPerPage) {
		NativeUiMenuStep(target, g_menuSub * kMenuItemsPerPage + digit - 1, 1, true);
		return true;
	}
	return false;
}

template <class Line, class Rule, class Footer>
void GameUiHubMenuPaint(Line line, Rule rule, Footer footerNav, COLORREF cTitle, COLORREF cText) {
	if (g_menuPage != kMenuPageGameUi) return;
	line(10, cTitle, UiText(UiId::GameUiTitle, L"自定义游戏UI"));
	rule();
	for (int i = MenuRowBegin(kGameUiMenuItems, g_menuSub); i < MenuRowEnd(kGameUiMenuItems, g_menuSub); ++i) {
		const auto& item = kGameUiMenuItems[i];
		wchar_t row[192]{};
		wcsncpy_s(row, UiText(item.label, item.chinese), _TRUNCATE);
		MenuRenumberItem(row, _countof(row), MenuRowDigit(i));
		line(52 + (MenuRowDigit(i) - 1) * 30, cText, row);
	}
	footerNav();
}

template <class Line, class Rule, class Footer, class PageNav, class Col>
void NativeUiPagesMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, Col col, COLORREF cAdjust) {
	wchar_t buf[192]{};
	if (g_menuPage == kMenuPageChatUiPosition) {
		const auto c = NativeUiConfig(0);
		line(10, cTitle, UiText(UiId::NativeUiPositionTitle, L"聊天框位置"));
		rule();
		swprintf_s(buf, L"X %d%%   Y %d%%", c.v[sknativeui::X], c.v[sknativeui::Y]);
		line(52, cText, buf);
		line(92, cHint, UiText(UiId::NativeUiPositionHint, L"方向键移动，Shift 大步；移动后启用布局覆盖。蓝框为目标位置。"));
		for (int i = 0; i < (int)_countof(kChatUiPositionMenuItems); ++i) {
			switch (kChatUiPositionMenuItems[i].action) {
			case ChatUiPositionMenuAction::ResetPosition:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::NativeUiPositionReset, L"[1] 复位聊天框位置"), _TRUNCATE);
				break;
			default:
				continue;
			}
			MenuRenumberItem(buf, _countof(buf), i + 1);
			line(142, cText, buf);
		}
		int screenW = 0, screenH = 0;
		if (SurfGetScreenSize(&screenW, &screenH)) {
			const auto r = sknativeui::Bounds(c, screenW, screenH);
			SurfColor(153, 204, 255, 220);
			SurfOutline(r.x, r.y, r.x + r.w, r.y + r.h);
		}
		footerNav();
		return;
	}
	const int target = NativeUiMenuTarget(g_menuPage);
	if (target < 0) return;
	const auto c = NativeUiConfig(target);
	line(10, cTitle, target ? UiText(UiId::NativeUiConsoleTitle, L"自定义控制台面板")
		: UiText(UiId::NativeUiChatTitle, L"自定义聊天框"));
	rule();
	const int count = NativeUiMenuCount(target);
	for (int row = 0; row < kMenuItemsPerPage; ++row) {
		const int index = g_menuSub * kMenuItemsPerPage + row;
		const auto* item = NativeUiMenuItemAt(target, index);
		if (!item) break;
		wchar_t value[96]{}, text[240]{};
		NativeUiMenuValue(c, item->field, value);
		const bool toggle = item->field != sknativeui::Count && sknativeui::Toggle(item->field);
		swprintf_s(text, L"[%d] %s  %s", row + 1, UiText(item->label, item->chinese), value);
		MenuRowStyle color = cText;
		if (toggle) color = col(c.v[item->field] != 0);
		else if (item->field != sknativeui::Count && item->field != sknativeui::X)
			color = MenuChoiceLabel(text, _countof(text), row + 1, cAdjust);
		line(52 + row * 30, color, text);
	}
	line(338, cHint, UiText(UiId::NativeUiMenuHint, L"数字键选中数值、颜色或字体，- / + 调节。开关按数字键直接切换。"));
	line(371, cHint, target ? UiText(UiId::NativeUiConsoleRgbHint, L"精确 RGB：skeeto_console_ui color text 153 204 255（详见教程）")
		: UiText(UiId::NativeUiChatRgbHint, L"精确 RGB：skeeto_chat_ui color text 153 204 255（详见教程）"));
	line(404, cHint, NativeUiStatusText(target));
	pageNav(MenuPageCountForItems(count));
	footerNav();
}