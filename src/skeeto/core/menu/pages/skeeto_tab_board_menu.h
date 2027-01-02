#pragma once
#include "shared/ui_ids/statistics.generated.h"
#include "menu/shell/skeeto_menu_pages.h"

#include "panels/skeeto_panel_draw.h"
#include "tab/skeeto_tab_input.h"
enum class TabBoardMenuAction : unsigned char {
	Toggle, AdjustScale, OpenStyle, ToggleSiStatus, CycleMaxRows, ToggleResScale, RestoreTab, BindTabSkeeto,
	BindTabVanilla, TogglePrimary, ToggleSecondary,
};
struct TabBoardMenuItem { TabBoardMenuAction action; UiToken label; const wchar_t* chinese; int targetPage; const char* binding; };
inline constexpr TabBoardMenuItem kTabBoardMenuItems[] = {
	{TabBoardMenuAction::Toggle, UiId::TabBoardToggle, L"[1] TAB 计分面板 HUD %s", -1, nullptr},
	{TabBoardMenuAction::AdjustScale, UiId::TabBoardScaleRow, L"[2] 整体大小 【%d%%】", -1, nullptr},
	{TabBoardMenuAction::OpenStyle, UiId::PanelStyleEntry, L"[%d] 面板样式 【进入设置】", kMenuPageTabBoardStyle, nullptr},
	{TabBoardMenuAction::ToggleSiStatus, UiId::TabBoardSiStatusRow, L"[4] 显示特感状态 %s", -1, nullptr},
	{TabBoardMenuAction::CycleMaxRows, UiId::TabBoardMaxRowsRow, L"[5] 最大显示人数 【%d】", -1, nullptr},
	{TabBoardMenuAction::ToggleResScale, UiId::TabBoardResScaleRow, L"[6] 分辨率自适应 %s", -1, nullptr},
	{TabBoardMenuAction::RestoreTab, UiId::TabBoardRestoreTab, L"[7] 恢复 TAB 为原版计分板", -1, "+showscores"},
	{TabBoardMenuAction::BindTabSkeeto, UiId::TabBoardBindTab, L"[8] TAB 单击 Skeeto、双击原版", -1, "+skeeto_tab"},
	{TabBoardMenuAction::BindTabVanilla, UiId::TabBoardBindVanillaTab, L"[9] TAB 单击原版、双击 Skeeto", -1, "+skeeto_tab_vanilla"},
	{TabBoardMenuAction::TogglePrimary, UiId::TabBoardShowPrimary, L"[1] 显示主武器和弹药 %s", -1, nullptr},
	{TabBoardMenuAction::ToggleSecondary, UiId::TabBoardShowSecondary, L"[2] 显示副武器 %s", -1, nullptr},
};

struct PanelStyleMenuItem {
	PanelStyleMenuAction action;
	bool choice;
};
inline bool PanelStyleRowEnabled(PanelStyleMenuAction action, PanelTheme theme) {
	switch (action) {
	case PanelStyleMenuAction::Background:
	case PanelStyleMenuAction::Accent:
	case PanelStyleMenuAction::Text: return theme == PanelTheme::Classic;
	case PanelStyleMenuAction::Motion: return theme != PanelTheme::Classic;
	default: return true;
	}
}
inline constexpr PanelStyleMenuItem kPanelStyleMenuItems[] = {
	{PanelStyleMenuAction::Theme, true}, {PanelStyleMenuAction::Motion, false},
	{PanelStyleMenuAction::Alpha, true}, {PanelStyleMenuAction::Border, true},
	{PanelStyleMenuAction::Zebra, false}, {PanelStyleMenuAction::Background, true},
	{PanelStyleMenuAction::Accent, true}, {PanelStyleMenuAction::Text, true},
	{PanelStyleMenuAction::Reset, false},
};

enum class ChapStatsMenuAction : unsigned char {
	ToggleEnabled, ToggleScore, CycleLayout, OpenScoreHud, OpenStyle, OpenSize, OpenDisplay, CyclePageDuration,
};
struct ChapStatsMenuItem { ChapStatsMenuAction action; UiToken label; const wchar_t* chinese; int targetPage; };
inline constexpr ChapStatsMenuItem kChapStatsMenuItems[] = {
	{ChapStatsMenuAction::ToggleEnabled, UiId::ChapStatsToggle, L"[1] 章节结算面板 HUD %s", -1},
	{ChapStatsMenuAction::ToggleScore, UiId::ChapStatsScoreRow, L"[2] 评分系统 %s", -1},
	{ChapStatsMenuAction::CycleLayout, UiId::ChapStatsLayoutRow, L"[3] 排版 【%s】", -1},
	{ChapStatsMenuAction::OpenScoreHud, UiId::ChapStatsScoreHudEntry, L"[4] 评分变化 HUD 【进入设置】", kMenuPageChapStatsScoreHud},
	{ChapStatsMenuAction::OpenStyle, UiId::PanelStyleEntry, L"[%d] 面板样式 【进入设置】", kMenuPageChapStatsStyle},
	{ChapStatsMenuAction::OpenSize, UiId::ChapStatsSizeEntry, L"[6] 整体大小与分辨率自适应 【进入设置】", kMenuPageChapStatsSize},
	{ChapStatsMenuAction::OpenDisplay, UiId::ChapStatsDisplayEntry, L"[7] 统计页、显示人数与过图显示 【进入设置】", kMenuPageChapStatsDisplay},
	{ChapStatsMenuAction::CyclePageDuration, UiId::ChapStatsPageSecRow, L"[8] 轮播时长 【%d 秒】", -1},
};

enum class ChapStatsSizeMenuAction : unsigned char { AdjustScale, ToggleResolutionScale };
struct ChapStatsSizeMenuItem { ChapStatsSizeMenuAction action; UiToken label; const wchar_t* chinese; };
inline constexpr ChapStatsSizeMenuItem kChapStatsSizeMenuItems[] = {
	{ChapStatsSizeMenuAction::AdjustScale, UiId::ChapStatsScaleRow, L"[1] 整体大小 【%d%%】  `-`/`=`"},
	{ChapStatsSizeMenuAction::ToggleResolutionScale, UiId::ChapStatsResScaleRow, L"[2] 分辨率自适应 %s"},
};

enum class ChapStatsDisplayMenuAction : unsigned char {
	CycleRows, CycleView, ToggleOverview, ToggleKills, ToggleDamage,
	ToggleSpecialInfected, ToggleTeam, ToggleSpecial,
};
struct ChapStatsDisplayMenuItem { ChapStatsDisplayMenuAction action; UiToken label; const wchar_t* chinese; };
inline constexpr ChapStatsDisplayMenuItem kChapStatsDisplayMenuItems[] = {
	{ChapStatsDisplayMenuAction::CycleRows, UiId::ChapStatsRowsRow, L"[1] 显示人数 【%d】"},
	{ChapStatsDisplayMenuAction::CycleView, UiId::ChapStatsViewRow, L"[2] 过图显示 【%s】"},
	{ChapStatsDisplayMenuAction::ToggleOverview, UiId::ChapStatsOverviewRow, L"[3] 评分总览页 %s"},
	{ChapStatsDisplayMenuAction::ToggleKills, UiId::ChapStatsKillsRow, L"[4] 击杀与爆头页 %s"},
	{ChapStatsDisplayMenuAction::ToggleDamage, UiId::ChapStatsDmgRow, L"[5] Tank/Witch伤害贡献页 %s"},
	{ChapStatsDisplayMenuAction::ToggleSpecialInfected, UiId::ChapStatsSiRow, L"[6] 特感细分页 %s"},
	{ChapStatsDisplayMenuAction::ToggleTeam, UiId::ChapStatsTeamRow, L"[7] 团队贡献页 %s"},
	{ChapStatsDisplayMenuAction::ToggleSpecial, UiId::ChapStatsSpecDisplayRow, L"[8] 特殊操作页 %s"},
};

enum class ChapStatsScoreHudMenuAction : unsigned char { ToggleEnabled, AdjustScale, ResetPosition };
struct ChapStatsScoreHudMenuItem { ChapStatsScoreHudMenuAction action; UiToken label; const wchar_t* chinese; };
inline constexpr ChapStatsScoreHudMenuItem kChapStatsScoreHudMenuItems[] = {
	{ChapStatsScoreHudMenuAction::ToggleEnabled, UiId::ChapStatsScoreHudToggle, L"[1] 评分变化 HUD %s"},
	{ChapStatsScoreHudMenuAction::AdjustScale, UiId::ChapStatsScoreHudScaleRow, L"[2] 整体大小 【%d%%】  `-`/`=`"},
	{ChapStatsScoreHudMenuAction::ResetPosition, UiId::ChapStatsScoreHudReset, L"[3] 复位位置（原始位置）"},
};

inline bool TabBoardHubMenuPage(int page) {
	return page == kMenuPageTabBoard || page == kMenuPageTabBoardStyle
		|| page == kMenuPageChapStats || page == kMenuPageChapStatsStyle
		|| page == kMenuPageChapStatsSize || page == kMenuPageChapStatsDisplay
		|| page == kMenuPageChapStatsScoreHud;
}

bool TabBoardHubMenuKey(int digit);
bool TabBoardHubMenuAdjust(int direction);

struct MenuPagePaint;
void TabBoardHubMenuPaint(MenuPagePaint& ui);
