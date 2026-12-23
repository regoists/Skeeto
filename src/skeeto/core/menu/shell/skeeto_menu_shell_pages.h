#pragma once
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include <Windows.h>

enum class MenuRootAction : unsigned char {
	OpenSearch,
	OpenPage,
	OpenSoundMixer,
	OpenCareerArchive,
	OpenChangelog,
};
struct MenuRootItem {
	UiId labelId;
	const wchar_t* fallback;
	MenuRootAction action;
	int targetPage;
};
static constexpr int kMenuRootItemsPerPage = kMenuItemsPerPage;
static constexpr MenuRootItem kMenuRootItems[] = {
	{UiId::AboutEntry, L"[1] 设计哲学与愿景", MenuRootAction::OpenPage, kMenuPagePhilosophy},
	{UiId::FindRootSearch, L"[2] 搜索功能", MenuRootAction::OpenSearch, kMenuPageSearch},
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
	{UiId::NecolaStartupEntry, L"[6] Necola 启动联动", MenuRootAction::OpenPage, kMenuPageNecolaStartup},
	{UiId::RadarHomeLocal, L"[6] 本地服体验优化", MenuRootAction::OpenPage, kMenuPageLocalListen},
	{UiId::RadarHomeCareer, L"[7] L4D2生涯档案", MenuRootAction::OpenCareerArchive, kMenuPageCareerArchive},
	{UiId::RadarHomeStyle, L"[8] 菜单样式", MenuRootAction::OpenPage, kMenuPageMenuStyle},
	{UiId::RadarHomeChanges, L"[9] 打开 Skeeto 更新日志", MenuRootAction::OpenChangelog, -1},
	{UiId::RadarHomeHelp, L"[1] 关于 Skeeto", MenuRootAction::OpenPage, kMenuPageHelpDebug},
	{UiId::PluginPlatformEntry,L"[5] Skeeto插件平台",MenuRootAction::OpenPage,kMenuPagePluginPlatform},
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
	return MenuRootItemCount() > 0 && MenuRootPageCount() <= 3;
}
static const MenuRootItem* MenuRootItemAt(int subpage, int digit) {
	if (subpage < 0 || digit < 1 || digit > kMenuRootItemsPerPage) return nullptr;
	const int index = subpage * kMenuRootItemsPerPage + digit - 1;
	return index >= 0 && index < MenuRootItemCount() ? &kMenuRootItems[index] : nullptr;
}
static_assert(MenuRootItemCount() == 25, "root menu item count changed; review pagination and key mapping");
static_assert(MenuRootPageCount() == 3, "root menu pagination changed; review visible slots");
;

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
};
struct MenuStyleItem {
	UiId labelId;
	const wchar_t* label;
	MenuStyleAction action;
};
static constexpr MenuStyleItem kMenuStyleItems[] = {
	{UiId::LanguageMenuLabel, L"[1] 语言【%s】", MenuStyleAction::SetLanguage},
	{UiId::Text_545dbefe, L"[2] 整体大小 【%d%%】", MenuStyleAction::CycleSize},
	{UiId::Text_c41e4dcc, L"[3] 左右位置 【%s】", MenuStyleAction::CycleAlignX},
	{UiId::Text_69a9d1c1, L"[4] 上下位置 【%s】", MenuStyleAction::CycleAlignY},
	{UiId::Text_4664d620, L"[5] 背景透明度 【%d%%】", MenuStyleAction::CycleBackgroundAlpha},
	{UiId::Text_0cd679d5, L"[6] 背景颜色 【%s】", MenuStyleAction::CycleBackground},
	{UiId::Text_02c5ec29, L"[7] 文字颜色 【%s】", MenuStyleAction::CycleTextColor},
	{UiId::Text_5d6bc90f, L"[8] 标题颜色 【%s】", MenuStyleAction::CycleTitleColor},
	{UiId::Text_4777ba0b, L"[9] 字号 【%d】", MenuStyleAction::CycleFont},
	{UiId::Text_8fc84c54, L"[1] 强制绑定 Skeeto 菜单到 [ %s", MenuStyleAction::ToggleForceBind},
	{UiId::Text_a7bced81, L"[2] 文字描边 %s", MenuStyleAction::ToggleOutline},
	{UiId::KbListSectionToggle, L"[3] 编辑按键列表加入 Skeeto 分区 %s", MenuStyleAction::ToggleKbListSection},
};
static constexpr int MenuStyleItemCount() {
	return static_cast<int>(sizeof(kMenuStyleItems) / sizeof(kMenuStyleItems[0]));
}
static constexpr int MenuStylePageCount() {
	return (MenuStyleItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}
static constexpr bool MenuStyleMenuItemsValid() {
	return MenuStyleItemCount() == 12 && MenuStylePageCount() == 2
		&& kMenuStyleItems[0].action == MenuStyleAction::SetLanguage
		&& kMenuStyleItems[1].action == MenuStyleAction::CycleSize
		&& kMenuStyleItems[2].action == MenuStyleAction::CycleAlignX
		&& kMenuStyleItems[3].action == MenuStyleAction::CycleAlignY
		&& kMenuStyleItems[4].action == MenuStyleAction::CycleBackgroundAlpha
		&& kMenuStyleItems[5].action == MenuStyleAction::CycleBackground
		&& kMenuStyleItems[6].action == MenuStyleAction::CycleTextColor
		&& kMenuStyleItems[7].action == MenuStyleAction::CycleTitleColor
		&& kMenuStyleItems[8].action == MenuStyleAction::CycleFont
		&& kMenuStyleItems[9].action == MenuStyleAction::ToggleForceBind
		&& kMenuStyleItems[10].action == MenuStyleAction::ToggleOutline
		&& kMenuStyleItems[11].action == MenuStyleAction::ToggleKbListSection;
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
inline COLORREF MenuShellUiBgRgb() {
	static const COLORREF kRgb[kUiBgCount] = {
		RGB(32, 32, 36), RGB(0, 0, 0), RGB(18, 38, 88),
		RGB(14, 56, 28), RGB(80, 20, 28), RGB(86, 86, 94)
	};
	const int i = g_uiBg;
	if (i < 0 || i >= kUiBgCount) return kRgb[0];
	return kRgb[i];
}
extern int g_menuFontTall;
extern float g_menuScale;

constexpr int MenuShellRootPageCount() { return MenuRootPageCount(); }
constexpr int MenuShellStylePageCount() { return MenuStylePageCount(); }

bool MenuShellRootKey(int digit);
bool MenuShellStyleKey(int digit);
bool MenuShellDiscoveryRequest(bool newSearch);
bool MenuShellStyleAdjust(int dir);
int MenuShellRootSubForTargetPage(int targetPage);

template <class Line>
void MenuShellRootPaint(Line line, COLORREF cTitle, COLORREF cText, COLORREF cAccent) {
	if (g_menuPage != kMenuPageRoot) return;
	wchar_t buf[192]{};
const int subN = MenuPageSubCount(0);
auto homeFooter = [&]() {
	if (g_menuLayoutDry) {
		MenuNoteTextDesign(14, UiText(UiId::Text_402e6a02, L"[0] 关闭"));
		return;
	}
	const int fy = g_menuFrameDesignH - MenuFooterReserve() + 6;
	const wchar_t* ft = (g_menuSub == 0)
		? UiText(UiId::Text_0485820e, L"[0] 关闭    [/Esc 关闭")
		: UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭");
	SurfText(MenuSx(14), MenuSy(fy), cAccent, ft);
};
const int rh = MenuDesignLineH() + 6;
if (g_menuSub == 0)
	swprintf_s(buf, 192, L"Skeeto  v%s", SKEETO_VERSION_W);
else
	swprintf_s(buf, 192, L"Skeeto (%d/%d)  v%s", g_menuSub + 1, subN, SKEETO_VERSION_W);
wcscat_s(buf, L" --- Make L4D2 yours.");
line(10, cTitle, buf);
const int dividerY = 10 + rh;
if (!g_menuLayoutDry) {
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
	const int y = dividerY + 10 + row * rh;
	if (item->targetPage == kMenuPageCustomHudHub && g_optPauseSampling) {
		swprintf_s(buf, 192, L"%s %s", text, UiText(UiId::HudPausedSuffix, L"（已暂停）"));
		line(y, RGB(255, 205, 72), buf);
	} else {
		line(y, cText, text);
	}
}
if (subN > 1) {
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	if (!g_menuLayoutDry) {
		wchar_t tip[96]{};
		if (g_menuSub <= 0)
			wcsncpy(tip, UiText(UiId::Text_b825dd88, L"→ 下一页（→键）"), 95);
		else if (g_menuSub + 1 < subN)
			wcsncpy(tip, UiText(UiId::CrashGuardHomeNav, L"← 上一页    → 下一页"), 95);
		else
			wcsncpy(tip, UiText(UiId::Text_465c2dbc, L"← 上一页（←键）"), 95);
		tip[95] = 0;
		static unsigned long s_homeTipFont = 0;
		static int s_homeTipFontEpoch = 0;
		const unsigned long useFont = MenuOutlineTipFont(&s_homeTipFont, &s_homeTipFontEpoch);
		const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
		const int tipX = MenuSx(14);
		const int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
		int tipW = SurfTextWFont(useFont, tip);
		int drawX = tipX;
		if (drawX + tipW > tipMaxR)
			drawX = tipMaxR - tipW;
		if (drawX < tipX) drawX = tipX;
		SurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
	}
}
homeFooter();

}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void MenuShellStylePaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cSection, COLORREF cAdjust,
	OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageMenuStyle) return;
	wchar_t buf[192]{};
swprintf_s(buf, 192, UiText(UiId::Text_e519913f, L"菜单样式 (%d/%d)  v%s"), g_menuSub + 1,
	MenuPageSubCount(4), SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
// Row slots and section titles are layout; each row's text, value and notes follow its table action.
static constexpr int kChoiceRowY[kMenuItemsPerPage] = { 48, 92, 136, 156, 212, 232, 252, 272, 292 };
static constexpr int kToggleRowY[kMenuItemsPerPage] = { 72, 136, 168, 200, 232, 264, 296, 328, 360 };
if (g_menuSub == 0) {
	line(68, cSection, UiText(UiId::Text_45346acf, L"—— 布局 ——"));
	line(188, cSection, UiText(UiId::Text_ea3973b9, L"—— 样式 ——"));
}
for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
	const MenuStyleItem* row = MenuStyleItemAt(g_menuSub, digit);
	if (!row) break;
	const int y = g_menuSub == 0 ? kChoiceRowY[digit - 1] : kToggleRowY[digit - 1];
	const wchar_t* format = UiText(row->labelId, row->label);
	int toggle = -1;
	switch (row->action) {
	case MenuStyleAction::SetLanguage:
		swprintf_s(buf, 192, format,
			g_uiLang == 1 ? UiText(UiId::LanguageChinese, L"中文") :
			(g_uiLang == 2 ? UiText(UiId::LanguageEnglish, L"英文") : UiText(UiId::LanguageAuto, L"自动")));
		break;
	case MenuStyleAction::CycleSize: swprintf_s(buf, 192, format, g_uiSizePct); break;
	case MenuStyleAction::CycleAlignX: swprintf_s(buf, 192, format, kUiAlignXNames[g_uiAlignX]); break;
	case MenuStyleAction::CycleAlignY: swprintf_s(buf, 192, format, kUiAlignYNames[g_uiAlignY]); break;
	case MenuStyleAction::CycleBackgroundAlpha: swprintf_s(buf, 192, format, g_uiBgAlpha); break;
	case MenuStyleAction::CycleBackground: swprintf_s(buf, 192, format, kUiBgNames[g_uiBg]); break;
	case MenuStyleAction::CycleTextColor: swprintf_s(buf, 192, format, kUiTextNames[g_uiText]); break;
	case MenuStyleAction::CycleTitleColor: swprintf_s(buf, 192, format, kUiTitleNames[g_uiTitle]); break;
	case MenuStyleAction::CycleFont: swprintf_s(buf, 192, format, g_uiFont); break;
	case MenuStyleAction::ToggleForceBind: toggle = g_optForceMenuBind; break;
	case MenuStyleAction::ToggleOutline: toggle = g_uiOutline != 0; break;
	case MenuStyleAction::ToggleKbListSection: toggle = g_optKbListSection; break;
	default: break;
	}
	if (toggle >= 0) swprintf_s(buf, 192, format, onoff(toggle != 0));
	MenuRenumberItem(buf, _countof(buf), digit);
	line(y, toggle >= 0 ? col(toggle != 0) : MenuChoiceLabel(buf, _countof(buf), digit, cAdjust), buf);
	switch (row->action) {
	case MenuStyleAction::CycleSize:
		line(y + 20, cHint, UiText(UiId::Text_c435498d, L"    在分辨率自适应之后再缩放"));
		break;
	case MenuStyleAction::CycleBackground:
		if (!g_menuLayoutDry) {
			const int tw = SurfTextW(buf);
			const int fh = g_menuFontTall > 0 ? g_menuFontTall : 18;
			const int box = (int)(28 * g_menuScale + 0.5f);
			const int boxH = fh > 8 ? fh - 4 : fh;
			SurfColorSwatch(
				MenuSx(14) + tw + (int)(10 * g_menuScale + 0.5f),
				MenuSy(y) + 2,
				box, boxH, MenuShellUiBgRgb());
		}
		break;
	case MenuStyleAction::ToggleForceBind:
		line(y + 32, cHint, UiText(UiId::Text_90cb0481, L"    开启时首次启动会自动执行 bind [ skeeto_menu；关闭后不再占用 [ 键。仍可使用 skeeto_menu 指令或自行 bind。"));
		break;
	case MenuStyleAction::ToggleKbListSection:
		line(y + 20, RGB(255, 86, 72), UiText(UiId::KbListSectionConflict, L"    与语音表单 MOD 的 kb_act.lst 冲突时，追加项可能不可见。"));
		SurfWrapDesign(y + 50, cHint, UiText(UiId::KbListSectionHint,
			L"    在「选项 > 键盘/鼠标 > 编辑按键」列表里加入 Skeeto 常用指令（小地图导航、TAB 面板、聚光灯夜视仪、隐藏 HUD 等），排在 L4N 分区之后、原版条目之前，不改原版文件。重新打开选项窗口后生效；关闭即移除。"), MenuHintGap());
		break;
	default:
		break;
	}
}
// 与自定义 HUD 分页保持一致：只在绘制阶段创建一次大红提示字体。
if (MenuPageSubCount(4) > 1) {
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	if (!g_menuLayoutDry) {
		const wchar_t* tip = (g_menuSub <= 0)
			? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）") : UiText(UiId::Text_465c2dbc, L"← 上一页（←键）");
		static unsigned long s_styleTipFont = 0;
		static int s_styleTipFontEpoch = 0;
		const unsigned long useFont = MenuOutlineTipFont(&s_styleTipFont, &s_styleTipFontEpoch);
		const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
		const int tipX = MenuSx(14);
		const int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
		const int tipW = SurfTextWFont(useFont, tip);
		int drawX = tipX;
		if (drawX + tipW > tipMaxR) drawX = tipMaxR - tipW;
		if (drawX < tipX) drawX = tipX;
		SurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
	}
}
footerNav();

}
