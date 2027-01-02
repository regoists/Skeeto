#include "menu/shell/skeeto_menu_shell_pages.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/art/skeeto_menu_themes.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "settings/skeeto_hud_visibility.h"
#include "menu/shell/skeeto_menu_binding.h"
#include "menu/shell/skeeto_menu_language.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/menu.generated.h"
#include "platform/skeeto_career.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "platform/skeeto_workshop.h"

#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "settings/skeeto_clientux_settings.h"

void MenuShellRootAdjust(int dir) {
	// Reuse the normal navigation stack, including any search result under Home.
	if (dir > 0) MenuProcessKey('+');
}

bool MenuShellRootKey(int digit) {
	if (g_menuPage != kMenuPageRoot) return false;
	if (digit == '+') {
		MenuNavigate(kMenuPageSponsor);
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (digit == 0) {
		if (g_menuSub > 0) {
			MenuNavigate(g_menuPage);
			EngClientCmd("play buttons/button11");
			return true;
		}
		MenuToggle();
		return true;
	}
	const MenuRootItem* item = MenuRootItemAt(g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case MenuRootAction::OpenSearch:
		if (MenuDiscoveryRequest(true)) EngClientCmd("play buttons/button14"); return true;
	case MenuRootAction::OpenPage:
		MenuNavigate(item->targetPage);
		break;
	case MenuRootAction::OpenSoundMixer:
		MenuNavigate(item->targetPage);
		g_soundVolumeMenuSel = 0;
		g_soundVolumeAuxSel = -1;
		break;
	case MenuRootAction::OpenCareerArchive:
		MenuNavigate(item->targetPage);
		CareerArchiveRefresh();
		break;
	case MenuRootAction::OpenChangelog:
		SkeetoOpenRootDoc(u8"Skeeto_更新日志.txt",
			UiText(UiId::Text_57decb82, L"找不到 Skeeto 更新日志。\n请重新运行安装程序，或将 Skeeto_更新日志.txt 放到游戏根目录。"));
		break;
	}
	EngClientCmd("play buttons/button14");
	return true;
}

bool MenuShellStyleKey(int digit) {
	if (g_menuPage != kMenuPageMenuStyle) return false;
	if (digit == 0 && MenuPositionEditing()) {
		MenuSetPositionEditing(false);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const MenuStyleItem* item = MenuStyleItemAt(g_menuSub, digit);
	if (!item) return false;
	if (MenuPositionEditing() && item->action != MenuStyleAction::TogglePositionEdit) return true;
	switch (item->action) {
	case MenuStyleAction::TogglePositionEdit:
		MenuSetPositionEditing(!MenuPositionEditing());
		EngClientCmd("play buttons/button14");
		return true;
	case MenuStyleAction::ToggleForceBind:
		g_menuBinding.ToggleForce();
		Log("menu: forceMenuBind=%d", g_menuBinding.force ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case MenuStyleAction::ToggleOutline:
		g_uiOutline = g_uiOutline ? 0 : 1;
		MenuShellInvalidateFont();
		SaveSettings();
		Log("menu: uiOutline=%d", g_uiOutline);
		EngClientCmd("play buttons/button14");
		return true;
	case MenuStyleAction::ToggleKbListSection:
		g_optKbListSection = !g_optKbListSection;
		SaveSettings();
		Log("menu: kbListSection=%d", g_optKbListSection ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		break;  // the other rows are -/+ choices
	}
	return MenuSelectChoice(digit);
}

bool MenuShellStyleAdjust(int dir) {
	if (g_menuPage != kMenuPageMenuStyle) return false;
	const auto* item = MenuStyleItemAt(g_menuSub, MenuChoiceDigit());
	if (!item) return true;
	switch (item->action) {
	case MenuStyleAction::CycleTheme:
		g_uiMenuTheme = MenuCycleWrap(g_uiMenuTheme, 0, skmenuart::lastTheme, dir);
		break;
	case MenuStyleAction::SetLanguage:
		g_uiLang = MenuCycleWrap(g_uiLang, 0, 2, dir);
		MenuShellLanguagePublish();
		break;
	case MenuStyleAction::CycleSize:
		g_uiSizePct = ClampAdd(g_uiSizePct, dir * 10, 50, 100);
		break;
	case MenuStyleAction::CycleAlignX:
		g_uiMenuPosX = -1;
		g_uiAlignX = MenuCycleWrap(g_uiAlignX, 0, 2, dir);
		break;
	case MenuStyleAction::CycleAlignY:
		g_uiMenuPosY = -1;
		g_uiAlignY = MenuCycleWrap(g_uiAlignY, 0, 2, dir);
		break;
	case MenuStyleAction::CycleBackgroundAlpha:
		g_uiBgAlpha = ClampAdd(g_uiBgAlpha, dir * 10, 30, 100);
		break;
	case MenuStyleAction::CycleBackground:
		g_uiBg = MenuCycleWrap(g_uiBg, 0, kUiBgCount - 1, dir);
		break;
	case MenuStyleAction::CycleTextColor:
		g_uiText = MenuCycleWrap(g_uiText, 0, kUiTextCount - 1, dir);
		break;
	case MenuStyleAction::CycleTitleColor:
		g_uiTitle = MenuCycleWrap(g_uiTitle, 0, kUiTitleCount - 1, dir);
		break;
	case MenuStyleAction::CycleFont:
		g_uiFont = ClampAdd(g_uiFont, dir * 2, 14, 28);
		MenuShellInvalidateFont();
		break;
	default:
		return true;
	}
	MenuShellClampStyle();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

int MenuShellRootSubForTargetPage(int targetPage) {
	for (int i = 0; i < MenuRootItemCount(); ++i) {
		if (kMenuRootItems[i].targetPage == targetPage)
			return i / kMenuRootItemsPerPage;
	}
	return -1;
}

void MenuShellRootPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageRoot) return;
	wchar_t buf[192]{};
	const int subN = MenuPageSubCount(0);
	const int rh = ui.themed ? MenuHomeStep() : MenuDesignLineH() + 6;
	if (g_menuSub == 0)
		swprintf_s(buf, 192, L"Skeeto  v%s", SKEETO_VERSION_W);
	else
		swprintf_s(buf, 192, L"Skeeto (%d/%d)  v%s", g_menuSub + 1, subN, SKEETO_VERSION_W);
	wcscat_s(buf, L" --- Make L4D2 yours.");
	ui.Line(10, ui.cTitle, buf);
	const int dividerY = ui.themed ? 48 : 10 + rh;
	if (!ui.themed && !g_menuLayoutDry) {
		const int y = MenuSy(dividerY);
		SurfColor(GetRValue(ui.cText), GetGValue(ui.cText), GetBValue(ui.cText), 140);
		SurfLine(MenuSx(10), y, MenuSx(MenuFrameDesignW() - 10), y);
	}
	for (int row = 0; row < kMenuRootItemsPerPage; ++row) {
		const MenuRootItem* item = MenuRootItemAt(g_menuSub, row + 1);
		if (!item) break;
		wchar_t text[192]{};
		wcsncpy_s(text, _countof(text), UiText(item->labelId, item->fallback), _TRUNCATE);
		MenuRenumberItem(text, _countof(text), row + 1);
		if (!ui.themed && item->targetPage == kMenuPageSponsor) wcscat_s(text, L"  [+]");
		const int y = dividerY + 10 + row * rh;
		if (item->targetPage == kMenuPageCustomHudHub && g_optPauseSampling) {
			swprintf_s(buf, 192, L"%s %s", text, UiText(UiId::HudPausedSuffix, L"（已暂停）"));
			ui.Line(y, RGB(255, 205, 72), buf);
		} else {
			ui.Line(y, ui.cText, text);
		}
	}
	ui.PageNav(subN);
	ui.Footer();
}

void MenuShellStylePaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageMenuStyle) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_e519913f, L"菜单样式 (%d/%d)  v%s"), g_menuSub + 1, MenuPageSubCount(4),
	    SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	const int step = (std::max)(36, MenuDesignLineH() + 8);
	int nextY = 50;
	const auto palette = UiText(UiId::MenuPaletteDefault, L"跟随主题");
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const MenuStyleItem* row = MenuStyleItemAt(g_menuSub, digit);
		if (!row) break;
		const wchar_t* section = nullptr;
		switch (row->action) {
		case MenuStyleAction::CycleSize:
			section = UiText(UiId::Text_45346acf, L"—— 大小与位置 ——");
			break;
		case MenuStyleAction::CycleBackground:
			section = UiText(UiId::Text_ea3973b9, L"—— 界面配色 ——");
			break;
		case MenuStyleAction::SetLanguage:
			section = UiText(UiId::MenuTypeSection, L"—— 语言与文字 ——");
			break;
		case MenuStyleAction::ToggleForceBind:
			section = UiText(UiId::MenuKeysSection, L"—— 按键设置 ——");
			break;
		default:
			break;
		}
		if (section) {
			ui.Line(nextY, ui.cSection, section);
			nextY += step;
		}
		const int y = nextY;
		nextY += step;
		const wchar_t* format = UiText(row->labelId, row->label);
		int toggle = -1;
		switch (row->action) {
		case MenuStyleAction::SetLanguage:
			swprintf_s(buf, 192, format,
			    g_uiLang == 1 ? UiText(UiId::LanguageChinese, L"中文")
			                  : (g_uiLang == 2 ? UiText(UiId::LanguageEnglish, L"英文")
			                                   : UiText(UiId::LanguageAuto, L"自动")));
			break;
		case MenuStyleAction::CycleSize:
			swprintf_s(buf, 192, format, g_uiSizePct);
			break;
		case MenuStyleAction::CycleAlignX:
			swprintf_s(buf, 192, format,
			    g_uiMenuPosX >= 0 ? UiText(UiId::MenuFreePosition, L"自定义") : kUiAlignXNames[g_uiAlignX]);
			break;
		case MenuStyleAction::CycleAlignY:
			swprintf_s(buf, 192, format,
			    g_uiMenuPosY >= 0 ? UiText(UiId::MenuFreePosition, L"自定义") : kUiAlignYNames[g_uiAlignY]);
			break;
		case MenuStyleAction::CycleBackgroundAlpha:
			swprintf_s(buf, 192, format, g_uiBgAlpha);
			break;
		case MenuStyleAction::CycleBackground:
			swprintf_s(buf, 192, format, ui.themed && !g_uiBg ? palette : kUiBgNames[g_uiBg]);
			break;
		case MenuStyleAction::CycleTextColor:
			swprintf_s(buf, 192, format, ui.themed && !g_uiText ? palette : kUiTextNames[g_uiText]);
			break;
		case MenuStyleAction::CycleTitleColor:
			swprintf_s(buf, 192, format, ui.themed && !g_uiTitle ? palette : kUiTitleNames[g_uiTitle]);
			break;
		case MenuStyleAction::CycleFont:
			swprintf_s(buf, 192, format, g_uiFont);
			break;
		case MenuStyleAction::ToggleForceBind:
			toggle = g_menuBinding.force;
			break;
		case MenuStyleAction::ToggleOutline:
			toggle = g_uiOutline != 0;
			break;
		case MenuStyleAction::ToggleKbListSection:
			toggle = g_optKbListSection;
			break;
		case MenuStyleAction::CycleTheme: {
			const auto& label = skmenuart::themes[g_uiMenuTheme].label;
			swprintf_s(buf, 192, format, UiText(label.id, label.chinese));
			break;
		}
		case MenuStyleAction::TogglePositionEdit:
			swprintf_s(buf, 192, format,
			    MenuPositionEditing() ? UiText(UiId::MenuMoveActive, L"方向键移动，0 结束")
			                          : UiText(UiId::MenuMoveReady, L"进入"));
			break;
		default:
			break;
		}
		if (toggle >= 0) swprintf_s(buf, 192, format, MenuOnOff(toggle != 0));
		MenuRenumberItem(buf, _countof(buf), digit);
		if (row->action == MenuStyleAction::TogglePositionEdit)
			ui.Line(y, MenuPositionEditing() ? ui.cTitle : ui.cText, buf);
		else
			ui.Line(y,
			    toggle >= 0 ? MenuToggleStyle(toggle != 0) : MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust),
			    buf);
		auto note = [&](COLORREF color, const wchar_t* text) {
			nextY = SurfWrapDesign(y + MenuDesignLineH(), color, text, MenuHintGap() + 6);
		};
		switch (row->action) {
		case MenuStyleAction::CycleSize:
			note(ui.cHint, UiText(UiId::Text_c435498d, L"    在分辨率自适应之后再缩放"));
			break;
		case MenuStyleAction::CycleBackground:
			if (!ui.themed && !g_menuLayoutDry) {
				const int tw = SurfTextW(buf);
				const int fh = g_surfDefaultText.tall > 0 ? g_surfDefaultText.tall : 18;
				const int box = (int)(28 * g_menuScale + 0.5f);
				const int boxH = fh > 8 ? fh - 4 : fh;
				SurfColorSwatch(MenuSx(14) + tw + (int)(10 * g_menuScale + 0.5f), MenuSy(y) + 2, box, boxH,
				    ui.background);
			}
			break;
		case MenuStyleAction::ToggleForceBind:
			note(ui.cHint,
			    UiText(UiId::Text_90cb0481,
			        L"    开启时首次启动会自动执行 bind [ skeeto_menu；关闭后不再占用 [ 键。仍可使用 skeeto_menu 指令或自行 bind。"));
			break;
		case MenuStyleAction::ToggleKbListSection:
			note(RGB(255, 108, 91), UiText(UiId::KbListSectionConflict,
			                            L"    与语音表单 MOD 的 kb_act.lst 冲突时，追加项可能不可见。"));
			nextY = SurfWrapDesign(nextY, ui.cHint,
			    UiText(UiId::KbListSectionHint,
			        L"    在「选项 > 键盘/鼠标 > 编辑按键」列表里加入 Skeeto 常用指令（小地图导航、TAB 面板、聚光灯夜视仪、隐藏 HUD 等），排在 L4N 分区之后、原版条目之前，不改原版文件。重新打开选项窗口后生效；关闭即移除。"),
			    MenuHintGap());
			break;
		case MenuStyleAction::TogglePositionEdit:
			note(ui.cHint,
			    UiText(UiId::MenuMoveHint, L"    方向键移动，Shift 加速。调整下方对齐选项可复位对应方向。"));
			break;
		default:
			break;
		}
	}
	ui.PageNav(MenuShellStylePageCount());
	ui.Footer();
}
