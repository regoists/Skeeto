#pragma once
#include "shared/ui_ids/world.generated.h"

struct MenuPagePaint;

enum class InfectedHudMenuAction : unsigned char { Toggle, ToggleWander, AdjustScale, ResetPosition };
struct InfectedHudMenuItem {
	UiToken id;
	const wchar_t* text;
	InfectedHudMenuAction action;
};

inline constexpr InfectedHudMenuItem kTankTargetHudMenuItems[] = {
	{UiId::TankTargetHudEnabled, L"[1] 显示 Tank 仇恨目标 HUD %s", InfectedHudMenuAction::Toggle},
	{UiId::TankTargetHudSize, L"[2] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】", InfectedHudMenuAction::AdjustScale},
	{UiId::TankTargetHudReset, L"[3] 复位位置（上中）", InfectedHudMenuAction::ResetPosition},
};
bool TankTargetHudMenuKey(int digit);
bool TankTargetHudMenuAdjust(int dir);
void TankTargetHudMenuPaint(MenuPagePaint& ui);

inline constexpr InfectedHudMenuItem kSiAggroHudMenuItems[] = {
	{UiId::SiAggroHudEnabled, L"[1] 显示特感仇恨显示 %s", InfectedHudMenuAction::Toggle},
	{UiId::SiAggroHudSize, L"[2] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】", InfectedHudMenuAction::AdjustScale},
	{UiId::SiAggroHudReset, L"[3] 复位位置（上中）", InfectedHudMenuAction::ResetPosition},
};
bool SiAggroHudMenuKey(int digit);
bool SiAggroHudMenuAdjust(int dir);
void SiAggroHudMenuPaint(MenuPagePaint& ui);

inline constexpr InfectedHudMenuItem kWitchRageHudMenuItems[] = {
	{UiId::WitchRageHudEnabled, L"[1] 显示坐妹惊扰度 HUD %s", InfectedHudMenuAction::Toggle},
	{UiId::WitchRageHudWander, L"[2] 游荡怒气细条 %s", InfectedHudMenuAction::ToggleWander},
	{UiId::WitchRageHudSize, L"[3] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】", InfectedHudMenuAction::AdjustScale},
	{UiId::WitchRageHudReset, L"[4] 复位位置（上中）", InfectedHudMenuAction::ResetPosition},
};
bool WitchRageHudMenuKey(int digit);
bool WitchRageHudMenuAdjust(int dir);
void WitchRageHudMenuPaint(MenuPagePaint& ui);

inline constexpr InfectedHudMenuItem kBossDmgBoardHudMenuItems[] = {
	{UiId::BossDmgBoardEnabled, L"[1] 显示 Boss 伤害排行 HUD %s", InfectedHudMenuAction::Toggle},
	{UiId::BossDmgBoardSize, L"[2] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】", InfectedHudMenuAction::AdjustScale},
	{UiId::BossDmgBoardReset, L"[3] 复位位置（右上）", InfectedHudMenuAction::ResetPosition},
};
bool BossDmgBoardHudMenuKey(int digit);
bool BossDmgBoardHudMenuAdjust(int dir);
void BossDmgBoardHudMenuPaint(MenuPagePaint& ui);

inline constexpr InfectedHudMenuItem kIgniteHudMenuItems[] = {
	{UiId::IgniteHudEnabled, L"[1] 显示 Boss 点燃提示 HUD %s", InfectedHudMenuAction::Toggle},
	{UiId::IgniteHudSize, L"[2] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】", InfectedHudMenuAction::AdjustScale},
	{UiId::IgniteHudReset, L"[3] 复位位置（上中）", InfectedHudMenuAction::ResetPosition},
};
bool IgniteHudMenuKey(int digit);
bool IgniteHudMenuAdjust(int dir);
void IgniteHudMenuPaint(MenuPagePaint& ui);

inline constexpr InfectedHudMenuItem kWitchHpHudMenuItems[] = {
	{UiId::WitchHpHudEnabled, L"[1] 显示 Witch 血量 HUD %s", InfectedHudMenuAction::Toggle},
	{UiId::WitchHpHudSize, L"[2] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】", InfectedHudMenuAction::AdjustScale},
	{UiId::WitchHpHudReset, L"[3] 复位位置", InfectedHudMenuAction::ResetPosition},
};
bool WitchHpHudMenuKey(int digit);
bool WitchHpHudMenuAdjust(int dir);
void WitchHpHudMenuPaint(MenuPagePaint& ui);
