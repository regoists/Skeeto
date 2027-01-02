#pragma once
#include "shared/ui_ids/listen.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_page.h"

enum class LocalCharacterHubMenuAction : unsigned char { ToggleCharChange, OpenPick };
struct LocalCharacterHubMenuItem { LocalCharacterHubMenuAction action; };
inline constexpr LocalCharacterHubMenuItem kLocalCharacterHubMenuItems[] = {
	{LocalCharacterHubMenuAction::ToggleCharChange}, {LocalCharacterHubMenuAction::OpenPick},
};

enum class LocalDebugMenuAction : unsigned char {
	ToggleNoise,
	ToggleSpawnAreas,
	ToggleHitboxes,
	ToggleFootsteps,
	ToggleInferno,
	ToggleChainsaw,
	ToggleMeleeSwing,
	ToggleShowSwings,
	ToggleExplosiveRadius,
	ToggleTongue,
	ToggleTankRock,
	ToggleVomit,
};
struct LocalDebugMenuItem {
	UiToken labelId;
	const wchar_t* label;
	UiToken disabledLabelId;
	const wchar_t* disabledLabel;
	LocalDebugMenuAction action;
};
inline constexpr LocalDebugMenuItem kLocalDebugMenuItems[] = {
	{UiId::Text_ae9c33a3, L"显示玩家噪声等级", UiToken{}, L"", LocalDebugMenuAction::ToggleNoise},
	{UiId::Text_534e0aac, L"显示特感可生成区域", UiToken{}, L"", LocalDebugMenuAction::ToggleSpawnAreas},
	{UiId::Text_8d17363c, L"显示准星所指实体碰撞箱", UiToken{}, L"", LocalDebugMenuAction::ToggleHitboxes},
	{UiId::Text_f3232cb3, L"[4] 显示生还与特感移动路线 【%s】", UiId::Text_99a3a9e6, L"[4] 显示生还与特感移动路线 【关】", LocalDebugMenuAction::ToggleFootsteps},
	{UiId::Text_5d989f75, L"显示地面危险区域碰撞箱（火焰/胆汁等）", UiToken{}, L"", LocalDebugMenuAction::ToggleInferno},
	{UiId::Text_9fb8893c, L"显示电锯调试信息", UiToken{}, L"", LocalDebugMenuAction::ToggleChainsaw},
	{UiId::Text_2c0e5c0b, L"显示近战轨迹线", UiToken{}, L"", LocalDebugMenuAction::ToggleMeleeSwing},
	{UiId::Text_68edbde5, L"显示推击与特感爪击判定线", UiToken{}, L"", LocalDebugMenuAction::ToggleShowSwings},
	{UiId::Text_a0275a62, L"显示高爆弹药爆炸范围", UiToken{}, L"", LocalDebugMenuAction::ToggleExplosiveRadius},
	{UiId::Text_4f6f31c8, L"显示舌头判定调试", UiToken{}, L"", LocalDebugMenuAction::ToggleTongue},
	{UiId::Text_4a10cb8f, L"显示Tank石头飞行轨迹线", UiToken{}, L"", LocalDebugMenuAction::ToggleTankRock},
	{UiId::Text_3ff9ef59, L"显示呕吐判定调试（极其容易掉帧）", UiToken{}, L"", LocalDebugMenuAction::ToggleVomit},
};
inline constexpr int LocalDebugMenuItemCount() {
	return static_cast<int>(sizeof(kLocalDebugMenuItems) / sizeof(kLocalDebugMenuItems[0]));
}
inline constexpr int LocalDebugMenuPageCount() {
	return (LocalDebugMenuItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}
inline constexpr bool LocalDebugMenuItemsValid() {
	for (int i = 0; i < LocalDebugMenuItemCount(); ++i) {
		const LocalDebugMenuItem& item = kLocalDebugMenuItems[i];
		const bool hasDisabledLabel = item.action == LocalDebugMenuAction::ToggleFootsteps;
		if (hasDisabledLabel != (item.disabledLabelId != UiToken{})) return false;
	}
	return LocalDebugMenuItemCount() == 12 && LocalDebugMenuPageCount() == 2;
}
static_assert(LocalDebugMenuItemsValid(), "local debug Cvar menu order or pagination needs review");
inline const LocalDebugMenuItem* LocalDebugMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kLocalDebugMenuItems, subpage, digit);
}

enum class LocalListenMenuAction : unsigned char {
	CycleTick,
	CycleNextbotRate,
	ToggleAllowZeroLerp,
	CycleLerp,
	ToggleSoloIdle,
	ToggleNoIdleDelay,
	CycleAirAcceleration,
	OpenCharacterSettings,
	OpenDebugCvars,
	OpenBugTool,
	OpenListenDirector,
	ToggleNoDamageSlow,
	ToggleNoFall,
	ToggleMeleeScriptTiming,
	TogglePausable,
	OpenSlots,
	ToggleBlockSmoker,
	OpenMacros,
	ToggleTongueDodge,
};
struct LocalListenMenuItem { LocalListenMenuAction action; int targetPage; };
inline constexpr LocalListenMenuItem kLocalListenMenuItems[] = {
	{LocalListenMenuAction::CycleTick},
	{LocalListenMenuAction::CycleNextbotRate},
	{LocalListenMenuAction::ToggleAllowZeroLerp},
	{LocalListenMenuAction::CycleLerp},
	{LocalListenMenuAction::ToggleSoloIdle},
	{LocalListenMenuAction::ToggleNoIdleDelay},
	{LocalListenMenuAction::CycleAirAcceleration},
	{LocalListenMenuAction::OpenCharacterSettings},
	{LocalListenMenuAction::OpenDebugCvars},
	{LocalListenMenuAction::OpenBugTool},
	{LocalListenMenuAction::OpenListenDirector},
	{LocalListenMenuAction::ToggleNoFall},
	{LocalListenMenuAction::ToggleNoDamageSlow},
	{LocalListenMenuAction::ToggleMeleeScriptTiming},
	{LocalListenMenuAction::TogglePausable},
	{LocalListenMenuAction::OpenSlots, kMenuPageLocalSlots},
	{LocalListenMenuAction::ToggleBlockSmoker},
	{LocalListenMenuAction::OpenMacros, kMenuPageMacros},
	{LocalListenMenuAction::ToggleTongueDodge},
};

constexpr int LocalListenSubForTarget(int target) {
	for (int i = 0; i < static_cast<int>(_countof(kLocalListenMenuItems)); ++i)
		if (kLocalListenMenuItems[i].targetPage == target) return i / kMenuItemsPerPage;
	return 0;
}

enum class LocalSlotsMenuAction : unsigned char { Toggle, CycleCapacity };
struct LocalSlotsMenuItem { UiToken labelId; const wchar_t* label; LocalSlotsMenuAction action; };
inline constexpr LocalSlotsMenuItem kLocalSlotsMenuItems[] = {
	{UiId::LocalSlotsToggle, L"[1] 扩展槽位 %s", LocalSlotsMenuAction::Toggle},
	{UiId::LocalSlotsCapacity, L"[2] 槽位数 【%d】", LocalSlotsMenuAction::CycleCapacity},
};

enum class LocalBugMenuAction : unsigned char { Toggle, ToggleBoxes, Teleport };
struct LocalBugMenuItem { LocalBugMenuAction action; };
inline constexpr LocalBugMenuItem kLocalBugMenuItems[] = {
	{LocalBugMenuAction::Toggle},
	{LocalBugMenuAction::ToggleBoxes},
	{LocalBugMenuAction::Teleport},
};

enum class LocalDirectorMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct LocalDirectorMenuItem { LocalDirectorMenuAction action; };
inline constexpr LocalDirectorMenuItem kLocalDirectorMenuItems[] = {
	{LocalDirectorMenuAction::Toggle},
	{LocalDirectorMenuAction::AdjustScale},
	{LocalDirectorMenuAction::ResetPosition},
};

bool LocalListenHubMenuKey(int digit);
bool LocalListenHubMenuAdjust(int direction);

struct MenuPagePaint;
void LocalListenMenuPaint(MenuPagePaint& ui);
void LocalBugMenuPaint(MenuPagePaint& ui);
void LocalSlotsMenuPaint(MenuPagePaint& ui);
void LocalDirectorMenuPaint(MenuPagePaint& ui);
void LocalDebugCvarsMenuPaint(MenuPagePaint& ui);
void LocalCharacterHubMenuPaint(MenuPagePaint& ui);
void LocalCharacterPickMenuPaint(MenuPagePaint& ui);
