#include "shared/skeeto_runtime.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "ui_main/skeeto_mainui_preferences.h"
#include "ui_main/skeeto_ui_main_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "ui_main/skeeto_mainui_editor_host.h"
#include "ui_main/skeeto_mainui_layout.h"
#include "ui_main/skeeto_mainui_home_paint.h"
#include "skeeto_version.generated.h"
#include "ui_main/skeeto_mainui_paint.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"

bool MainUiSetupMenuKey(int digit) {
	if (g_menuPage != kMenuPageMainMenuUi) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageGameUi);
		return true;
	}
	const auto* item = MenuRowAt(kMainUiSetupItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case MainUiSetupAction::ToggleEnabled:
		MainUiSetEnabled(!g_optMainMenuUi);
		break;
	case MainUiSetupAction::Theme:
	case MainUiSetupAction::Accent:
		return MenuSelectChoice(digit);
	case MainUiSetupAction::ToggleMotion:
		MainUiToggleMotion();
		break;
	case MainUiSetupAction::ShowHome:
		if (g_mainUiMenuContext.load(std::memory_order_acquire)) {
			RuntimeEvent("MainUI","menu=home");
			MainUiShowHome();
			MenuForceClose();
		}
		break;
	case MainUiSetupAction::UseNative:
		if (g_mainUiMenuContext.load(std::memory_order_acquire)) {
			RuntimeEvent("MainUI","menu=native");
			MainUiUseNative();
			MenuForceClose();
		}
		break;
	case MainUiSetupAction::ToggleFixedShortcuts:
		MainUiToggleFixedShortcuts();
		break;
	}
	return true;
}

bool MainUiSetupMenuAdjust(int dir) {
	const auto* item = MenuRowAt(kMainUiSetupItems, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	switch (item->action) {
	case MainUiSetupAction::Theme:
		MainUiSelectTheme(MenuCycleWrap(MainUiTheme(), 0, kMainUiThemeCount - 1, dir));
		return true;
	case MainUiSetupAction::Accent:
		MainUiSelectAccent(MenuCycleWrap(g_mainUiAccent, 0, kMainUiAccentCount - 1, dir));
		return true;
	default:
		return false;
	}
}

void MainUiSetupMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageMainMenuUi) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::MainUiSetupTitle, L"自定义主菜单 UI  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	for (int i = 0; i < MainUiSetupItemCount(); ++i) {
		const MainUiSetupItem& item = kMainUiSetupItems[i];
		wchar_t text[192]{};
		MenuRowStyle color = ui.cText;
		switch (item.action) {
		case MainUiSetupAction::ToggleEnabled:
			swprintf_s(text, _countof(text), UiText(item.labelId, item.fallback), MenuOnOff(g_optMainMenuUi));
			color = MenuToggleStyle(g_optMainMenuUi);
			break;
		case MainUiSetupAction::Theme:
			swprintf_s(text, _countof(text), UiText(item.labelId, item.fallback), MainUiThemeLabel(MainUiTheme()));
			color = MenuChoiceLabel(text, _countof(text), i + 1, ui.cAdjust);
			break;
		case MainUiSetupAction::ToggleMotion:
			swprintf_s(text, _countof(text), UiText(item.labelId, item.fallback), MenuOnOff(MainUiMotionEnabled()));
			color = MenuToggleStyle(MainUiMotionEnabled());
			break;
		case MainUiSetupAction::Accent:
			swprintf_s(text, _countof(text), UiText(item.labelId, item.fallback), g_mainUiAccent + 1);
			color = MenuChoiceLabel(text, _countof(text), i + 1, ui.cAdjust);
			break;
		case MainUiSetupAction::ShowHome:
		case MainUiSetupAction::UseNative:
			wcsncpy_s(text, _countof(text), UiText(item.labelId, item.fallback), _TRUNCATE);
			break;
		case MainUiSetupAction::ToggleFixedShortcuts:
			swprintf_s(text, _countof(text), UiText(item.labelId, item.fallback),
			    MenuOnOff(g_mainUiShortcuts.fixed));
			color = MenuToggleStyle(g_mainUiShortcuts.fixed);
			break;
		default:
			text[0] = L'\0';
			break;
		}
		MenuRenumberItem(text, _countof(text), i + 1);
		ui.Line(52 + i * 30, color, text);
	}
	const int hintY = 92 + 30 * MainUiSetupItemCount();
	ui.Line(hintY, ui.cHint,
	    UiText(UiId::MainUiSetupHint,
	        L"鼠标点击、方向键 / Tab 与 Enter；主菜单设置中可绑定或解绑快捷键。快速创建大厅使用原生战役选图。"));
	ui.Line(hintY + 40, ui.cHint,
	    UiText(UiId::MainUiOverlayHint,
	        L"原生弹窗与控制台优先。Shift+Tab 暂停自绘，关闭 Steam 界面后用自定义快捷键或 skeeto_mainmenu home 返回。"));
	ui.Footer();
}
