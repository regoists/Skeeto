#pragma once

// CF 生化/挑战击杀反馈独立页面：沿用旧 2.2.23-1 的 18 项 2 页布局。
#include "menu/shell/skeeto_menu_page.h"
#include "shared/ui_ids/feedback.generated.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"
#include <algorithm>

enum class CfFeedbackMenuAction : unsigned char {
	Enabled, Mode, Scope,
	BioStarSize, BioFlight, ChallengeStarSize, ChallengeFlight,
	SideSize, SideX, SideY, EnergySize, EnergyX, EnergyY,
	BadgeSize, BadgeX, BadgeY, Defense, Preview, Reset,
};
struct CfFeedbackMenuItem {
	UiToken id;
	const wchar_t* text;
	CfFeedbackMenuAction action;
};
static constexpr CfFeedbackMenuItem kCfFeedbackMenuItems[] = {
	{UiId::CfHudEnabled,          L"[1] 生化／挑战反馈 %s",      CfFeedbackMenuAction::Enabled},
	{UiId::CfHudMode,             L"[2] 反馈模式 【%s】",        CfFeedbackMenuAction::Mode},
	{UiId::CfHudDefense,          L"[3] 防化服提示 【%s】",      CfFeedbackMenuAction::Defense},
	{UiId::CfHudScope,            L"[4] 生效目标 【%s】",        CfFeedbackMenuAction::Scope},
	{UiId::CfHudStarSize,         L"[3] 生化星点大小 【%d%%】",  CfFeedbackMenuAction::BioStarSize},
	{UiId::CfHudFlight,           L"[4] 生化飞行速度 【%d%%】",  CfFeedbackMenuAction::BioFlight},
	{UiId::CfHudChallengeStarSize,L"[5] 挑战星点大小 【%d%%】",  CfFeedbackMenuAction::ChallengeStarSize},
	{UiId::CfHudChallengeFlight,  L"[6] 挑战飞行速度 【%d%%】",  CfFeedbackMenuAction::ChallengeFlight},
	{UiId::CfHudSideSize,         L"[7] 右侧爆分大小 【%d%%】",  CfFeedbackMenuAction::SideSize},
	{UiId::CfHudSideX,            L"[8] 右侧爆分横向 【%d%%】",  CfFeedbackMenuAction::SideX},
	{UiId::CfHudSideY,            L"[9] 右侧爆分纵向 【%d%%】",  CfFeedbackMenuAction::SideY},
	{UiId::CfHudEnergySize,       L"[1] 能量槽大小 【%d%%】",    CfFeedbackMenuAction::EnergySize},
	{UiId::CfHudEnergyX,          L"[2] 能量槽横向 【%d%%】",    CfFeedbackMenuAction::EnergyX},
	{UiId::CfHudEnergyY,          L"[3] 能量槽纵向 【%d%%】",    CfFeedbackMenuAction::EnergyY},
	{UiId::CfHudBadgeSize,        L"[4] 千伤徽章大小 【%d%%】",  CfFeedbackMenuAction::BadgeSize},
	{UiId::CfHudBadgeX,           L"[5] 千伤徽章横向 【%d%%】",  CfFeedbackMenuAction::BadgeX},
	{UiId::CfHudBadgeY,           L"[6] 千伤徽章纵向 【%d%%】",  CfFeedbackMenuAction::BadgeY},
	{UiId::CfHudPreview,          L"[8] 预览位置与动画",         CfFeedbackMenuAction::Preview},
	{UiId::CfHudReset,            L"[9] 重置 CF HUD 布局",       CfFeedbackMenuAction::Reset},
};
static_assert((18 + kMenuItemsPerPage - 1) / kMenuItemsPerPage == 2, "CF feedback menu must be 2 pages");

// Only switches and explicit actions run immediately.
static constexpr bool CfFeedbackImmediateAction(CfFeedbackMenuAction action) {
	return action == CfFeedbackMenuAction::Enabled
		|| action == CfFeedbackMenuAction::Mode
		|| action == CfFeedbackMenuAction::Defense
		|| action == CfFeedbackMenuAction::Preview
		|| action == CfFeedbackMenuAction::Reset;
}
static const CfFeedbackMenuItem* CfFeedbackMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kCfFeedbackMenuItems, subpage, digit);
}
// 位置字段（横向/纵向）步长 1、范围 0-100；大小/速度字段步长 5、范围 30-250。
static bool CfFeedbackIsPosition(CfFeedbackMenuAction action) {
	return action == CfFeedbackMenuAction::SideX || action == CfFeedbackMenuAction::SideY
		|| action == CfFeedbackMenuAction::EnergyX || action == CfFeedbackMenuAction::EnergyY
		|| action == CfFeedbackMenuAction::BadgeX || action == CfFeedbackMenuAction::BadgeY;
}
static int* CfFeedbackValuePtr(CfFeedbackMenuAction action) {
	switch (action) {
	case CfFeedbackMenuAction::BioStarSize: return &g_cfBioStarSize;
	case CfFeedbackMenuAction::BioFlight: return &g_cfBioFlightSpeed;
	case CfFeedbackMenuAction::ChallengeStarSize: return &g_cfChallengeStarSize;
	case CfFeedbackMenuAction::ChallengeFlight: return &g_cfChallengeFlightSpeed;
	case CfFeedbackMenuAction::SideSize: return &g_cfSideSize;
	case CfFeedbackMenuAction::SideX: return &g_cfSideX;
	case CfFeedbackMenuAction::SideY: return &g_cfSideY;
	case CfFeedbackMenuAction::EnergySize: return &g_cfEnergySize;
	case CfFeedbackMenuAction::EnergyX: return &g_cfEnergyX;
	case CfFeedbackMenuAction::EnergyY: return &g_cfEnergyY;
	case CfFeedbackMenuAction::BadgeSize: return &g_cfBadgeSize;
	case CfFeedbackMenuAction::BadgeX: return &g_cfBadgeX;
	case CfFeedbackMenuAction::BadgeY: return &g_cfBadgeY;
	default: return nullptr;
	}
}

bool CfFeedbackMenuKey(int digit);
bool CfFeedbackMenuAdjust(int dir);

struct MenuPagePaint;
void CfFeedbackMenuPaint(MenuPagePaint& ui);
