#include "ui_esc/skeeto_ui_esc_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "ui_esc/skeeto_esc_type.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/system/skeeto_skt_cvar.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool EscUiSetupMenuKey(int digit) {
	if (g_menuPage != kMenuPageEscMenuUi) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageGameUi);
		return true;
	}
	const auto* item = MenuRowAt(kEscUiSetupItems, g_menuSub, digit);
	if (!item) return true;
	if (EscUiSetupChoice(item->action)) return MenuSelectChoice(digit);
	switch (item->action) {
	case EscUiSetupAction::Motion:
		EscUiToggleMotion();
		SaveSettings();
		break;
	case EscUiSetupAction::Remember:
		SktCvarToggleRemember();
		SaveSettings();
		break;
	case EscUiSetupAction::Clear:
		SktCvarClearPins();
		break;
	default:
		EscUiApplySetup(item->action, 0);
		break;
	}
	return true;
}
bool EscUiSetupMenuAdjust(int dir) {
	const auto* item = MenuRowAt(kEscUiSetupItems, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	if (item->action == EscUiSetupAction::Theme) {
		EscUiApplySetup(item->action, MenuCycleWrap(EscUiTheme(), 0, kEscUiThemeCount - 1, dir));
		SaveSettings();
		return true;
	}
	const auto layout = EscUiSetupAppearance();
	switch (item->action) {
	case EscUiSetupAction::Accent:
		EscUiApplySetup(item->action, MenuCycleWrap(layout.accent, 0, 6, dir));
		break;
	case EscUiSetupAction::Backdrop:
		EscUiApplySetup(item->action, ClampAdd(layout.backdrop, 5 * dir, 0, 100));
		break;
	case EscUiSetupAction::TitleFont:
		EscUiApplySetup(item->action, ClampAdd(layout.titlePx, 4 * dir, 24, 72));
		break;
	case EscUiSetupAction::BodyFont:
		EscUiApplySetup(item->action, ClampAdd(layout.bodyPx, 2 * dir, 18, 42));
		break;
	default:
		return false;
	}
	return true;
}

void EscUiSetupMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageEscMenuUi) return;

	ui.Line(10, ui.cTitle, UiText(UiId::EscUiSetupTitle, L"自定义 ESC 菜单 UI"));
	ui.Rule();
	const bool inGame =
	    g_paintInGame.load(std::memory_order_relaxed) && !g_paintLoading.load(std::memory_order_relaxed);
	const auto appearance = EscUiSetupAppearance();
	const int escPages = MenuRowPages(kEscUiSetupItems);
	int y = 52;
	for (int index = MenuRowBegin(kEscUiSetupItems, g_menuSub); index < MenuRowEnd(kEscUiSetupItems, g_menuSub);
	    ++index) {
		const int digit = MenuRowDigit(index);
		const auto& item = kEscUiSetupItems[index];
		wchar_t text[192]{};
		MenuRowStyle color = ui.cText;
		switch (item.action) {
		case EscUiSetupAction::Enabled:
			swprintf_s(text, UiText(item.label, item.chinese), MenuOnOff(EscUiEnabled()));
			color = MenuToggleStyle(EscUiEnabled());
			break;
		case EscUiSetupAction::Theme:
			swprintf_s(text, UiText(item.label, item.chinese), skesc::ThemeLabel(EscUiTheme()));
			break;
		case EscUiSetupAction::Motion:
			swprintf_s(text, UiText(item.label, item.chinese), MenuOnOff(EscUiMotionEnabled()));
			color = MenuToggleStyle(EscUiMotionEnabled());
			break;
		case EscUiSetupAction::Accent:
			swprintf_s(text, UiText(item.label, item.chinese), EscUiAccentLabel(appearance.accent));
			break;
		case EscUiSetupAction::Backdrop:
			swprintf_s(text, UiText(item.label, item.chinese), appearance.backdrop);
			break;
		case EscUiSetupAction::TitleFont:
			swprintf_s(text, UiText(item.label, item.chinese), appearance.titlePx);
			break;
		case EscUiSetupAction::BodyFont:
			swprintf_s(text, UiText(item.label, item.chinese), appearance.bodyPx);
			break;
		case EscUiSetupAction::Remember:
			swprintf_s(text, UiText(item.label, item.chinese), MenuOnOff(g_optSktCvarRemember));
			color = MenuToggleStyle(g_optSktCvarRemember);
			break;
		default:
			wcsncpy_s(text, UiText(item.label, item.chinese), _TRUNCATE);
			break;
		}
		const bool layout = item.action == EscUiSetupAction::Edit || item.action == EscUiSetupAction::Show ||
		                    item.action == EscUiSetupAction::Native;
		if (layout && (!inGame || (item.action != EscUiSetupAction::Native && !EscUiEnabled()))) color = ui.cMuted;
		MenuRenumberItem(text, _countof(text), digit);
		if (EscUiSetupChoice(item.action)) color = MenuChoiceLabel(text, _countof(text), digit, ui.cAdjust);
		ui.Line(y, color, text);
		y += 30;
		if (item.action == EscUiSetupAction::Remember)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::EscUiCvarRememberHint,
			        L"    会话滑块和 skt_cvar 退出游戏再进仍按上次的值钉回。进禁 MOD 服仍会暂停。预设是另外保存的命名快照。"),
			    MenuHintGap());
	}
	ui.Line(y + 8, ui.cHint,
	    UiText(UiId::EscUiSetupHint, L"游戏内按 ESC 打开；进入地图后可编辑布局。原生设置和确认窗口保留。"));
	ui.Line(y + 40, ui.cHint, EscUiStatusText());
	ui.PageNav(escPages);
	ui.Footer();
}
