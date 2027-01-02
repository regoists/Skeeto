#include "menu/pages/skeeto_overlay_hud_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "hud/ammo/skeeto_overlay_render.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/ui_ids/hud.generated.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "view/skeeto_xhair_runtime.h"

static const OverlayHudRootMenuItem kOverlayHudRootMenuItems[] = {
	{ OverlayHudRootAction::OpenAmmoArc, kMenuPageOverlayAmmo, UiId::OverlayHudAmmoEntry, L"[1] 弹药弧 【进入设置】",
		{ g_overlayHudSettings.ammo.enabled, g_overlayHudSettings.ammo.scale, g_overlayHudSettings.ammo.offsetX,
			g_overlayHudSettings.ammo.offsetY, kOverlayHudAmmoSize },
		kOverlayAmmoEditItems, OverlayHudEditItemCount(kOverlayAmmoEditItems) },
	{ OverlayHudRootAction::OpenReloadRing, kMenuPageOverlayReload, UiId::OverlayHudReloadEntry, L"[2] 换弹环 【进入设置】",
		{ g_overlayHudSettings.reload.enabled, g_overlayHudSettings.reload.size, g_overlayHudSettings.reload.offsetX,
			g_overlayHudSettings.reload.offsetY, kOverlayHudRingSize },
		kOverlayReloadEditItems, OverlayHudEditItemCount(kOverlayReloadEditItems) },
	{ OverlayHudRootAction::OpenFireGate, kMenuPageOverlayFireGate, UiId::OverlayHudFireEntry, L"[3] 换弹 / 开火后摇环 【进入设置】",
		{ g_overlayHudSettings.fire.enabled, g_overlayHudSettings.fire.size, g_overlayHudSettings.fire.offsetX,
			g_overlayHudSettings.fire.offsetY, kOverlayHudRingSize },
		kOverlayFireEditItems, OverlayHudEditItemCount(kOverlayFireEditItems) },
};

int OverlayHudRootMenuItemCount() {
	return static_cast<int>(sizeof(kOverlayHudRootMenuItems) / sizeof(kOverlayHudRootMenuItems[0]));
}

const OverlayHudRootMenuItem* OverlayHudRootMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kOverlayHudRootMenuItems, subpage, digit);
}

const OverlayHudRootMenuItem* OverlayHudRootMenuItemForPage(int page) {
	for (const auto& item : kOverlayHudRootMenuItems)
		if (item.targetPage == page) return &item;
	return nullptr;
}

bool OverlayHudEditPage(int page) {
	return OverlayHudRootMenuItemForPage(page) != nullptr;
}

int OverlayHudEditMenuItemCountForPage(int page) {
	const auto* item = OverlayHudRootMenuItemForPage(page);
	return item ? item->editCount : 0;
}

const OverlayHudEditMenuItem* OverlayHudEditMenuItemAt(const OverlayHudRootMenuItem& page, int subpage, int digit) {
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return subpage >= 0 && digit >= 1 && digit <= kMenuItemsPerPage && index < page.editCount ? &page.editItems[index] : nullptr;
}

bool OverlayHudHubMenuAdjust(int direction) {
	const auto* page = OverlayHudRootMenuItemForPage(g_menuPage);
	if (!page) return false;
	const auto* item = OverlayHudEditMenuItemAt(*page, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	auto& placement = page->placement;
	const auto& range = placement.range;
	switch (item->action) {
	case OverlayHudEditAction::AdjustSize:
		placement.size = ClampAdd(placement.size, direction * range.step, range.minimum, range.maximum);
		break;
	case OverlayHudEditAction::CycleColor: {
		const bool ammo = g_menuPage == kMenuPageOverlayAmmo;
		int& color = ammo ? g_overlayHudSettings.ammo.cursorColor : g_overlayHudSettings.reload.color;
		color = MenuCycleWrap(color, 0, kOverlayHudColorCount - 1, direction);
		break;
	}
	case OverlayHudEditAction::CycleAmmoSide:
		g_overlayHudSettings.ammo.side = MenuCycleWrap(g_overlayHudSettings.ammo.side, 0, kOverlayHudSideCount - 1, direction);
		g_overlayHudSettings.ammo.offsetX = g_overlayHudSettings.ammo.offsetY = 0;
		break;
	case OverlayHudEditAction::CycleFireSide:
		g_overlayHudSettings.fire.side = MenuCycleWrap(g_overlayHudSettings.fire.side, 0, kOverlayHudSideCount - 1, direction);
		break;
	default: return false;
	}
	SaveSettings();
	return true;
}

bool OverlayHudHubMenuKey(int digit) {
	if (g_menuPage != kMenuPageOverlayHud && !OverlayHudEditPage(g_menuPage)) return false;
	if (digit == 0) {
		MenuNavigate(OverlayHudEditPage(g_menuPage) ? kMenuPageOverlayHud : kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (g_menuPage == kMenuPageOverlayHud) {
		const OverlayHudRootMenuItem* item = OverlayHudRootMenuItemAt(g_menuSub, digit);
		if (!item) return false;
		MenuNavigate(item->targetPage);
	} else {
		const auto* editPage = OverlayHudRootMenuItemForPage(g_menuPage);
		if (!editPage) return false;
		const OverlayHudEditMenuItem* item = OverlayHudEditMenuItemAt(*editPage, g_menuSub, digit);
		if (!item) return false;
		const bool ammo = g_menuPage == kMenuPageOverlayAmmo;
		const bool reload = g_menuPage == kMenuPageOverlayReload;
		const auto& placement = editPage->placement;
		switch (item->action) {
		case OverlayHudEditAction::ToggleEnabled:
			placement.enabled = !placement.enabled;
			break;
		case OverlayHudEditAction::AdjustSize:
			return MenuSelectChoice(digit);
		case OverlayHudEditAction::Reset:
			if (ammo) g_overlayHudSettings.ammo.ResetPlacement();
			else if (reload) g_overlayHudSettings.reload.ResetPlacement();
			else g_overlayHudSettings.fire.ResetPlacement();
			break;
		case OverlayHudEditAction::CycleColor:
			return MenuSelectChoice(digit);
		case OverlayHudEditAction::ToggleReloadHideXhair:
			g_overlayHudSettings.reload.hideCrosshair = !g_overlayHudSettings.reload.hideCrosshair;
			if (!g_overlayHudSettings.reload.hideCrosshair) ReloadOverlayRefreshXhairSuppress();
			break;
		case OverlayHudEditAction::ToggleAmmoText:
			g_overlayHudSettings.ammo.showText = !g_overlayHudSettings.ammo.showText;
			break;
		case OverlayHudEditAction::CycleAmmoSide:
			return MenuSelectChoice(digit);
		case OverlayHudEditAction::CycleFireSide:
			return MenuSelectChoice(digit);
		case OverlayHudEditAction::ToggleFireReload:
			g_overlayHudSettings.fire.showReload = !g_overlayHudSettings.fire.showReload;
			break;
		case OverlayHudEditAction::ToggleFireRecovery:
			g_overlayHudSettings.fire.showFire = !g_overlayHudSettings.fire.showFire;
			break;
		default:
			return false;
		}
		SaveSettings();
	}
	EngClientCmd("play buttons/button14");
	return true;
}

void OverlayHudHubMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageOverlayHud && !OverlayHudEditPage(g_menuPage)) return;
	wchar_t buf[192]{};

	const auto* editPage = OverlayHudRootMenuItemForPage(g_menuPage);
	const bool ammo = g_menuPage == kMenuPageOverlayAmmo;
	const bool reload = g_menuPage == kMenuPageOverlayReload;
	const bool fire = g_menuPage == kMenuPageOverlayFireGate;
	const wchar_t* name = ammo     ? UiText(UiId::OverlayHudAmmoTarget, L"弹药弧")
	                      : reload ? UiText(UiId::OverlayHudReloadTarget, L"换弹环")
	                      : fire   ? UiText(UiId::OverlayHudFireTarget, L"换弹 / 开火后摇环")
	                               : L"";
	swprintf_s(buf, 192, UiText(UiId::OverlayHudPageTitle, L"叠加层 HUD %s  v%s"), name, SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::OverlayHudHint, L"独立透明窗口绘制，与游戏内 HUD 模块的开关、大小和位置分别设置。"),
	    MenuHintGap());
	if (!editPage) {
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const OverlayHudRootMenuItem* item = OverlayHudRootMenuItemAt(g_menuSub, digit);
			if (!item) break;
			wcsncpy_s(buf, _countof(buf), UiText(item->labelId, item->label), _TRUNCATE);
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, ui.cText, buf);
			y += lh;
		}
	} else {
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const OverlayHudEditMenuItem* item = OverlayHudEditMenuItemAt(*editPage, g_menuSub, digit);
			if (!item) break;
			switch (item->action) {
			case OverlayHudEditAction::ToggleEnabled: {
				const bool enabled = editPage->placement.enabled;
				swprintf_s(buf, 192, UiText(UiId::OverlayHudEnabled, L"[1] 启用 %s"), MenuOnOff(enabled));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(enabled), buf);
				y += lh;
				break;
			}
			case OverlayHudEditAction::AdjustSize: {
				const int size = editPage->placement.size;
				swprintf_s(buf, 192, UiText(UiId::OverlayHudPageSize, L"[2] 大小：%d%s（-/+ 调节）"), size,
				    ammo ? L"%" : L"px");
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
				y += lh;
				break;
			}
			case OverlayHudEditAction::Reset:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::OverlayHudPageReset, L"[3] 重置位置与大小"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, ui.cText, buf);
				y += lh;
				break;
			case OverlayHudEditAction::CycleColor: {
				const int color = ammo ? g_overlayHudSettings.ammo.cursorColor : g_overlayHudSettings.reload.color;
				const wchar_t* names[] = {UiText(UiId::OverlayColorWhite, L"白色"),
				    UiText(UiId::OverlayColorCyan, L"青色"), UiText(UiId::OverlayColorGold, L"金色"),
				    UiText(UiId::OverlayColorGreen, L"绿色"), UiText(UiId::OverlayColorPurple, L"紫色"),
				    UiText(UiId::OverlayColorCoral, L"珊瑚红")};
				static_assert(_countof(names) == kOverlayHudColorCount);
				swprintf_s(buf, 192,
				    ammo ? UiText(UiId::OverlayCursorColor, L"[4] 余量光标颜色：%s")
				         : UiText(UiId::OverlayProgressColor, L"[4] 换弹进度颜色：%s"),
				    names[color]);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuPreviewLabel(buf, _countof(buf), digit, OverlayHudColor(color)), buf);
				y += lh;

				break;
			}
			case OverlayHudEditAction::ToggleReloadHideXhair:
				swprintf_s(buf, 192, UiText(UiId::OverlayReloadHideXhair, L"[5] 显示时隐藏 Skeeto 准星 %s"),
				    MenuOnOff(g_overlayHudSettings.reload.hideCrosshair));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(g_overlayHudSettings.reload.hideCrosshair), buf);
				y += lh;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::OverlayReloadHideHint,
				        L"开启此选项后，换弹环显示期间暂时隐藏全部 Skeeto 准星，结束后恢复。"),
				    MenuHintGap());
				break;
			case OverlayHudEditAction::ToggleAmmoText:
				swprintf_s(buf, 192, UiText(UiId::OverlayAmmoText, L"[5] 显示弹药数量文字 %s"),
				    MenuOnOff(g_overlayHudSettings.ammo.showText));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(g_overlayHudSettings.ammo.showText), buf);
				y += lh;
				break;
			case OverlayHudEditAction::CycleAmmoSide: {
				const wchar_t* side = g_overlayHudSettings.ammo.side == 1   ? UiText(UiId::Text_f4055f32, L"上")
				                      : g_overlayHudSettings.ammo.side == 2 ? UiText(UiId::Text_7ed414c4, L"左")
				                      : g_overlayHudSettings.ammo.side == 3 ? UiText(UiId::Text_631946f8, L"右")
				                                                            : UiText(UiId::Text_ed1e6e73, L"下");
				swprintf_s(buf, 192, UiText(UiId::OverlayAmmoSide, L"[6] 弧线方位：%s"), side);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
				y += lh;
				break;
			}
			case OverlayHudEditAction::CycleFireSide: {
				const wchar_t* side = g_overlayHudSettings.fire.side == 1   ? UiText(UiId::Text_f4055f32, L"上")
				                      : g_overlayHudSettings.fire.side == 2 ? UiText(UiId::Text_7ed414c4, L"左")
				                      : g_overlayHudSettings.fire.side == 3 ? UiText(UiId::Text_631946f8, L"右")
				                                                            : UiText(UiId::Text_ed1e6e73, L"下");
				swprintf_s(buf, 192, UiText(UiId::OverlayHudSide, L"[4] 弧线方位：%s"), side);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
				y += lh;
				break;
			}
			case OverlayHudEditAction::ToggleFireReload:
				swprintf_s(buf, 192, UiText(UiId::FireGateReloadToggle, L"[5] 换弹进度 %s"),
				    MenuOnOff(g_overlayHudSettings.fire.showReload));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(g_overlayHudSettings.fire.showReload), buf);
				y += lh;
				break;
			case OverlayHudEditAction::ToggleFireRecovery:
				swprintf_s(buf, 192, UiText(UiId::FireGateFireToggle, L"[6] 开火后摇 %s"),
				    MenuOnOff(g_overlayHudSettings.fire.showFire));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(g_overlayHudSettings.fire.showFire), buf);
				y += lh;
				break;
			default:
				buf[0] = L'\0';
				break;
			}
		}
		if (fire) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::OverlayHudFireHint, L"外弧显示换弹进度，内弧显示距离下次开火的剩余时间。"),
			    MenuHintGap());
		}
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::OverlayHudControls, L"方向键按全局 HUD 步长移动，按住 Shift 移动 32 像素；-/+ 调整大小。"),
		    MenuHintGap());
		y = SurfWrapDesign(y, RGB(255, 220, 80),
		    UiText(UiId::OverlayHudPagePreview, L"本页始终预览当前 HUD；关闭菜单后由本项开关控制。"),
		    MenuHintGap());
	}
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	ui.Footer();
}
