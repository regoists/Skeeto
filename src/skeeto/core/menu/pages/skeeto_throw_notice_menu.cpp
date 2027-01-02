#include "menu/pages/skeeto_throw_notice_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/world.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"

static bool ThrowNoticeHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageThrowNoticeHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ThrowNoticeHudMenuItem* item = MenuRowAt(kThrowNoticeHudMenuItems, g_menuSub, digit);
	if (!item || item->action != ThrowNoticeHudMenuAction::Toggle) return false;
	g_optThrowNoticeHud = !g_optThrowNoticeHud;
	if (!g_optThrowNoticeHud) {
		ThrowNoticeHudClear();
		ThrowNoticeHudResetProjectiles();
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool ThrowNoticeHudMenuKey(int digit) {
	return ThrowNoticeHudMenuKeyImpl(digit);
}

void ThrowNoticeHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageThrowNoticeHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_12441b4f, L"队友投掷物提示 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_46438e18,
	        L"仅在队友真正投掷燃烧瓶、胆汁瓶或土质炸弹后显示玩家名字和投掷物类型，持续约 5 秒。"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kThrowNoticeHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kThrowNoticeHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kThrowNoticeHudMenuItems[i].action) {
		case ThrowNoticeHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_ca41d479, L"[1] 显示队友投掷物提示 HUD %s"),
			    MenuOnOff(g_optThrowNoticeHud));
			rowColor = MenuToggleStyle(g_optThrowNoticeHud);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
	}
	y = SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::Text_a3a9da41, L"    依据实际投射物的投掷者网络数据；传递道具不触发。"), MenuHintGap());
	ui.Footer();
}
