#include "menu/pages/skeeto_client_dmg_num_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/combat.generated.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "settings/skeeto_client_visual_settings.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"

static bool ClientDmgNumMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageClientDmgNum) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageWorldHud);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ClientDmgNumMenuItem* item = MenuRowAt(kClientDmgNumMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ClientDmgNumMenuAction::Toggle:
		ClientDmgNumToggle(DamageNumberKind::Infected);
		break;
	case ClientDmgNumMenuAction::CycleSize:
	case ClientDmgNumMenuAction::CycleMotion:
	case ClientDmgNumMenuAction::CycleCritThresh:
	case ClientDmgNumMenuAction::CycleCritThresh2:
		return MenuSelectChoice(digit);
	default:
		return false;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

static bool ClientDmgNumMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageClientDmgNum) return false;
	const auto* item = MenuRowAt(kClientDmgNumMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item) return true;
	if (item->action == ClientDmgNumMenuAction::CycleCritThresh) {
		g_optClientDmgCritThresh = (g_optClientDmgCritThresh + dir + kDmgCritThreshN) % kDmgCritThreshN;
		SaveSettings();
	} else if (item->action == ClientDmgNumMenuAction::CycleCritThresh2) {
		g_optClientDmgCritThresh2 = (g_optClientDmgCritThresh2 + dir + kDmgCritThresh2N) % kDmgCritThresh2N;
		SaveSettings();
	} else if (item->action == ClientDmgNumMenuAction::CycleSize) {
		if (ClientDmgNumCycleSize(dir)) SaveSettings();
	} else if (item->action == ClientDmgNumMenuAction::CycleMotion) {
		g_dmgNumMotion = static_cast<DmgNumMotion>(MenuCycleWrap(static_cast<int>(g_dmgNumMotion),
			0, static_cast<int>(DmgNumMotion::Count) - 1, dir));
		SaveSettings();
		EngClientCmd("play buttons/button14");
	}
	return true;
}

bool ClientDmgNumMenuKey(int digit) {
	return ClientDmgNumMenuKeyImpl(digit);
}

bool ClientDmgNumMenuAdjust(int dir) {
	return ClientDmgNumMenuAdjustImpl(dir);
}

void ClientDmgNumMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageClientDmgNum) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, L"%s  v%s", UiText(UiId::ClientDmgNumPageTitle, L"伤害数字"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::ClientDmgNumPageHint, L"在特感和 Boss 模型旁显示伤害"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kClientDmgNumMenuItems, g_menuSub); i < MenuRowEnd(kClientDmgNumMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kClientDmgNumMenuItems[i].action) {
		case ClientDmgNumMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::ClientDmgNumToggle, L"[1] 伤害数字 %s"),
			    MenuOnOff(g_optClientDmgNum));
			rowColor = MenuToggleStyle(g_optClientDmgNum);
			break;
		case ClientDmgNumMenuAction::CycleSize:
			swprintf_s(buf, 192, UiText(UiId::ClientDmgNumSize, L"[2] 数字大小：%d 像素（-/+ 调节）"),
			    ClientDmgNumFontPx());
			rowColor = ui.cAdjust;
			break;
		case ClientDmgNumMenuAction::CycleCritThresh: {
			const int thr = ClientDmgCritThreshValue();
			wchar_t thrBuf[32]{};
			const wchar_t* thrLabel;
			if (thr <= 0)
				thrLabel = UiText(UiId::DmgCritThreshOff, L"关");
			else {
				swprintf_s(thrBuf, 32, UiText(UiId::DmgCritThreshGe, L"≥%d"), thr);
				thrLabel = thrBuf;
			}
			swprintf_s(buf, 192, UiText(UiId::DmgCritThreshPageRow, L"[3] 暴击阈值1 %s"), thrLabel);
			break;
		}
		case ClientDmgNumMenuAction::CycleCritThresh2:
			swprintf_s(buf, 192, UiText(UiId::DmgCritThresh2PageRow, L"[4] 暴击阈值2 >%d"),
			    ClientDmgCritThresh2Value());
			break;
		case ClientDmgNumMenuAction::CycleMotion: {
			const wchar_t* labels[] = {
			    UiText(UiId::DmgMotionScatter, L"散开"),
			    UiText(UiId::DmgMotionRise, L"向上飘"),
			    UiText(UiId::DmgMotionDrift, L"斜向飘"),
			    UiText(UiId::DmgMotionStill, L"原位淡出"),
			};
			swprintf_s(buf, 192, UiText(UiId::DmgMotionRow, L"[5] 运动轨迹 %s（-/+ 调节）"),
			    labels[static_cast<int>(g_dmgNumMotion)]);
			rowColor = ui.cAdjust;
			break;
		}
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		const auto action = kClientDmgNumMenuItems[i].action;
		if (action == ClientDmgNumMenuAction::CycleCritThresh || action == ClientDmgNumMenuAction::CycleCritThresh2)
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		else if (action == ClientDmgNumMenuAction::CycleSize || action == ClientDmgNumMenuAction::CycleMotion)
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		switch (kClientDmgNumMenuItems[i].action) {
		case ClientDmgNumMenuAction::Toggle:
			y = SurfWrapDesign(y - 4, ui.cMuted,
			    UiText(UiId::ClientDmgNumToggleHint, L"    总开关。关闭暴击样式不影响伤害数字本身"), MenuHintGap());
			break;
		case ClientDmgNumMenuAction::CycleSize:
			y = SurfWrapDesign(y - 4, ui.cMuted, UiText(UiId::ClientDmgNumSizeHint, L"    暴击样式会按比例放大"),
			    MenuHintGap());
			break;
		case ClientDmgNumMenuAction::CycleCritThresh:
			y = SurfWrapDesign(y - 4, ui.cMuted,
			    UiText(UiId::DmgCritThreshDesc, L"    显示值达到阈值时用暴击样式，不是爆头判定"), MenuHintGap());
			break;
		case ClientDmgNumMenuAction::CycleCritThresh2:
			y = SurfWrapDesign(y - 4, ui.cMuted,
			    UiText(UiId::DmgCritThresh2Desc, L"    超过阈值2：140%大小、红色、数字后加 !!!"), MenuHintGap());
			break;
		default:
			break;
		}
	}
	y = SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::DmgCritThreshOrderHint, L"    第二档不低于第一档；第一档选关时，两档均关闭"), MenuHintGap());
	ui.Footer();
}
