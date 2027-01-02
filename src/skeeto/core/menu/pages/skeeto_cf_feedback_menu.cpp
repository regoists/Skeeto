#include "menu/pages/skeeto_cf_feedback_menu.h"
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
