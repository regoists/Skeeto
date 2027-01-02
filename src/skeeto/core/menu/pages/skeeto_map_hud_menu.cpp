#include "menu/pages/skeeto_map_hud_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/navigation.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_ammo_map_hud_settings.h"
#include "shared/skeeto_runtime.h"

bool MapProgressHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageMapProgressHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const PosScaleHudMenuItem* item = MenuRowAt(kMapProgressHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case PosScaleHudMenuAction::Toggle:
		MapHudApplyEdit(MapHudEdit::Toggle, 0);
		break;
	case PosScaleHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case PosScaleHudMenuAction::ResetPosition:
		MapHudApplyEdit(MapHudEdit::ResetPosition, 0);
		break;
	default:
		return false;
	}
	SaveSettings();
	Log("menu: maphud=%d align=%d ox=%d oy=%d font=%d",
		g_mapHud.enabled ? 1 : 0, g_mapHud.align, g_mapHud.x, g_mapHud.y, g_mapHud.font);
	EngClientCmd("play buttons/button14");
	return true;
}

bool MapProgressHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageMapProgressHud) return false;
	MapHudApplyEdit(MenuFontAdjustHeld() ? MapHudEdit::AdjustFont : MapHudEdit::AdjustScale, dir);
	SaveSettings();
	return true;
}

void MapProgressHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageMapProgressHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_720e5a20, L"关卡名 / 章节进度  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_902b3db1, L"只读当前地图名，不扫实体、不读任务文件"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kMapProgressHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kMapProgressHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kMapProgressHudMenuItems[i].action) {
		case PosScaleHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_1aa7c28f, L"[1] 显示关卡名 HUD %s"), MenuOnOff(g_mapHud.enabled));
			rowColor = MenuToggleStyle(g_mapHud.enabled);
			break;
		case PosScaleHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_mapHud.scale, g_mapHud.font);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case PosScaleHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kMapProgressHudMenuItems[i].action == PosScaleHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_e0b0fd6f, L"    官图：战役中文名 + 第几/共几关 + 地图代码"), MenuHintGap());
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_caf17fe4, L"    上方战役名，下方章节名；名称缺失时回退原显示"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}
