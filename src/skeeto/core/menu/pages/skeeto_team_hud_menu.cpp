#include "menu/pages/skeeto_team_hud_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/team.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/team/skeeto_team_hud_fonts.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"

static bool TeamHealthMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageTeamHealth) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const TeamHealthMenuItem* item = MenuRowAt(kTeamHealthMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case TeamHealthMenuAction::Toggle:
		g_optTeamHud = !g_optTeamHud;
		break;
	case TeamHealthMenuAction::CycleMoveTarget:
		if (!dir && g_teamHudShow != kTeamHudShowSelf) return MenuSelectChoice(digit);
		if (g_teamHudShow != kTeamHudShowSelf)
			g_teamHudSel = MenuCycleWrap(g_teamHudSel, 0, kTeamHudSelSelf, dir);
		break;
	case TeamHealthMenuAction::CycleStyle:
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudStyle = MenuCycleWrap(g_teamHudStyle, 0, kTeamHudStyleCount - 1, dir);
		break;
	case TeamHealthMenuAction::AdjustScale:
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudScale = ClampAdd(g_teamHudScale, dir * kTeamHudScaleStep, kTeamHudScaleMin, kTeamHudScaleMax);
		break;
	case TeamHealthMenuAction::AdjustFont:
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudFont = ClampAdd(g_teamHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		break;
	case TeamHealthMenuAction::ResetAllPositions:
		TeamHudResetPos();
		Log("menu: teamhud pos reset (incl self)");
		break;
	case TeamHealthMenuAction::CycleShow:
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudShow = MenuCycleWrap(g_teamHudShow, kTeamHudShowAll, kTeamHudShowSelf, dir);
		break;
	case TeamHealthMenuAction::CycleMaxOthers:
		if (g_teamHudShow == kTeamHudShowSelf)
			return true;
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudMaxOthers = ClampAdd(g_teamHudMaxOthers, dir, 1, kTeamHudCardMax);
		break;
	default:
		return true;
	}
	TeamHudNormalizeLayout();
	SaveSettings();
	Log("menu: teamhud=%d show=%d maxOthers=%d sel=%d style=%d scale=%d font=%d self=%d,%d",
		g_optTeamHud ? 1 : 0, g_teamHudShow, g_teamHudMaxOthers, g_teamHudSel, g_teamHudStyle, g_teamHudScale, g_teamHudFont,
		g_selfHudX, g_selfHudY);
	EngClientCmd("play buttons/button14");
	return true;
}

bool TeamHudMenuKey(int digit) {
	return TeamHealthMenuKeyImpl(digit, 0);
}

bool TeamHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageTeamHealth) return false;
	if (MenuChoiceDigit()) TeamHealthMenuKeyImpl(MenuChoiceDigit(), dir);
	return true;
}

void TeamHealthMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageTeamHealth) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_3bd8812d, L"队友血条  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_79610678, L"生还者血量、倒地、被控等；栏位按玩家槽（自己+最多8名队友），不跟角色模型走"),
	    MenuHintGap());
	y += 4;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kTeamHealthMenuItems, g_menuSub); i < MenuRowEnd(kTeamHealthMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kTeamHealthMenuItems[i].action) {
		case TeamHealthMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_4792beed, L"[1] 显示队友血条 %s"), MenuOnOff(g_optTeamHud));
			rowColor = MenuToggleStyle(g_optTeamHud);
			break;
		case TeamHealthMenuAction::CycleMoveTarget:
			if (g_teamHudSel == kTeamHudSelSelf) {
				swprintf_s(buf, 192, UiText(UiId::Text_668d8680, L"[2] 正在移动 【自己】"));
				rowColor = RGB(255, 220, 96);
			} else if (g_teamHudSel < kTeamHudSelSelf) {
				swprintf_s(buf, 192, UiText(UiId::Text_8b29df43, L"[2] 正在移动 【%s】"),
				    TeamHudPlayerSlotLabel(g_teamHudSel));
				rowColor = RGB(180, 220, 255);
			} else {
				buf[0] = L'\0';
				rowColor = ui.cMuted;
			}
			break;
		case TeamHealthMenuAction::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::Text_d6fc9a3e, L"[3] 样式 【%s】"), TeamHudStyleName(g_teamHudStyle));
			rowColor = RGB(180, 220, 255);
			break;
		case TeamHealthMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_179430d2, L"[4] 整体大小 【%d%%】"), g_teamHudScale);
			rowColor = ui.cAdjust;
			break;
		case TeamHealthMenuAction::AdjustFont:
			swprintf_s(buf, 192, UiText(UiId::Text_48cbefdc, L"[5] 字号 【%d】"), g_teamHudFont);
			rowColor = ui.cAdjust;
			break;
		case TeamHealthMenuAction::ResetAllPositions:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_7c8afdbd, L"[6] 复位全部位置"), _TRUNCATE);
			break;
		case TeamHealthMenuAction::CycleShow:
			swprintf_s(buf, 192, UiText(UiId::Text_a199ccdd, L"[7] 显示 【%s】"),
			    g_teamHudShow == kTeamHudShowSelf ? UiText(UiId::Text_7fccbe58, L"仅自己")
			                                      : UiText(UiId::Text_418069d1, L"全队"));
			rowColor = RGB(180, 220, 255);
			break;
		case TeamHealthMenuAction::CycleMaxOthers:
			if (g_teamHudShow == kTeamHudShowSelf)
				swprintf_s(buf, 192, UiText(UiId::Text_f306313f, L"[8] 队友血条最多 【--】"));
			else
				swprintf_s(buf, 192, UiText(UiId::Text_4ab6896a, L"[8] 队友血条最多 【%d】"), g_teamHudMaxOthers);
			rowColor = g_teamHudShow == kTeamHudShowSelf ? ui.cMuted : RGB(180, 220, 255);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		const auto action = kTeamHealthMenuItems[i].action;
		if (action == TeamHealthMenuAction::CycleShow || action == TeamHealthMenuAction::CycleStyle ||
		    action == TeamHealthMenuAction::AdjustScale || action == TeamHealthMenuAction::AdjustFont ||
		    (g_teamHudShow != kTeamHudShowSelf && (action == TeamHealthMenuAction::CycleMoveTarget ||
		                                              action == TeamHealthMenuAction::CycleMaxOthers)))
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		ui.Line(y, rowColor, buf);
		y += lh;
		switch (kTeamHealthMenuItems[i].action) {
		case TeamHealthMenuAction::Toggle:
			y = SurfWrapDesign(y, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			y += 4;
			break;
		case TeamHealthMenuAction::CycleMoveTarget:
			if (g_teamHudSel == kTeamHudSelSelf) {
				y = SurfWrapDesign(y, ui.cMuted,
				    UiText(UiId::Text_fe21a36d, L"    自己的血条位置固定，不随本局角色变化"), MenuHintGap());
			} else if (g_teamHudSel < kTeamHudSelSelf) {
				const TeamHudSlot& sl = g_teamHudSlots[g_teamHudSel];
				if (sl.present && sl.name[0])
					swprintf_s(buf, 192, UiText(UiId::Text_42d1e19a, L"    局内：%s"), sl.name);
				else
					swprintf_s(buf, 192, UiText(UiId::Text_8d6518bf, L"    这一栏局内暂时没人，仍可先摆位置"));
				y = SurfWrapDesign(y, ui.cMuted, buf, MenuHintGap());
			}
			y = SurfWrapDesign(y, RGB(180, 220, 255),
			    UiText(UiId::Text_ce81b9c5, L"    方向键挪这一栏（按住连移，Shift 大步）"), MenuHintGap());
			break;
		case TeamHealthMenuAction::CycleStyle:
			y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_d7f71cb9, L"    经典 / 竞技条 / 极简 / 战术格"),
			    MenuHintGap());
			y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_d6e1ecb1, L"    大数字 / 角色色 / 切角框"),
			    MenuHintGap());
			break;
		case TeamHealthMenuAction::AdjustFont:
			y += 8;
			break;
		case TeamHealthMenuAction::CycleShow:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_12b846d8, L"    只改这页屏幕血条；头顶血条、被控提示不受影响"), MenuHintGap());
			break;
		case TeamHealthMenuAction::CycleMaxOthers:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_b1455e19, L"    不含自己；1~8，按玩家槽顺序截断多余队友"), MenuHintGap());
			break;
		default:
			break;
		}
	}
	ui.Footer();
}
