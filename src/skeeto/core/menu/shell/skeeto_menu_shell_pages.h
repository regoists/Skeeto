#pragma once
#include "menu/shell/skeeto_menu_binding.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_menu_shell_settings.h"
#include "settings/skeeto_hud_visibility.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/menu.generated.h"
#include "menu/shell/art/skeeto_menu_themes.h"
#include "skeeto_version.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include <algorithm>
#include <Windows.h>

enum class MenuRootAction : unsigned char {
	OpenSearch,
	OpenPage,
	OpenSoundMixer,
	OpenCareerArchive,
	OpenChangelog,
};
struct MenuRootItem {
	UiToken labelId;
	const wchar_t* fallback;
	MenuRootAction action;
	int targetPage;
};
static constexpr int kMenuRootItemsPerPage = kMenuItemsPerPage;
static constexpr MenuRootItem kMenuRootItems[] = {
	{UiId::AboutEntry, L"[1] 设计哲学与愿景", MenuRootAction::OpenPage, kMenuPagePhilosophy},
	{UiId::SupportAuthorEntry, L"[2] 支持作者", MenuRootAction::OpenPage, kMenuPageSponsor},
	{UiId::FindRootSearch, L"[3] 搜索功能", MenuRootAction::OpenSearch, kMenuPageSearch},
	{UiId::Text_bbdb9fb3, L"[1] 命中反馈", MenuRootAction::OpenPage, kMenuPageHitFeedback},
	{UiId::Text_9882479e, L"[2] 准星设置", MenuRootAction::OpenPage, kMenuPageCrosshairHub},
	{UiId::Text_03a08d5f, L"[4] 战斗信息可视化", MenuRootAction::OpenPage, kMenuPageCustomHudHub},
	{UiId::Text_7f185ee6, L"[5] 世界 HUD", MenuRootAction::OpenPage, kMenuPageWorldHud},
	{UiId::HudSuites, L"[6] HUD套件", MenuRootAction::OpenPage, kMenuPageHudSuites},
	{UiId::GameUiRootEntry,L"[6] 自定义游戏UI",MenuRootAction::OpenPage,kMenuPageGameUi},
	{UiId::MainScriptEntry, L"[7] Vscript功能客户端化", MenuRootAction::OpenPage, kMenuPageSkeetoScript},
	{UiId::FastLoadEntry, L"[8] 引擎资源加载提速", MenuRootAction::OpenPage, kMenuPageFastLoad},
	{UiId::MainBackgroundEntry, L"[9] 主菜单背景引擎", MenuRootAction::OpenPage, kMenuPageBackgroundEngine},
	{UiId::NavRoot, L"[9] 小地图导航与物资提示", MenuRootAction::OpenPage, kMenuPageNavigation},
	{UiId::RadarRootEntry, L"[1] 物资雷达", MenuRootAction::OpenPage, kMenuPageSupplyRadar},
	{UiId::ViewModelRootEntry, L"[3] 更强大的持枪视角调节", MenuRootAction::OpenPage, kMenuPageViewModel},
	{UiId::RadarHomeAudio, L"[2] 更强大的音量调节系统", MenuRootAction::OpenSoundMixer, kMenuPageSoundVolume},
	{UiId::RadarHomeClient, L"[3] 战斗增强与视听优化", MenuRootAction::OpenPage, kMenuPageCombatVisual},
	{UiId::RadarHomeConvenience, L"[4] 缺陷修复与功能便利", MenuRootAction::OpenPage, kMenuPageClientConvenience},
	{UiId::RadarHomeCrash, L"[5] 防闪退功能集成", MenuRootAction::OpenPage, kMenuPageCrashGuard},
	{UiId::PluginPlatformEntry, L"[1] Skeeto插件平台", MenuRootAction::OpenPage, kMenuPagePluginPlatform},
	{UiId::NecolaStartupEntry, L"[3] Necola 启动联动", MenuRootAction::OpenPage, kMenuPageNecolaStartup},
	{UiId::RadarHomeLocal, L"[4] 本地服体验优化", MenuRootAction::OpenPage, kMenuPageLocalListen},
	{UiId::RadarHomeCareer, L"[5] L4D2生涯档案", MenuRootAction::OpenCareerArchive, kMenuPageCareerArchive},
	{UiId::RadarHomeStyle, L"[6] 菜单样式", MenuRootAction::OpenPage, kMenuPageMenuStyle},
	{UiId::RadarHomeChanges, L"[7] 打开 Skeeto 更新日志", MenuRootAction::OpenChangelog, -1},
	{UiId::RadarHomeHelp, L"[8] 关于 Skeeto", MenuRootAction::OpenPage, kMenuPageHelpDebug},
};
static constexpr int MenuRootItemCount() {
	return static_cast<int>(sizeof(kMenuRootItems) / sizeof(kMenuRootItems[0]));
}
static constexpr int MenuRootPageCount() {
	return (MenuRootItemCount() + kMenuRootItemsPerPage - 1) / kMenuRootItemsPerPage;
}
static constexpr bool MenuRootItemsValid() {
	for (int i = 0; i < MenuRootItemCount(); ++i) {
		const MenuRootItem& item = kMenuRootItems[i];
		if ((item.action == MenuRootAction::OpenChangelog) != (item.targetPage < 0)) return false;
	}
	return MenuRootItemCount() > 0;
}
static const MenuRootItem* MenuRootItemAt(int subpage, int digit) {
	if (subpage < 0 || digit < 1 || digit > kMenuRootItemsPerPage) return nullptr;
	const int index = subpage * kMenuRootItemsPerPage + digit - 1;
	return index >= 0 && index < MenuRootItemCount() ? &kMenuRootItems[index] : nullptr;
}
static_assert(MenuRootItemsValid(), "root menu item has an invalid target");

enum class MenuStyleAction : unsigned char {
	SetLanguage,
	CycleSize,
	CycleAlignX,
	CycleAlignY,
	CycleBackgroundAlpha,
	CycleBackground,
	CycleTextColor,
	CycleTitleColor,
	CycleFont,
	ToggleForceBind,
	ToggleOutline,
	ToggleKbListSection,
	CycleTheme,
	TogglePositionEdit,
};
struct MenuStyleItem {
	UiToken labelId;
	const wchar_t* label;
	MenuStyleAction action;
};
static constexpr MenuStyleItem kMenuStyleItems[] = {
	{UiId::MenuVisualTheme, L"[1] 菜单主题 【%s】", MenuStyleAction::CycleTheme},
	{UiId::Text_545dbefe, L"[2] 整体大小 【%d%%】", MenuStyleAction::CycleSize},
	{UiId::MenuPanelMove, L"[3] 自由调整菜单位置 【%s】", MenuStyleAction::TogglePositionEdit},
	{UiId::Text_c41e4dcc, L"[4] 水平对齐 【%s】", MenuStyleAction::CycleAlignX},
	{UiId::Text_69a9d1c1, L"[5] 垂直对齐 【%s】", MenuStyleAction::CycleAlignY},
	{UiId::Text_0cd679d5, L"[6] 背景颜色 【%s】", MenuStyleAction::CycleBackground},
	{UiId::Text_4664d620, L"[7] 背景透明度 【%d%%】", MenuStyleAction::CycleBackgroundAlpha},
	{UiId::Text_02c5ec29, L"[8] 文字颜色 【%s】", MenuStyleAction::CycleTextColor},
	{UiId::Text_5d6bc90f, L"[9] 标题颜色 【%s】", MenuStyleAction::CycleTitleColor},
	{UiId::LanguageMenuLabel, L"[1] 语言【%s】", MenuStyleAction::SetLanguage},
	{UiId::Text_4777ba0b, L"[2] 字号 【%d】", MenuStyleAction::CycleFont},
	{UiId::Text_a7bced81, L"[3] 文字描边 %s", MenuStyleAction::ToggleOutline},
	{UiId::Text_8fc84c54, L"[4] 强制绑定 Skeeto 菜单到 [ %s", MenuStyleAction::ToggleForceBind},
	{UiId::KbListSectionToggle, L"[5] 编辑按键列表加入 Skeeto 分区 %s", MenuStyleAction::ToggleKbListSection},
};
static constexpr int MenuStyleItemCount() {
	return static_cast<int>(sizeof(kMenuStyleItems) / sizeof(kMenuStyleItems[0]));
}
static constexpr int MenuStylePageCount() {
	return (MenuStyleItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}
static constexpr bool MenuStyleMenuItemsValid() {
	if (MenuStyleItemCount() != 14 || MenuStylePageCount() != 2) return false;
	unsigned seen = 0;
	for (int i = 0; i < MenuStyleItemCount(); ++i) {
		const unsigned bit = 1u << static_cast<unsigned>(kMenuStyleItems[i].action);
		if (seen & bit) return false;
		seen |= bit;
	}
	return seen == ((1u << MenuStyleItemCount()) - 1u);
}
static_assert(MenuStyleMenuItemsValid(), "menu style row order or pagination needs review");
static const MenuStyleItem* MenuStyleItemAt(int subpage, int digit) {
	if (subpage < 0 || digit < 1 || digit > kMenuItemsPerPage) return nullptr;
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return index >= 0 && index < MenuStyleItemCount() ? &kMenuStyleItems[index] : nullptr;
}

static constexpr UiTextList<3> kUiAlignXNames = {{
	{UiId::Text_2e96fb4d, L"靠左"},
	{UiId::Text_c06d0d93, L"居中"},
	{UiId::Text_335ba971, L"靠右"}
}};
static constexpr UiTextList<3> kUiAlignYNames = {{
	{UiId::Text_a447b0bb, L"靠上"},
	{UiId::Text_c06d0d93, L"居中"},
	{UiId::Text_bd5c81fa, L"靠下"}
}};
static constexpr UiTextList<kUiBgCount> kUiBgNames = {{
	{UiId::Text_b51ef7b8, L"深灰"},
	{UiId::Text_359bc4a7, L"纯黑"},
	{UiId::Text_d2f5ca1f, L"深蓝"},
	{UiId::Text_1479f777, L"墨绿"},
	{UiId::Text_dc4f0e81, L"酒红"},
	{UiId::Text_ac7748f5, L"浅灰"}
}};
static constexpr UiTextList<kUiTextCount> kUiTextNames = {{
	{UiId::Text_ac7748f5, L"浅灰"},
	{UiId::Text_d7bc4ab4, L"纯白"},
	{UiId::Text_da569ec1, L"暖白"},
	{UiId::Text_fe2623f2, L"浅青"},
	{UiId::Text_de7eac77, L"浅黄"}
}};
static constexpr UiTextList<kUiTitleCount> kUiTitleNames = {{
	{UiId::Text_f4e44b7a, L"金黄"},
	{UiId::Text_d7bc4ab4, L"纯白"},
	{UiId::Text_1935d3fa, L"橙色"},
	{UiId::Text_0746d7b9, L"青色"},
	{UiId::Text_a76ba54a, L"跟随文字"}
}};

constexpr int MenuShellRootPageCount() { return MenuRootPageCount(); }
constexpr int MenuShellStylePageCount() { return MenuStylePageCount(); }

bool MenuShellRootKey(int digit);
void MenuShellRootAdjust(int dir);
bool MenuShellStyleKey(int digit);
bool MenuShellStyleAdjust(int dir);
int MenuShellRootSubForTargetPage(int targetPage);

inline int MenuHomeStep() { return (std::max)(43,MenuDesignLineH()+12); }

template <class Line,class Footer,class Pager>
void MenuShellRootPaint(Line line,Footer footerNav,Pager pageNav,COLORREF cTitle,COLORREF cText,bool themed) {
	if (g_menuPage != kMenuPageRoot) return;
	wchar_t buf[192]{};
	const int subN = MenuPageSubCount(0);
	const int rh = themed ? MenuHomeStep() : MenuDesignLineH()+6;
	if (g_menuSub == 0)
		swprintf_s(buf, 192, L"Skeeto  v%s", SKEETO_VERSION_W);
	else
		swprintf_s(buf, 192, L"Skeeto (%d/%d)  v%s", g_menuSub + 1, subN, SKEETO_VERSION_W);
	wcscat_s(buf, L" --- Make L4D2 yours.");
	line(10, cTitle, buf);
	const int dividerY = themed ? 48 : 10 + rh;
	if (!themed && !g_menuLayoutDry) {
		const int y = MenuSy(dividerY);
		SurfColor(GetRValue(cText), GetGValue(cText), GetBValue(cText), 140);
		SurfLine(MenuSx(10), y, MenuSx(MenuFrameDesignW() - 10), y);
	}
	for (int row = 0; row < kMenuRootItemsPerPage; ++row) {
		const MenuRootItem* item = MenuRootItemAt(g_menuSub, row + 1);
		if (!item) break;
		wchar_t text[192]{};
		wcsncpy_s(text, _countof(text), UiText(item->labelId, item->fallback), _TRUNCATE);
		MenuRenumberItem(text, _countof(text), row + 1);
		if (!themed && item->targetPage == kMenuPageSponsor) wcscat_s(text, L"  [+]");
		const int y = dividerY + 10 + row * rh;
		if (item->targetPage == kMenuPageCustomHudHub && g_optPauseSampling) {
			swprintf_s(buf, 192, L"%s %s", text, UiText(UiId::HudPausedSuffix, L"（已暂停）"));
			line(y, RGB(255, 205, 72), buf);
		} else {
			line(y, cText, text);
		}
	}
	pageNav(subN);
	footerNav();
}

template <class Line, class Rule, class Footer, class Pager, class OnOff, class Col>
void MenuShellStylePaint(Line line, Rule rule, Footer footerNav, Pager pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cSection, COLORREF cAdjust,
	OnOff onoff, Col col, bool themed, COLORREF background) {
	if (g_menuPage != kMenuPageMenuStyle) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_e519913f, L"菜单样式 (%d/%d)  v%s"), g_menuSub + 1,
		MenuPageSubCount(4), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	const int step=(std::max)(36,MenuDesignLineH()+8);
	int nextY=50;
	const auto palette=UiText(UiId::MenuPaletteDefault,L"跟随主题");
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const MenuStyleItem* row = MenuStyleItemAt(g_menuSub, digit);
		if (!row) break;
		const wchar_t* section=nullptr;
		switch (row->action) {
		case MenuStyleAction::CycleSize: section=UiText(UiId::Text_45346acf,L"—— 大小与位置 ——"); break;
		case MenuStyleAction::CycleBackground: section=UiText(UiId::Text_ea3973b9,L"—— 界面配色 ——"); break;
		case MenuStyleAction::SetLanguage: section=UiText(UiId::MenuTypeSection,L"—— 语言与文字 ——"); break;
		case MenuStyleAction::ToggleForceBind: section=UiText(UiId::MenuKeysSection,L"—— 按键设置 ——"); break;
		default: break;
		}
		if (section) {
			line(nextY,cSection,section);
			nextY+=step;
		}
		const int y=nextY;
		nextY+=step;
		const wchar_t* format = UiText(row->labelId, row->label);
		int toggle = -1;
		switch (row->action) {
		case MenuStyleAction::SetLanguage:
			swprintf_s(buf, 192, format,
				g_uiLang == 1 ? UiText(UiId::LanguageChinese, L"中文") :
				(g_uiLang == 2 ? UiText(UiId::LanguageEnglish, L"英文") : UiText(UiId::LanguageAuto, L"自动")));
			break;
		case MenuStyleAction::CycleSize: swprintf_s(buf, 192, format, g_uiSizePct); break;
		case MenuStyleAction::CycleAlignX:
			swprintf_s(buf,192,format,g_uiMenuPosX>=0?UiText(UiId::MenuFreePosition,L"自定义"):kUiAlignXNames[g_uiAlignX]);
			break;
		case MenuStyleAction::CycleAlignY:
			swprintf_s(buf,192,format,g_uiMenuPosY>=0?UiText(UiId::MenuFreePosition,L"自定义"):kUiAlignYNames[g_uiAlignY]);
			break;
		case MenuStyleAction::CycleBackgroundAlpha: swprintf_s(buf, 192, format, g_uiBgAlpha); break;
		case MenuStyleAction::CycleBackground: swprintf_s(buf, 192, format, themed && !g_uiBg?palette:kUiBgNames[g_uiBg]); break;
		case MenuStyleAction::CycleTextColor: swprintf_s(buf, 192, format, themed && !g_uiText?palette:kUiTextNames[g_uiText]); break;
		case MenuStyleAction::CycleTitleColor: swprintf_s(buf, 192, format, themed && !g_uiTitle?palette:kUiTitleNames[g_uiTitle]); break;
		case MenuStyleAction::CycleFont: swprintf_s(buf, 192, format, g_uiFont); break;
		case MenuStyleAction::ToggleForceBind: toggle = g_menuBinding.force; break;
		case MenuStyleAction::ToggleOutline: toggle = g_uiOutline != 0; break;
		case MenuStyleAction::ToggleKbListSection: toggle = g_optKbListSection; break;
		case MenuStyleAction::CycleTheme: {
			const auto& label = skmenuart::themes[g_uiMenuTheme].label;
			swprintf_s(buf, 192, format, UiText(label.id, label.chinese));
			break;
		}
		case MenuStyleAction::TogglePositionEdit:
			swprintf_s(buf,192,format,MenuPositionEditing()?UiText(UiId::MenuMoveActive,L"方向键移动，0 结束"):UiText(UiId::MenuMoveReady,L"进入"));
			break;
		default: break;
		}
		if (toggle >= 0) swprintf_s(buf, 192, format, onoff(toggle != 0));
		MenuRenumberItem(buf, _countof(buf), digit);
		if (row->action==MenuStyleAction::TogglePositionEdit)
			line(y,MenuPositionEditing()?cTitle:cText,buf);
		else
			line(y,toggle>=0?col(toggle!=0):MenuChoiceLabel(buf,_countof(buf),digit,cAdjust),buf);
		auto note=[&](COLORREF color,const wchar_t* text) {
			nextY=SurfWrapDesign(y+MenuDesignLineH(),color,text,MenuHintGap()+6);
		};
		switch (row->action) {
		case MenuStyleAction::CycleSize:
			note(cHint, UiText(UiId::Text_c435498d, L"    在分辨率自适应之后再缩放"));
			break;
		case MenuStyleAction::CycleBackground:
			if (!themed && !g_menuLayoutDry) {
				const int tw = SurfTextW(buf);
				const int fh = g_surfDefaultText.tall > 0 ? g_surfDefaultText.tall : 18;
				const int box = (int)(28 * g_menuScale + 0.5f);
				const int boxH = fh > 8 ? fh - 4 : fh;
				SurfColorSwatch(
					MenuSx(14) + tw + (int)(10 * g_menuScale + 0.5f),
					MenuSy(y) + 2,
					box, boxH, background);
			}
			break;
		case MenuStyleAction::ToggleForceBind:
			note(cHint, UiText(UiId::Text_90cb0481, L"    开启时首次启动会自动执行 bind [ skeeto_menu；关闭后不再占用 [ 键。仍可使用 skeeto_menu 指令或自行 bind。"));
			break;
		case MenuStyleAction::ToggleKbListSection:
			note(RGB(255, 108, 91), UiText(UiId::KbListSectionConflict, L"    与语音表单 MOD 的 kb_act.lst 冲突时，追加项可能不可见。"));
			nextY=SurfWrapDesign(nextY, cHint, UiText(UiId::KbListSectionHint,
				L"    在「选项 > 键盘/鼠标 > 编辑按键」列表里加入 Skeeto 常用指令（小地图导航、TAB 面板、聚光灯夜视仪、隐藏 HUD 等），排在 L4N 分区之后、原版条目之前，不改原版文件。重新打开选项窗口后生效；关闭即移除。"), MenuHintGap());
			break;
		case MenuStyleAction::TogglePositionEdit:
			note(cHint,UiText(UiId::MenuMoveHint,L"    方向键移动，Shift 加速。调整下方对齐选项可复位对应方向。"));
			break;
		default:
			break;
		}
	}
	pageNav(MenuShellStylePageCount());
	footerNav();
}
