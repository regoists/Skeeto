#pragma once
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "shared/ui_ids/menu.generated.h"
#include <algorithm>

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

struct MenuPagePaint;
void MenuShellRootPaint(MenuPagePaint& ui);
void MenuShellStylePaint(MenuPagePaint& ui);
