#include "menu/pages/skeeto_fastload_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "clientux/loading/skeeto_fastload_game_pump.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/ui_ids/system.generated.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool FastLoadMenuAttachFailed() {
	if (!g_fastLoadSettings.enabled) return false;
	switch (FastLoadAttachStatus()) {
	case skload::Status::Unsupported:
	case skload::Status::Conflict:
	case skload::Status::PatchFailed:
		return true;
	default:
		return false;
	}
}

const wchar_t* FastLoadMenuStatusText() {
	switch (FastLoadDisplayStatus()) {
	case skload::Status::Ready: return UiText(UiId::FastLoadReady, L"已接入，详细统计见控制台");
	case skload::Status::Unsupported: return UiText(UiId::FastLoadUnsupported, L"游戏调用点不匹配，未接入");
	case skload::Status::Conflict: return UiText(UiId::FastLoadConflict, L"调用点被其他模块改动，已停用");
	case skload::Status::PatchFailed: return UiText(UiId::FastLoadFailed, L"调用点修改失败，已停用");
	default: return UiText(UiId::FastLoadOff, L"未启用");
	}
}

bool FastLoadMenuKey(int digit) {
	if (g_menuPage != kMenuPageFastLoad && g_menuPage != kMenuPageFastLoadExperiments) return false;
	if (digit == 0) {
		if (g_menuPage == kMenuPageFastLoadExperiments) {
			MenuNavigate(kMenuPageFastLoad);
		} else {
			MenuNavigate(kMenuPageRoot);
		}
		return true;
	}
	const auto* item = FastLoadMenuItemAt(g_menuSub, digit, g_menuPage);
	if (!item) return false;
	switch (item->action) {
	case FastLoadMenuAction::Toggle:
		*item->value = !*item->value;
		SaveSettings();
		break;
	case FastLoadMenuAction::Report:
		FastLoadRequestProbe(FastLoadProbeRequest::Report, false);
		break;
	case FastLoadMenuAction::Reset:
		FastLoadRequestProbe(FastLoadProbeRequest::Reset, false);
		break;
	case FastLoadMenuAction::OpenExperiments:
		MenuNavigate(kMenuPageFastLoadExperiments);
		break;
	default:
		return false;
	}
	EngClientCmd("play buttons/button14");
	return true;
}

void FastLoadMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageFastLoad && g_menuPage != kMenuPageFastLoadExperiments) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, L"%s (%d/%d)",
	    (g_menuPage == kMenuPageFastLoadExperiments ? UiText(UiId::FastLoadExperimentsTitle, L"加载实验性选项")
	                                                : UiText(UiId::FastLoadTitle, L"引擎资源加载提速")),
	    g_menuSub + 1, MenuPageSubCount(g_menuPage));
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const bool attachFailed = FastLoadMenuAttachFailed();
	if (attachFailed) {
		swprintf_s(buf, 192, UiText(UiId::FastLoadAttachFailed, L"接入失败，已打开的加载优化没有生效：%s"),
		    FastLoadMenuStatusText());
		y = SurfWrapDesign(y, RGB(255, 56, 56), buf, MenuHintGap());
	}
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const auto* row = FastLoadMenuItemAt(g_menuSub, digit, g_menuPage);
		if (!row) break;
		const auto& item = *row;
		if (item.action == FastLoadMenuAction::Toggle) {
			swprintf_s(buf, 192, UiText(item.label, item.chinese), MenuOnOff(*item.value));
			const bool transitionLive =
			    item.label == UiId::FastLoadLocalTransition && FastLoadLocalTransitionActive();
			const bool showFailed =
			    attachFailed && *item.value && item.label != UiId::FastLoadChatTime && !transitionLive;
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, showFailed ? RGB(255, 56, 56) : MenuToggleStyle(*item.value), buf);
		} else {
			wcsncpy_s(buf, _countof(buf), UiText(item.label, item.chinese), _TRUNCATE);
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, ui.cText, buf);
		}
		y += MenuDesignLineH();
		y = SurfWrapDesign(y, RGB(255, 220, 80), UiText(item.hint, item.chineseHint), MenuHintGap());
		if (item.label == UiId::FastLoadLocalTransition)
			y = SurfWrapDesign(y, RGB(255, 56, 56),
			    UiText(UiId::FastLoadLocalTransitionBug, L"此功能目前有bug，可能会造成出安全屋后异常触发加载。"),
			    MenuHintGap());
	}
	swprintf_s(buf, 192, UiText(UiId::FastLoadStatus, L"当前状态：%s"), FastLoadMenuStatusText());
	ui.Line(y, attachFailed ? RGB(255, 56, 56) : ui.cMuted, buf);
	ui.Footer();
	ui.PageNav(MenuPageSubCount(g_menuPage));
}
