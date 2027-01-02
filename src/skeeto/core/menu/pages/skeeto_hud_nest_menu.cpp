#include "menu/pages/skeeto_hud_nest_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/hud.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/satellite/skeeto_item_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"

bool ItemHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageItemHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const PosScaleHudMenuItem* item = MenuRowAt(kItemHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case PosScaleHudMenuAction::Toggle:
		ItemHudToggle();
		break;
	case PosScaleHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case PosScaleHudMenuAction::ResetPosition:
		ItemHudResetPos();
		break;
	default:
		return false;
	}
	SaveSettings();
	Log("menu: itemhud=%d scale=%d ox=%d oy=%d", g_itemHudSettings.enabled ? 1 : 0,
		g_itemHudSettings.scale, g_itemHudSettings.offsetX, g_itemHudSettings.offsetY);
	EngClientCmd("play buttons/button14");
	return true;
}

bool ItemHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageItemHud) return false;
	auto& scale = g_itemHudSettings.scale;
	scale = HudClampScale(ClampAdd(scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax));
	SaveSettings();
	return true;
}

void ItemHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageItemHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_9df75a0a, L"额外的药包投掷物 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_f4b82c72, L"竖排显示自己的3/4/5号槽位，方便摆到准星附近观察"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kItemHudMenuItems, g_menuSub); i < MenuRowEnd(kItemHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kItemHudMenuItems[i].action) {
		case PosScaleHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_e3f21fd6, L"[1] 显示道具 HUD %s"),
			    MenuOnOff(g_itemHudSettings.enabled));
			rowColor = MenuToggleStyle(g_itemHudSettings.enabled);
			break;
		case PosScaleHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_de54c72e, L"[2] 整体大小 【%d%%】  `-`/`=`"),
			    g_itemHudSettings.scale);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case PosScaleHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_6b2896d5, L"[3] 复位位置（准星右侧）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kItemHudMenuItems[i].action == PosScaleHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_0fdbe35f, L"    从上到下：投掷物、医疗包/电击器、止痛药/肾上腺素"),
			    MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}
