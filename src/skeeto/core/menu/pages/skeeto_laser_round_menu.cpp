#include "menu/pages/skeeto_laser_round_menu.h"
#include "shared/ui_ids/combat.generated.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "clientux/system/skeeto_laser_round.h"
#include "menu/shell/skeeto_menu_page.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"

bool LaserRoundNoticeMenuKey(int digit) {
	if (g_menuPage != kMenuPageLaserRoundNotice) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const LaserRoundNoticeMenuItem* item = MenuRowAt(kLaserRoundNoticeMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case LaserRoundNoticeMenuAction::Toggle:
		LaserRoundSetEnabled(!LaserRoundNoticeEnabled());
		break;
	case LaserRoundNoticeMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case LaserRoundNoticeMenuAction::ResetPosition:
		LaserRoundHudResetPos();
		break;
	default:
		return false;
	}
	ClampLaserRoundHud();
	SaveSettings();
	const auto hud = LaserRoundMenuState();
	Log("menu: laserRoundNotice=%d ox=%d oy=%d font=%d scale=%d",
		LaserRoundNoticeEnabled() ? 1 : 0, hud.offX, hud.offY, hud.font, hud.scale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool LaserRoundNoticeMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageLaserRoundNotice) return false;
	if (MenuFontAdjustHeld()) {
		LaserRoundSetHudFont(ClampAdd(LaserRoundMenuState().font, dir * kHudFontStep, kHudFontMin, kHudFontMax));
		ClampLaserRoundHud();
		SaveSettings();
	} else {
		const int scale = ClampAdd(LaserRoundMenuState().scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		LaserRoundSetHudScale(HudClampScale(scale));
		SaveSettings();
	}
	return true;
}

void LaserRoundNoticeMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageLaserRoundNotice) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::LaserRoundNoticeTitle, L"红点局提示  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::LaserRoundNoticePageHint,
		L"本章节首次确认可拾取激光瞄准器时提示 10 秒；允许延后，仅看客户端已同步的实体。"), MenuHintGap());
	for (int i = MenuRowBegin(kLaserRoundNoticeMenuItems, g_menuSub); i < MenuRowEnd(kLaserRoundNoticeMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		const auto& item = kLaserRoundNoticeMenuItems[i];
		switch (item.action) {
		case LaserRoundNoticeMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(LaserRoundNoticeEnabled()));
			rowColor = MenuToggleStyle(LaserRoundNoticeEnabled());
			break;
		case LaserRoundNoticeMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(item.id, item.text),
				LaserRoundMenuState().scale, LaserRoundMenuState().font);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case LaserRoundNoticeMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(item.id, item.text), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (item.action == LaserRoundNoticeMenuAction::ResetPosition) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::LaserRoundNoticePosHint,
				L"方向键挪位置，Shift 大步移动。"));
			y += lh + 4;
		}
	}
	ui.Footer();
}
