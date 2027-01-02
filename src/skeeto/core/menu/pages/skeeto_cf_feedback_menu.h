#pragma once

#include "menu/shell/skeeto_menu_page.h"
#include "shared/ui_ids/feedback.generated.h"
#include "settings/skeeto_cf_feedback_settings.h"

enum class CfFeedbackMenuAction : unsigned char {
	Enabled, Mode, Scope, Layout, Defense, Preview, Reset,
};
struct CfFeedbackMenuItem {
	UiToken id;
	const wchar_t* text;
	CfFeedbackMenuAction action;
	CfLayoutField field = nullptr;
};
inline constexpr CfFeedbackMenuItem kCfFeedbackMenuItems[] = {
	{UiId::CfHudEnabled,          L"[1] 生化／挑战反馈 %s",      CfFeedbackMenuAction::Enabled},
	{UiId::CfHudMode,             L"[2] 反馈模式 【%s】",        CfFeedbackMenuAction::Mode},
	{UiId::CfHudDefense,          L"[3] 防化服提示 【%s】",      CfFeedbackMenuAction::Defense},
	{UiId::CfHudScope,            L"[4] 生效目标 【%s】",        CfFeedbackMenuAction::Scope},
	{UiId::CfHudStarSize,         L"[3] 生化星点大小 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::bioStarSize},
	{UiId::CfHudFlight,           L"[4] 生化飞行速度 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::bioFlightSpeed},
	{UiId::CfHudChallengeStarSize,L"[5] 挑战星点大小 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::challengeStarSize},
	{UiId::CfHudChallengeFlight,  L"[6] 挑战飞行速度 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::challengeFlightSpeed},
	{UiId::CfHudSideSize,         L"[7] 右侧爆分大小 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::sideSize},
	{UiId::CfHudSideX,            L"[8] 右侧爆分横向 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::sideX},
	{UiId::CfHudSideY,            L"[9] 右侧爆分纵向 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::sideY},
	{UiId::CfHudEnergySize,       L"[1] 能量槽大小 【%d%%】",    CfFeedbackMenuAction::Layout, &CfFeedbackLayout::energySize},
	{UiId::CfHudEnergyX,          L"[2] 能量槽横向 【%d%%】",    CfFeedbackMenuAction::Layout, &CfFeedbackLayout::energyX},
	{UiId::CfHudEnergyY,          L"[3] 能量槽纵向 【%d%%】",    CfFeedbackMenuAction::Layout, &CfFeedbackLayout::energyY},
	{UiId::CfHudBadgeSize,        L"[4] 千伤徽章大小 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::badgeSize},
	{UiId::CfHudBadgeX,           L"[5] 千伤徽章横向 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::badgeX},
	{UiId::CfHudBadgeY,           L"[6] 千伤徽章纵向 【%d%%】",  CfFeedbackMenuAction::Layout, &CfFeedbackLayout::badgeY},
	{UiId::CfHudPreview,          L"[8] 预览位置与动画",         CfFeedbackMenuAction::Preview},
	{UiId::CfHudReset,            L"[9] 重置 CF HUD 布局",       CfFeedbackMenuAction::Reset},
};

bool CfFeedbackMenuKey(int digit);
bool CfFeedbackMenuAdjust(int dir);

struct MenuPagePaint;
void CfFeedbackMenuPaint(MenuPagePaint& ui);
