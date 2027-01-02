#include "menu/shell/skeeto_menu_shell_pages.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/menu.generated.h"
#include "platform/skeeto_career.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "platform/skeeto_workshop.h"

#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "settings/skeeto_clientux_settings.h"

extern void MenuShellLanguagePublish();
extern bool g_needDefaultMenuBind;

void MenuShellRootAdjust(int dir) {
	// Reuse the normal navigation stack, including any search result under Home.
	if (dir > 0) MenuProcessKey('+');
}

bool MenuShellRootKey(int digit) {
	if (g_menuPage != kMenuPageRoot) return false;
	if (digit == '+') {
		MenuNavigate(kMenuPageSponsor);
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (digit == 0) {
		if (g_menuSub > 0) {
			MenuNavigate(g_menuPage);
			EngClientCmd("play buttons/button11");
			return true;
		}
		MenuToggle();
		return true;
	}
	const MenuRootItem* item = MenuRootItemAt(g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case MenuRootAction::OpenSearch:
		if (MenuDiscoveryRequest(true)) EngClientCmd("play buttons/button14"); return true;
	case MenuRootAction::OpenPage:
		MenuNavigate(item->targetPage);
		break;
	case MenuRootAction::OpenSoundMixer:
		MenuNavigate(item->targetPage);
		g_soundVolumeMenuSel = 0;
		g_soundVolumeAuxSel = -1;
		break;
	case MenuRootAction::OpenCareerArchive:
		MenuNavigate(item->targetPage);
		CareerArchiveRefresh();
		break;
	case MenuRootAction::OpenChangelog:
		SkeetoOpenRootDoc(u8"Skeeto_更新日志.txt",
			UiText(UiId::Text_57decb82, L"找不到 Skeeto 更新日志。\n请重新运行安装程序，或将 Skeeto_更新日志.txt 放到游戏根目录。"));
		break;
	}
	EngClientCmd("play buttons/button14");
	return true;
}

bool MenuShellStyleKey(int digit) {
	if (g_menuPage != kMenuPageMenuStyle) return false;
	if (digit == 0 && MenuPositionEditing()) {
		MenuSetPositionEditing(false);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const MenuStyleItem* item = MenuStyleItemAt(g_menuSub, digit);
	if (!item) return false;
	if (MenuPositionEditing() && item->action != MenuStyleAction::TogglePositionEdit) return true;
	switch (item->action) {
	case MenuStyleAction::TogglePositionEdit:
		MenuSetPositionEditing(!MenuPositionEditing());
		EngClientCmd("play buttons/button14");
		return true;
	case MenuStyleAction::ToggleForceBind:
		g_optForceMenuBind = !g_optForceMenuBind;
		g_needDefaultMenuBind = g_optForceMenuBind;
		g_menuDefaultBindDone = !g_optForceMenuBind;
		SaveSettings();
		Log("menu: forceMenuBind=%d", g_optForceMenuBind ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case MenuStyleAction::ToggleOutline:
		g_uiOutline = g_uiOutline ? 0 : 1;
		MenuShellInvalidateFont();
		SaveSettings();
		Log("menu: uiOutline=%d", g_uiOutline);
		EngClientCmd("play buttons/button14");
		return true;
	case MenuStyleAction::ToggleKbListSection:
		g_optKbListSection = !g_optKbListSection;
		SaveSettings();
		Log("menu: kbListSection=%d", g_optKbListSection ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		break;  // the other rows are -/+ choices
	}
	return MenuSelectChoice(digit);
}

bool MenuShellStyleAdjust(int dir) {
	if (g_menuPage != kMenuPageMenuStyle) return false;
	const auto* item = MenuStyleItemAt(g_menuSub, MenuChoiceDigit());
	if (!item) return true;
	switch (item->action) {
	case MenuStyleAction::CycleTheme:
		g_uiMenuTheme = MenuCycleWrap(g_uiMenuTheme, 0, skmenuart::lastTheme, dir);
		break;
	case MenuStyleAction::SetLanguage:
		g_uiLang = MenuCycleWrap(g_uiLang, 0, 2, dir);
		MenuShellLanguagePublish();
		break;
	case MenuStyleAction::CycleSize:
		g_uiSizePct = ClampAdd(g_uiSizePct, dir * 10, 50, 100);
		break;
	case MenuStyleAction::CycleAlignX:
		g_uiMenuPosX = -1;
		g_uiAlignX = MenuCycleWrap(g_uiAlignX, 0, 2, dir);
		break;
	case MenuStyleAction::CycleAlignY:
		g_uiMenuPosY = -1;
		g_uiAlignY = MenuCycleWrap(g_uiAlignY, 0, 2, dir);
		break;
	case MenuStyleAction::CycleBackgroundAlpha:
		g_uiBgAlpha = ClampAdd(g_uiBgAlpha, dir * 10, 30, 100);
		break;
	case MenuStyleAction::CycleBackground:
		g_uiBg = MenuCycleWrap(g_uiBg, 0, kUiBgCount - 1, dir);
		break;
	case MenuStyleAction::CycleTextColor:
		g_uiText = MenuCycleWrap(g_uiText, 0, kUiTextCount - 1, dir);
		break;
	case MenuStyleAction::CycleTitleColor:
		g_uiTitle = MenuCycleWrap(g_uiTitle, 0, kUiTitleCount - 1, dir);
		break;
	case MenuStyleAction::CycleFont:
		g_uiFont = ClampAdd(g_uiFont, dir * 2, 14, 28);
		MenuShellInvalidateFont();
		break;
	default:
		return true;
	}
	MenuShellClampStyle();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

int MenuShellRootSubForTargetPage(int targetPage) {
	for (int i = 0; i < MenuRootItemCount(); ++i) {
		if (kMenuRootItems[i].targetPage == targetPage)
			return i / kMenuRootItemsPerPage;
	}
	return -1;
}
