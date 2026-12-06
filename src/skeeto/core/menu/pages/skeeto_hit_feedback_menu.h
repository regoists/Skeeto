#pragma once
#include "clientux/combat/skeeto_hit_feedback_externs.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "settings/skeeto_clientux_settings.h"
#include "menu/shell/skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include "bus/skeeto_proxy_bridge.h"
#include "platform/skeeto_style.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include <Windows.h>

enum class HitFeedbackMenuAction : unsigned char {
	ToggleParticlePlatform,
	ToggleSound,
	ToggleIcon,
	CycleHitMode,
	CycleStreakWindow,
	CycleCommonStyle,
	CycleSpecialStyle,
	ToggleSpecialVisual,
	ToggleSpecialSound,
	ToggleSpecialKill,
	ToggleFriendlyFire,
	AdjustVolume,
	CycleJsonLimit,
	CycleParticleManifestLimit,
	CycleBossHitTrigger,
	ToggleBloodSplat,
	ToggleWorkshopRecovery,
	ToggleHeadHit,
	OpenFeedbackPicker,
	OpenCfFeedback,
};
struct HitFeedbackMenuItem {
	UiId labelId;
	const wchar_t* label;
	UiId alternateLabelId;
	const wchar_t* alternateLabel;
	HitFeedbackMenuAction action;
	bool hasAlternateLabel;
};
inline constexpr HitFeedbackMenuItem kHitFeedbackMenuItems[] = {
	{UiId::Text_952b51df, L"[1] Skeeto粒子平台 %s", UiId::Text_f1a46dad, L"[1] Skeeto粒子平台 本次%s  默认%s", HitFeedbackMenuAction::ToggleParticlePlatform, true},
	{UiId::Text_883bd372, L"[2] 总音效开关 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleSound, false},
	{UiId::Text_17738d49, L"[3] 总画面开关 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleIcon, false},
	{UiId::Text_5e274d23, L"[4] 连杀规则 【%d秒窗口，最高档保持】", UiId::Text_2354993e, L"[4] 连杀规则 【默认循环】", HitFeedbackMenuAction::CycleStreakWindow, true},
	{UiId::Text_b392dd20, L"[5] 普感素材包 【%s】", UiId{}, L"", HitFeedbackMenuAction::CycleCommonStyle, false},
	{UiId::Text_1f0cd1ec, L"[6] 特感素材包 【%s】", UiId{}, L"", HitFeedbackMenuAction::CycleSpecialStyle, false},
	{UiId::Text_dcafede6, L"[7] 特感画面 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleSpecialVisual, false},
	{UiId::Text_d55e1d44, L"[8] 特感音效 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleSpecialSound, false},
	{UiId::Text_f471ee0e, L"[9] 特殊击杀反馈 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleSpecialKill, false},
	{UiId::Text_40ba58f1, L"[1] 击中反馈(hit)单独开关 %s", UiId{}, L"", HitFeedbackMenuAction::CycleHitMode, false},
	{UiId::FeedbackHeadHit, L"[2] 命中头部反馈 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleHeadHit, false},
	{UiId::BossHitTrigger, L"[3] Tank/Witch Hit 触发 【%s】", UiId{}, L"", HitFeedbackMenuAction::CycleBossHitTrigger, false},
	{UiId::BloodSplat, L"[4] 命中触发血肉音效 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleBloodSplat, false},
	{UiId::Text_bb642853, L"[5] 友伤反馈 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleFriendlyFire, false},
	{UiId::Text_2e13bda0, L"[6] 反馈音量 【%d%%】", UiId{}, L"", HitFeedbackMenuAction::AdjustVolume, false},
	{UiId::FeedbackJsonLimit, L"[7] JSON 数量上限 【%d 套】", UiId{}, L"", HitFeedbackMenuAction::CycleJsonLimit, false},
	{UiId::ParticleManifestLimit, L"[8] 粒子清单上限 【%d 个】", UiId{}, L"", HitFeedbackMenuAction::CycleParticleManifestLimit, false},
	{UiId::FeedbackWorkshopRecovery, L"[9] 工坊素材延迟加载补救 %s", UiId{}, L"", HitFeedbackMenuAction::ToggleWorkshopRecovery, false},
	{UiId::FeedbackPickerEnter, L"[1] 自由组合（独立图标/配音选择） 【进入】", UiId{}, L"", HitFeedbackMenuAction::OpenFeedbackPicker, false},
	{UiId::CfHudEntry, L"[2] CF 生化 / 挑战反馈 【进入设置】", UiId{}, L"", HitFeedbackMenuAction::OpenCfFeedback, false},
};
constexpr int HitFeedbackMenuItemCount() {
	return static_cast<int>(sizeof(kHitFeedbackMenuItems) / sizeof(kHitFeedbackMenuItems[0]));
}
int HitFeedbackMenuPageCount();
constexpr bool HitFeedbackMenuItemsValid() {
	for (int i = 0; i < HitFeedbackMenuItemCount(); ++i) {
		const HitFeedbackMenuItem& item = kHitFeedbackMenuItems[i];
		if (item.hasAlternateLabel != (item.alternateLabelId != UiId{})) return false;
	}
	return HitFeedbackMenuItemCount() == 20
		&& (HitFeedbackMenuItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage == 3
		&& kHitFeedbackMenuItems[0].action == HitFeedbackMenuAction::ToggleParticlePlatform
		&& kHitFeedbackMenuItems[10].action == HitFeedbackMenuAction::ToggleHeadHit
		&& kHitFeedbackMenuItems[14].action == HitFeedbackMenuAction::AdjustVolume
		&& kHitFeedbackMenuItems[17].action == HitFeedbackMenuAction::ToggleWorkshopRecovery
		&& kHitFeedbackMenuItems[18].action == HitFeedbackMenuAction::OpenFeedbackPicker
		&& kHitFeedbackMenuItems[19].action == HitFeedbackMenuAction::OpenCfFeedback;
}
static_assert(HitFeedbackMenuItemsValid(), "hit feedback menu order or pagination needs review");

inline const HitFeedbackMenuItem* HitFeedbackMenuItemAt(int subpage, int digit) {
	if (subpage < 0 || digit < 1 || digit > kMenuItemsPerPage) return nullptr;
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return index >= 0 && index < HitFeedbackMenuItemCount() ? &kHitFeedbackMenuItems[index] : nullptr;
}
inline const wchar_t* HitFeedbackMenuLabel(int subpage, int digit, bool alternate = false) {
	const HitFeedbackMenuItem* item = HitFeedbackMenuItemAt(subpage, digit);
	if (!item) return L"";
	if (alternate && item->hasAlternateLabel)
		return UiText(item->alternateLabelId, item->alternateLabel);
	return UiText(item->labelId, item->label);
}

bool HitFeedbackMenuKey(int digit);
bool HitFeedbackMenuAdjust(int dir);

// Paint body is large; see skeeto_hit_feedback_menu_paint.inl included below.
#include "menu/pages/skeeto_hit_feedback_menu_paint.inl"