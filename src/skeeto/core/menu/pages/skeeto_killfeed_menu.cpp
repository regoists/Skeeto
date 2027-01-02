#include "menu/pages/skeeto_killfeed_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/feedback.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "killfeed/skeeto_killfeed_mod_externs.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/satellite/skeeto_stock_hud.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"

static bool KillFeedHudMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageKillFeed) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const KillFeedMenuItem* item = MenuRowAt(kKillFeedMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case KillFeedMenuAction::Toggle:
		g_optKillFeed = !g_optKillFeed;
		if (!g_optKillFeed) KillFeedClear();
		StockDamageRecordResetSearch();
		break;
	case KillFeedMenuAction::AdjustScale:
		if (!dir) return MenuSelectChoice(digit);
		g_killFeedScale = ClampAdd(g_killFeedScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_killFeedScale = HudClampScale(g_killFeedScale);
		break;
	case KillFeedMenuAction::ResetPosition:
		KillFeedResetPos();
		break;
	case KillFeedMenuAction::CycleSiLang:
		if (!dir) return MenuSelectChoice(digit);
		g_killFeedSiLang = MenuCycleWrap(g_killFeedSiLang, 0, 2, dir);
		break;
	case KillFeedMenuAction::CycleSide:
		if (!dir) return MenuSelectChoice(digit);
		g_killFeedSide = g_killFeedSide ? 0 : 1;
		break;
	case KillFeedMenuAction::CycleStyle:
		if (!dir) return MenuSelectChoice(digit);
		g_optKillFeedStyle = g_optKillFeedStyle ? 0 : 1;
		KillFeedClear();
		break;
	case KillFeedMenuAction::CycleIconStyle:
		if (!dir) return MenuSelectChoice(digit);
		if (g_optKillFeedStyle == 1)
			g_killFeedCs2ModIcons = !g_killFeedCs2ModIcons;
		else
			g_killFeedIconStyle = MenuCycleWrap(g_killFeedIconStyle, 0, 2, dir);
		break;
	default:
		return false;
	}
	ClampKillFeed();
	SaveSettings();
	Log("menu: killFeed=%d style=%d lang=%d side=%d iconStyle=%d ox=%d oy=%d scale=%d",
		g_optKillFeed ? 1 : 0, g_optKillFeedStyle, g_killFeedSiLang, g_killFeedSide, g_killFeedIconStyle,
		g_killFeedOffX, g_killFeedOffY, g_killFeedScale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool KillFeedHudMenuKey(int digit) { return KillFeedHudMenuKeyImpl(digit, 0); }

bool KillFeedHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageKillFeed) return false;
	if (MenuChoiceDigit()) KillFeedHudMenuKeyImpl(MenuChoiceDigit(), dir);
	return true;
}

void KillFeedMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageKillFeed) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_685bc58c, L"击杀列表 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_b762874f,
	        L"最多同时 5 条，默认右对齐。只记玩家、特感、女巫，不刷普通感染者。开启后关掉原版红色击杀记录，关掉后还原。"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kKillFeedMenuItems, g_menuSub); i < MenuRowEnd(kKillFeedMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kKillFeedMenuItems[i].action) {
		case KillFeedMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_4d19730f, L"[1] 显示击杀列表 HUD %s"), MenuOnOff(g_optKillFeed));
			rowColor = MenuToggleStyle(g_optKillFeed);
			break;
		case KillFeedMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::KillFeedScaleRow, L"[2] 整体 【%d%%】"), g_killFeedScale);
			rowColor = ui.cAdjust;
			break;
		case KillFeedMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_de5c0f2e, L"[3] 复位位置（右上）"), _TRUNCATE);
			break;
		case KillFeedMenuAction::CycleSiLang:
			swprintf_s(buf, 192, UiText(UiId::Text_12d5572b, L"[4] 特感 / 导演标签语言 【%s】"),
			    g_killFeedSiLang == 2 ? UiText(UiId::LanguageFollow, L"跟随界面")
			                          : (g_killFeedSiLang == 1 ? UiText(UiId::LanguageChinese, L"中文")
			                                                   : UiText(UiId::LanguageEnglish, L"英文")));
			rowColor = RGB(180, 220, 255);
			break;
		case KillFeedMenuAction::CycleSide:
			swprintf_s(buf, 192, UiText(UiId::Text_c1ea765b, L"[5] 对齐 【%s】"),
			    g_killFeedSide ? UiText(UiId::Text_67756783, L"左对齐") : UiText(UiId::Text_c6c73a06, L"右对齐"));
			rowColor = RGB(180, 220, 255);
			break;
		case KillFeedMenuAction::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::KillFeedStyle, L"[6] 外观样式 【%s】"),
			    g_optKillFeedStyle == 1 ? UiText(UiId::KillFeedStyleCs2, L"CS2")
			                            : UiText(UiId::KillFeedStyleClassic, L"经典"));
			rowColor = RGB(180, 220, 255);
			break;
		case KillFeedMenuAction::CycleIconStyle:
			swprintf_s(buf, 192, UiText(UiId::KillFeedIconStyle, L"[7] 武器图标样式 【%s】"),
			    g_optKillFeedStyle == 1 ? (g_killFeedCs2ModIcons ? UiText(UiId::KillFeedIconStyleGame, L"游戏/模组")
			                                                     : UiText(UiId::KillFeedStyleCs2, L"CS2"))
			    : g_killFeedIconStyle == 2
			        ? UiText(UiId::KillFeedIconStyleGameMirror, L"游戏模组（镜像）")
			        : (g_killFeedIconStyle == 1 ? UiText(UiId::KillFeedIconStyleGame, L"游戏/模组")
			                                    : UiText(UiId::KillFeedIconStyleNew, L"清晰剪影")));
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		const auto action = kKillFeedMenuItems[i].action;
		if (action == KillFeedMenuAction::AdjustScale || action == KillFeedMenuAction::CycleSiLang ||
		    action == KillFeedMenuAction::CycleSide || action == KillFeedMenuAction::CycleStyle ||
		    action == KillFeedMenuAction::CycleIconStyle)
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kKillFeedMenuItems[i].action == KillFeedMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		} else if (kKillFeedMenuItems[i].action == KillFeedMenuAction::CycleStyle) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::KillFeedStyleHint,
			        L"    经典保留玻璃短条；CS2 用切角漫画底、atlas 武器朝右、连杀与金色特殊击杀（事件可达时）。"),
			    MenuHintGap());
			ui.Line(y, RGB(255, 205, 55),
			    UiText(UiId::KillFeedStyleAssetHint, L"    CS2风格击杀列表需要更新预设素材包。"));
			y += lh + 4;
		} else if (kKillFeedMenuItems[i].action == KillFeedMenuAction::CycleIconStyle) {
			y = SurfWrapDesign(y, ui.cHint,
			    g_optKillFeedStyle == 1
			        ? UiText(UiId::KillFeedIconStyleCs2Hint,
			              L"    游戏/模组沿用经典武器图标；缺图时使用 CS2 图标。")
			        : UiText(UiId::KillFeedIconStyleHint,
			              L"    游戏/模组与队友血条主武器同一套贴图路径（含工坊覆盖），镜像版把枪口翻向右侧；推击/火焰等无贴图时回退剪影。"),
			    MenuHintGap());
		}
	}
	ui.Footer();
}
