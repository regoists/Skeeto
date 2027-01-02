#include "menu/pages/skeeto_team_hud_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/team.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"

static const wchar_t* TeamHudStyleName(int s) {
	switch (s) {
	case 1: return UiText(UiId::Text_13974bf8, L"竞技条");
	case 2: return UiText(UiId::Text_d8cb2cee, L"极简");
	case 3: return UiText(UiId::Text_c487d4ab, L"战术格");
	case 4: return UiText(UiId::Text_be3acf81, L"大数字");
	case 5: return UiText(UiId::Text_c4522936, L"角色色");
	case 6: return UiText(UiId::Text_c9730865, L"切角框");
	default: return UiText(UiId::Text_045dc8f8, L"经典卡片");
	}
}

static bool TeamCardChoice(TeamCardEdit action) {
	switch (action) {
	case TeamCardEdit::CycleMoveTarget:
	case TeamCardEdit::CycleMaxOthers:
		return g_teamCards.show != kTeamHudShowSelf;
	case TeamCardEdit::Toggle:
	case TeamCardEdit::ResetAllPositions:
		return false;
	default:
		return true;
	}
}

static bool TeamHealthMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageTeamHealth) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const TeamHealthMenuItem* item = MenuRowAt(kTeamHealthMenuItems, g_menuSub, digit);
	if (!item) return false;
	if (item->action == TeamCardEdit::CycleMaxOthers && g_teamCards.show == kTeamHudShowSelf) return true;
	if (!dir && TeamCardChoice(item->action)) return MenuSelectChoice(digit);
	TeamCardApplyEdit(item->action, dir);
	if (item->action == TeamCardEdit::ResetAllPositions)
		Log("menu: teamhud pos reset (incl self)");
	SaveSettings();
	Log("menu: teamhud=%d show=%d maxOthers=%d sel=%d style=%d scale=%d font=%d self=%d,%d",
		g_teamCards.enabled ? 1 : 0, g_teamCards.show, g_teamCards.maxOthers, g_teamCards.selected,
		g_teamCards.style, g_teamCards.scale, g_teamCards.font, g_teamCards.selfX, g_teamCards.selfY);
	EngClientCmd("play buttons/button14");
	return true;
}

bool TeamHudMenuKey(int digit) {
	return TeamHealthMenuKeyImpl(digit, 0);
}

bool TeamHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageTeamHealth) return false;
	if (const int digit = MenuChoiceDigit()) TeamHealthMenuKeyImpl(digit, dir);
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
		case TeamCardEdit::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_4792beed, L"[1] 显示队友血条 %s"), MenuOnOff(g_teamCards.enabled));
			rowColor = MenuToggleStyle(g_teamCards.enabled);
			break;
		case TeamCardEdit::CycleMoveTarget:
			if (g_teamCards.selected == kTeamHudSelSelf) {
				swprintf_s(buf, 192, UiText(UiId::Text_668d8680, L"[2] 正在移动 【自己】"));
				rowColor = RGB(255, 220, 96);
			} else if (g_teamCards.selected < kTeamHudSelSelf) {
				swprintf_s(buf, 192, UiText(UiId::Text_8b29df43, L"[2] 正在移动 【%s】"),
				    TeamHudPlayerSlotLabel(g_teamCards.selected));
				rowColor = RGB(180, 220, 255);
			} else {
				buf[0] = L'\0';
				rowColor = ui.cMuted;
			}
			break;
		case TeamCardEdit::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::Text_d6fc9a3e, L"[3] 样式 【%s】"), TeamHudStyleName(g_teamCards.style));
			rowColor = RGB(180, 220, 255);
			break;
		case TeamCardEdit::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_179430d2, L"[4] 整体大小 【%d%%】"), g_teamCards.scale);
			rowColor = ui.cAdjust;
			break;
		case TeamCardEdit::AdjustFont:
			swprintf_s(buf, 192, UiText(UiId::Text_48cbefdc, L"[5] 字号 【%d】"), g_teamCards.font);
			rowColor = ui.cAdjust;
			break;
		case TeamCardEdit::ResetAllPositions:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_7c8afdbd, L"[6] 复位全部位置"), _TRUNCATE);
			break;
		case TeamCardEdit::CycleShow:
			swprintf_s(buf, 192, UiText(UiId::Text_a199ccdd, L"[7] 显示 【%s】"),
			    g_teamCards.show == kTeamHudShowSelf ? UiText(UiId::Text_7fccbe58, L"仅自己")
			                                      : UiText(UiId::Text_418069d1, L"全队"));
			rowColor = RGB(180, 220, 255);
			break;
		case TeamCardEdit::CycleMaxOthers:
			if (g_teamCards.show == kTeamHudShowSelf)
				swprintf_s(buf, 192, UiText(UiId::Text_f306313f, L"[8] 队友血条最多 【--】"));
			else
				swprintf_s(buf, 192, UiText(UiId::Text_4ab6896a, L"[8] 队友血条最多 【%d】"), g_teamCards.maxOthers);
			rowColor = g_teamCards.show == kTeamHudShowSelf ? ui.cMuted : RGB(180, 220, 255);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		const auto action = kTeamHealthMenuItems[i].action;
		if (TeamCardChoice(action))
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		ui.Line(y, rowColor, buf);
		y += lh;
		switch (kTeamHealthMenuItems[i].action) {
		case TeamCardEdit::Toggle:
			y = SurfWrapDesign(y, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			y += 4;
			break;
		case TeamCardEdit::CycleMoveTarget:
			if (g_teamCards.selected == kTeamHudSelSelf) {
				y = SurfWrapDesign(y, ui.cMuted,
				    UiText(UiId::Text_fe21a36d, L"    自己的血条位置固定，不随本局角色变化"), MenuHintGap());
			} else if (g_teamCards.selected < kTeamHudSelSelf) {
				const TeamHudSlot& sl = TeamCardPlayers{}.At(g_teamCards.selected);
				if (sl.present && sl.name[0])
					swprintf_s(buf, 192, UiText(UiId::Text_42d1e19a, L"    局内：%s"), sl.name);
				else
					swprintf_s(buf, 192, UiText(UiId::Text_8d6518bf, L"    这一栏局内暂时没人，仍可先摆位置"));
				y = SurfWrapDesign(y, ui.cMuted, buf, MenuHintGap());
			}
			y = SurfWrapDesign(y, RGB(180, 220, 255),
			    UiText(UiId::Text_ce81b9c5, L"    方向键挪这一栏（按住连移，Shift 大步）"), MenuHintGap());
			break;
		case TeamCardEdit::CycleStyle:
			y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_d7f71cb9, L"    经典 / 竞技条 / 极简 / 战术格"),
			    MenuHintGap());
			y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_d6e1ecb1, L"    大数字 / 角色色 / 切角框"),
			    MenuHintGap());
			break;
		case TeamCardEdit::AdjustFont:
			y += 8;
			break;
		case TeamCardEdit::CycleShow:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_12b846d8, L"    只改这页屏幕血条；头顶血条、被控提示不受影响"), MenuHintGap());
			break;
		case TeamCardEdit::CycleMaxOthers:
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_b1455e19, L"    不含自己；1~8，按玩家槽顺序截断多余队友"), MenuHintGap());
			break;
		default:
			break;
		}
	}
	ui.Footer();
}
