#pragma once

#include <cstddef>
#include "shared/skeeto_client_perf_types.h"
#include "menu/shell/skeeto_menu_page.h"
#include "shared/ui_ids/team.generated.h"

void SurvivorGlowDescribeW(int character, wchar_t* out, size_t cap);
void GlowStateDescribeW(int kind, wchar_t* out, size_t cap);

enum class SurvivorGlowMenuAction : unsigned char {
	SelectSurvivor,
	ToggleAlways,
	SelectBrightness,
	SelectBlur,
	ResetRenderValues,
	SelectStateColor,
	ResetStateColors,
};
struct SurvivorGlowMenuItem {
	UiToken labelId;
	const wchar_t* label;
	SurvivorGlowMenuAction action;
	int valueIndex;
};
inline constexpr SurvivorGlowMenuItem kSurvivorGlowMenuItems[] = {
	{UiId::Text_13a3f87f, L"Nick 尼克", SurvivorGlowMenuAction::SelectSurvivor, 0},
	{UiId::Text_fb8ee8a6, L"Rochelle 罗谢尔", SurvivorGlowMenuAction::SelectSurvivor, 1},
	{UiId::Text_2db167d6, L"Coach 教练", SurvivorGlowMenuAction::SelectSurvivor, 2},
	{UiId::Text_979c5712, L"Ellis 艾利斯", SurvivorGlowMenuAction::SelectSurvivor, 3},
	{UiId::Text_5ee06449, L"Bill 比尔", SurvivorGlowMenuAction::SelectSurvivor, 4},
	{UiId::Text_efe5ac5b, L"Zoey 佐伊", SurvivorGlowMenuAction::SelectSurvivor, 5},
	{UiId::Text_960267f2, L"Francis 弗朗西斯", SurvivorGlowMenuAction::SelectSurvivor, 6},
	{UiId::Text_1c33624d, L"Louis 路易斯", SurvivorGlowMenuAction::SelectSurvivor, 7},
	{UiId::Text_a44ae3aa, L"[9] 常驻显示队友描边 %s", SurvivorGlowMenuAction::ToggleAlways, -1},
	{UiId::Text_0dbfc110, L"[1] %s描边亮度 【%d%%】", SurvivorGlowMenuAction::SelectBrightness, 0},
	{UiId::Text_097ea996, L"[2] %s描边柔化范围 【%d%%】", SurvivorGlowMenuAction::SelectBlur, 1},
	{UiId::Text_9ff5f540, L"[3] 两项恢复 100% 原值", SurvivorGlowMenuAction::ResetRenderValues, -1},
	{UiId::Text_7a6f89c0, L"被胆汁影响的感染者", SurvivorGlowMenuAction::SelectStateColor, 0},
	{UiId::Text_4adf48f8, L"近处物品", SurvivorGlowMenuAction::SelectStateColor, 1},
	{UiId::Text_192eeff5, L"被胆汁影响的生还者", SurvivorGlowMenuAction::SelectStateColor, 2},
	{UiId::Text_814b05ff, L"远处物品", SurvivorGlowMenuAction::SelectStateColor, 3},
	{UiId::Text_0548bbb1, L"危急生命状态生还者", SurvivorGlowMenuAction::SelectStateColor, 4},
	{UiId::Text_524074ac, L"[9] 五项颜色全部恢复启用前原值", SurvivorGlowMenuAction::ResetStateColors, -1},
};
inline constexpr int SurvivorGlowMenuItemCount() {
	return static_cast<int>(sizeof(kSurvivorGlowMenuItems) / sizeof(kSurvivorGlowMenuItems[0]));
}
inline constexpr int SurvivorGlowMenuPageCount() {
	return (SurvivorGlowMenuItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}
inline constexpr bool SurvivorGlowMenuItemsValid() {
	if (SurvivorGlowMenuItemCount() != 18 || SurvivorGlowMenuPageCount() != 2) return false;
	int survivors = 0, states = 0, brightness = 0, blur = 0;
	for (int i = 0; i < SurvivorGlowMenuItemCount(); ++i) {
		const SurvivorGlowMenuItem& item = kSurvivorGlowMenuItems[i];
		if (item.action == SurvivorGlowMenuAction::SelectSurvivor) {
			if (item.valueIndex < 0 || item.valueIndex >= 8) return false;
			++survivors;
		} else if (item.action == SurvivorGlowMenuAction::SelectStateColor) {
			if (item.valueIndex < 0 || item.valueIndex >= kGlowStateCvarCount) return false;
			++states;
		} else if (item.action == SurvivorGlowMenuAction::SelectBrightness) {
			if (item.valueIndex != 0) return false;
			++brightness;
		} else if (item.action == SurvivorGlowMenuAction::SelectBlur) {
			if (item.valueIndex != 1) return false;
			++blur;
		}
	}
	return survivors == 8 && states == kGlowStateCvarCount && brightness == 1 && blur == 1;
}
static_assert(SurvivorGlowMenuItemsValid(), "survivor glow menu order or pagination needs review");
inline const SurvivorGlowMenuItem* SurvivorGlowMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kSurvivorGlowMenuItems, subpage, digit);
}
inline bool SurvivorGlowMenuCharacterPage(int subpage) {
	const SurvivorGlowMenuItem* first = SurvivorGlowMenuItemAt(subpage, 1);
	return first && first->action == SurvivorGlowMenuAction::SelectSurvivor;
}

struct MenuPagePaint;
void SurvivorGlowMenuPaint(MenuPagePaint& ui);

bool SurvivorGlowMenuKey(int digit);
bool SurvivorGlowMenuAdjust(int dir);