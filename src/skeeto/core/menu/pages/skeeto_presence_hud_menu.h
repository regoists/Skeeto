#pragma once
#include "shared/ui_ids/world.generated.h"

struct MenuPagePaint;

enum class BossPresenceAction { Tank, Witch, Scale, Reset };
struct BossPresenceMenuItem { UiToken id; const wchar_t* text; BossPresenceAction action; };
inline constexpr BossPresenceMenuItem kBossPresenceMenuItems[] = {
	{UiId::BossPresenceTank, L"[1] 显示 Tank 数量 %s", BossPresenceAction::Tank},
	{UiId::BossPresenceWitch, L"[2] 显示 Witch 数量 %s", BossPresenceAction::Witch},
	{UiId::Text_97b80292, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+`-`/`=`", BossPresenceAction::Scale},
	{UiId::Text_96a4811a, L"[4] 复位位置（上中）", BossPresenceAction::Reset},
};
bool BossPresenceHudMenuKey(int digit);
bool BossPresenceHudMenuAdjust(int dir);
void BossPresenceHudMenuPaint(MenuPagePaint& ui);

enum class SiPresenceHudMenuAction : unsigned char { ToggleTotal, ToggleSmoker, AdjustScale, ResetPosition, ToggleCommon };
struct SiPresenceHudMenuItem { SiPresenceHudMenuAction action; };
inline constexpr SiPresenceHudMenuItem kSiPresenceHudMenuItems[] = {
	{SiPresenceHudMenuAction::ToggleTotal},
	{SiPresenceHudMenuAction::ToggleSmoker},
	{SiPresenceHudMenuAction::ToggleCommon},
	{SiPresenceHudMenuAction::AdjustScale},
	{SiPresenceHudMenuAction::ResetPosition},
};
bool SiPresenceHudMenuKey(int digit);
bool SiPresenceHudMenuAdjust(int dir);
void SiPresenceHudMenuPaint(MenuPagePaint& ui);
