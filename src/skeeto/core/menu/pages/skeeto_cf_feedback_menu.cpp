#include "menu/pages/skeeto_cf_feedback_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_engine_commands.h"

#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"

bool CfFeedbackMenuKey(int digit) {
	if (g_menuPage != kMenuPageCfFeedback) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageHitFeedback);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const CfFeedbackMenuItem* item = CfFeedbackMenuItemAt(g_menuSub, digit);
	if (!item) return true;
	if (!CfFeedbackImmediateAction(item->action))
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
	const CfFeedbackMenuItem* item = CfFeedbackMenuItemAt(g_menuSub, digit);
	if (!item || CfFeedbackImmediateAction(item->action)) return true;
	if (item->action == CfFeedbackMenuAction::Scope) {
		g_cfFeedbackScope = MenuCycleWrap(g_cfFeedbackScope, 0, 2, dir);
	} else {
		int* v = CfFeedbackValuePtr(item->action);
		if (!v) return true;
		const bool pos = CfFeedbackIsPosition(item->action);
		*v = ClampAdd(*v, dir * (pos ? 1 : 5), pos ? 0 : 30, pos ? 100 : 250);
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
	const int begin = g_menuSub * kMenuItemsPerPage;
	const int end = (std::min)(begin + kMenuItemsPerPage, (int)_countof(kCfFeedbackMenuItems));
	for (int i = begin; i < end; ++i) {
		const int digit = i - begin + 1;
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
		default: {
			int* v = CfFeedbackValuePtr(item.action);
			swprintf_s(buf, 192, UiText(item.id, item.text), v ? *v : 0);
			break;
		}
		}
		if (!CfFeedbackImmediateAction(item.action))
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 2;
	}
	ui.Footer();
	ui.PageNav(MenuPageCountForItems((int)_countof(kCfFeedbackMenuItems)));
}
