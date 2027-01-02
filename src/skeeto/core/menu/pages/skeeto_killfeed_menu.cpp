#include "menu/pages/skeeto_killfeed_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/feedback.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"

static bool KillFeedChoice(KillFeedEdit edit) {
	return edit != KillFeedEdit::Toggle && edit != KillFeedEdit::ResetPosition;
}

static bool KillFeedHudMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageKillFeed) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const KillFeedMenuItem* item = MenuRowAt(kKillFeedMenuItems, g_menuSub, digit);
	if (!item) return false;
	if (!dir && KillFeedChoice(item->action)) return MenuSelectChoice(digit);
	KillFeedApplyEdit(item->action, dir);
	SaveSettings();
	const auto& settings = g_killFeedSettings;
	Log("menu: killFeed=%d style=%d lang=%d side=%d iconStyle=%d ox=%d oy=%d scale=%d",
		settings.enabled ? 1 : 0, settings.style, settings.language, settings.side, settings.iconMode,
		settings.x, settings.y, settings.scale);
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
	const auto& settings = g_killFeedSettings;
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
		case KillFeedEdit::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_4d19730f, L"[1] 显示击杀列表 HUD %s"), MenuOnOff(settings.enabled));
			rowColor = MenuToggleStyle(settings.enabled);
			break;
		case KillFeedEdit::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::KillFeedScaleRow, L"[2] 整体 【%d%%】"), settings.scale);
			rowColor = ui.cAdjust;
			break;
		case KillFeedEdit::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_de5c0f2e, L"[3] 复位位置（右上）"), _TRUNCATE);
			break;
		case KillFeedEdit::CycleSiLang:
			swprintf_s(buf, 192, UiText(UiId::Text_12d5572b, L"[4] 特感 / 导演标签语言 【%s】"),
			    settings.language == 2 ? UiText(UiId::LanguageFollow, L"跟随界面")
			                          : (settings.language == 1 ? UiText(UiId::LanguageChinese, L"中文")
			                                                   : UiText(UiId::LanguageEnglish, L"英文")));
			rowColor = RGB(180, 220, 255);
			break;
		case KillFeedEdit::CycleSide:
			swprintf_s(buf, 192, UiText(UiId::Text_c1ea765b, L"[5] 对齐 【%s】"),
			    settings.side ? UiText(UiId::Text_67756783, L"左对齐") : UiText(UiId::Text_c6c73a06, L"右对齐"));
			rowColor = RGB(180, 220, 255);
			break;
		case KillFeedEdit::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::KillFeedStyle, L"[6] 外观样式 【%s】"),
			    settings.style == 1 ? UiText(UiId::KillFeedStyleCs2, L"CS2")
			                            : UiText(UiId::KillFeedStyleClassic, L"经典"));
			rowColor = RGB(180, 220, 255);
			break;
		case KillFeedEdit::CycleIconStyle:
			swprintf_s(buf, 192, UiText(UiId::KillFeedIconStyle, L"[7] 武器图标样式 【%s】"),
			    settings.style == 1 ? (settings.cs2ModIcons ? UiText(UiId::KillFeedIconStyleGame, L"游戏/模组")
			                                                     : UiText(UiId::KillFeedStyleCs2, L"CS2"))
			    : settings.iconMode == 2
			        ? UiText(UiId::KillFeedIconStyleGameMirror, L"游戏模组（镜像）")
			        : (settings.iconMode == 1 ? UiText(UiId::KillFeedIconStyleGame, L"游戏/模组")
			                                    : UiText(UiId::KillFeedIconStyleNew, L"清晰剪影")));
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		if (KillFeedChoice(kKillFeedMenuItems[i].action))
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kKillFeedMenuItems[i].action == KillFeedEdit::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		} else if (kKillFeedMenuItems[i].action == KillFeedEdit::CycleStyle) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::KillFeedStyleHint,
			        L"    经典保留玻璃短条；CS2 用切角漫画底、atlas 武器朝右、连杀与金色特殊击杀（事件可达时）。"),
			    MenuHintGap());
			ui.Line(y, RGB(255, 205, 55),
			    UiText(UiId::KillFeedStyleAssetHint, L"    CS2风格击杀列表需要更新预设素材包。"));
			y += lh + 4;
		} else if (kKillFeedMenuItems[i].action == KillFeedEdit::CycleIconStyle) {
			y = SurfWrapDesign(y, ui.cHint,
			    settings.style == 1
			        ? UiText(UiId::KillFeedIconStyleCs2Hint,
			              L"    游戏/模组沿用经典武器图标；缺图时使用 CS2 图标。")
			        : UiText(UiId::KillFeedIconStyleHint,
			              L"    游戏/模组与队友血条主武器同一套贴图路径（含工坊覆盖），镜像版把枪口翻向右侧；推击/火焰等无贴图时回退剪影。"),
			    MenuHintGap());
		}
	}
	ui.Footer();
}
