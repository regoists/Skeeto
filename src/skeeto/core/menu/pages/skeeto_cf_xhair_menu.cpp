#include "menu/pages/skeeto_cf_xhair_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/ui_ids/crosshair.generated.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_page.h"
#include "view/skeeto_cf_xhair.h"
#include "view/skeeto_xhair_palette.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "shared/skeeto_runtime.h"

// Only switches and explicit actions run immediately.
static constexpr bool CfXhairImmediateAction(CfXhairMenuAction action) {
	return action == CfXhairMenuAction::Toggle
		|| action == CfXhairMenuAction::HitArt
		|| action == CfXhairMenuAction::Reset;
}
static const CfXhairMenuItem* CfXhairMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kCfXhairMenuItems, subpage, digit);
}

static CfXhairField CfXhairFieldForAction(CfXhairMenuAction action) {
	switch (action) {
	case CfXhairMenuAction::Color: return CfXhairField::Color;
	case CfXhairMenuAction::Size: return CfXhairField::Size;
	case CfXhairMenuAction::Gap: return CfXhairField::Gap;
	case CfXhairMenuAction::ShotgunGap: return CfXhairField::ShotgunGap;
	case CfXhairMenuAction::ShotgunRing: return CfXhairField::ShotgunRing;
	case CfXhairMenuAction::Length: return CfXhairField::Length;
	default: return CfXhairField::Thick;
	}
}

bool CfXhairMenuKey(int digit) {
	if (g_menuPage != kMenuPageCfCrosshair) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCrosshairHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const CfXhairMenuItem* item = CfXhairMenuItemAt(g_menuSub, digit);
	if (!item) return true;
	if (!CfXhairImmediateAction(item->action))
		return MenuSelectChoice(digit);
	switch (item->action) {
	case CfXhairMenuAction::Toggle: CfXhairToggle(); break;
	case CfXhairMenuAction::HitArt: CfXhairToggleArt(); break;
	case CfXhairMenuAction::Reset: CfXhairReset(); break;
	default: break;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool CfXhairMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageCfCrosshair) return false;
	const int digit = MenuChoiceDigit();
	if (digit <= 0) return true;
	const CfXhairMenuItem* item = CfXhairMenuItemAt(g_menuSub, digit);
	if (!item || CfXhairImmediateAction(item->action)) return true;
	if (item->action == CfXhairMenuAction::Style) CfXhairCycleStyle(dir);
	else if (item->action == CfXhairMenuAction::HitTime) CfXhairCycleHold(dir);
	else CfXhairAdjustField(CfXhairFieldForAction(item->action), dir < 0 ? -1 : 1);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

void CfXhairMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageCfCrosshair) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::CfXhairTitle, L"CF 动态准星  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kCfXhairMenuItems, g_menuSub); i < MenuRowEnd(kCfXhairMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		const CfXhairMenuItem& item = kCfXhairMenuItems[i];
		const XhairTune& tune = CfXhairTuneRef();
		MenuRowStyle rowColor = ui.cText;
		buf[0] = L'\0';
		switch (item.action) {
		case CfXhairMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(CfXhairEnabled()));
			rowColor = MenuToggleStyle(CfXhairEnabled());
			break;
		case CfXhairMenuAction::Style:
			swprintf_s(buf, 192, UiText(item.id, item.text), CfXhairStyleName(CfXhairStyle()));
			break;
		case CfXhairMenuAction::Color:
			swprintf_s(buf, 192, UiText(item.id, item.text), kXhairColorNames[tune.color]);
			rowColor = kXhairColorRgb[tune.color];
			break;
		case CfXhairMenuAction::Size:
			swprintf_s(buf, 192, UiText(item.id, item.text), tune.size);
			break;
		case CfXhairMenuAction::Gap:
			swprintf_s(buf, 192, UiText(item.id, item.text), tune.gap);
			break;
		case CfXhairMenuAction::ShotgunGap:
			swprintf_s(buf, 192, UiText(item.id, item.text), CfXhairShotgunGap());
			break;
		case CfXhairMenuAction::ShotgunRing:
			swprintf_s(buf, 192, UiText(item.id, item.text), CfXhairShotgunRing());
			break;
		case CfXhairMenuAction::Length:
			swprintf_s(buf, 192, UiText(item.id, item.text), tune.length);
			break;
		case CfXhairMenuAction::Thick:
			swprintf_s(buf, 192, UiText(item.id, item.text), tune.thick);
			break;
		case CfXhairMenuAction::HitArt:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(CfXhairArt()));
			rowColor = MenuToggleStyle(CfXhairArt());
			break;
		case CfXhairMenuAction::HitTime:
			swprintf_s(buf, 192, UiText(item.id, item.text), CfXhairHold());
			break;
		case CfXhairMenuAction::Reset:
		default:
			wcsncpy_s(buf, 192, UiText(item.id, item.text), _TRUNCATE);
			break;
		}
		if (!CfXhairImmediateAction(item.action))
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 2;
	}
	ui.PageNav(MenuPageCountForItems((int)_countof(kCfXhairMenuItems)));
	ui.Footer();
}
