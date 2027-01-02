#include "menu/pages/skeeto_cf_feedback_menu.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_engine_commands.h"

#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

static_assert([] {
	for (const auto& item : kCfFeedbackMenuItems)
		if ((item.action == CfFeedbackMenuAction::Layout) != (item.field != nullptr)) return false;
	return true;
}(), "CF layout rows must bind exactly one setting");

static bool CfFeedbackAdjustable(CfFeedbackMenuAction action) {
	return action == CfFeedbackMenuAction::Scope || action == CfFeedbackMenuAction::Layout;
}

bool CfFeedbackMenuKey(int digit) {
	if (g_menuPage != kMenuPageCfFeedback) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageHitFeedback);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const CfFeedbackMenuItem* item = MenuRowAt(kCfFeedbackMenuItems, g_menuSub, digit);
	if (!item) return true;
	if (CfFeedbackAdjustable(item->action))
		return MenuSelectChoice(digit);
	switch (item->action) {
	case CfFeedbackMenuAction::Enabled: {
		static int lastMode = 1;
		if (g_cfFeedbackMode) {
			lastMode = g_cfFeedbackMode;
			CfFeedbackSetMode(0);
		} else {
			CfFeedbackSetMode(lastMode);
		}
		break;
	}
	case CfFeedbackMenuAction::Mode:
		if (!g_cfFeedbackMode) return true;
		CfFeedbackSetMode(g_cfFeedbackMode == 1 ? 2 : 1);
		break;
	case CfFeedbackMenuAction::Defense:
		g_cfDefense = !g_cfDefense;
		break;
	case CfFeedbackMenuAction::Preview:
		CfFeedbackPreview();
		return true;
	case CfFeedbackMenuAction::Reset:
		CfFeedbackResetLayout();
		break;
	default:
		break;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool CfFeedbackMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageCfFeedback) return false;
	const int digit = MenuChoiceDigit();
	if (digit <= 0) return true;
	const CfFeedbackMenuItem* item = MenuRowAt(kCfFeedbackMenuItems, g_menuSub, digit);
	if (!item || !CfFeedbackAdjustable(item->action)) return true;
	if (item->action == CfFeedbackMenuAction::Scope) {
		g_cfFeedbackScope = MenuCycleWrap(g_cfFeedbackScope, 0, 2, dir);
	} else {
		CfFeedbackAdjustLayout(item->field, dir);
	}
	SaveSettings();
	return true;
}

void CfFeedbackMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageCfFeedback) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::CfHudTitle, L"CF 生化/挑战击杀反馈  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kCfFeedbackMenuItems, g_menuSub); i < MenuRowEnd(kCfFeedbackMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		const CfFeedbackMenuItem& item = kCfFeedbackMenuItems[i];
		MenuRowStyle rowColor = ui.cText;
		buf[0] = L'\0';
		switch (item.action) {
		case CfFeedbackMenuAction::Enabled:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_cfFeedbackMode != 0));
			rowColor = MenuToggleStyle(g_cfFeedbackMode != 0);
			break;
		case CfFeedbackMenuAction::Mode: {
			if (!g_cfFeedbackMode) rowColor = ui.cMuted;
			const wchar_t* names[] = {UiText(UiId::CfHudArena, L"关闭"), UiText(UiId::CfHudBio, L"生化"),
			    UiText(UiId::CfHudChallenge, L"挑战")};
			swprintf_s(buf, 192, UiText(item.id, item.text), names[g_cfFeedbackMode]);
			break;
		}
		case CfFeedbackMenuAction::Scope: {
			const wchar_t* names[] = {UiText(UiId::CfHudAll, L"普通和特感"),
			    UiText(UiId::CfHudCommon, L"仅普通感染者"), UiText(UiId::CfHudSpecial, L"仅特殊感染者")};
			swprintf_s(buf, 192, UiText(item.id, item.text), names[g_cfFeedbackScope]);
			break;
		}
		case CfFeedbackMenuAction::Defense:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_cfDefense));
			rowColor = MenuToggleStyle(g_cfDefense);
			break;
		case CfFeedbackMenuAction::Preview:
		case CfFeedbackMenuAction::Reset:
			wcsncpy_s(buf, 192, UiText(item.id, item.text), _TRUNCATE);
			break;
		case CfFeedbackMenuAction::Layout:
			swprintf_s(buf, 192, UiText(item.id, item.text), g_cfLayout.*item.field);
			break;
		}
		if (CfFeedbackAdjustable(item.action))
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 2;
	}
	ui.Footer();
	ui.PageNav(MenuRowPages(kCfFeedbackMenuItems));
}
