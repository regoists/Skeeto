#pragma once
#include "shared/ui_ids/world.generated.h"
#include "hud/satellite/skeeto_si_presence_hud.h"

struct MenuPagePaint;

struct BossPresenceMenuItem { UiToken id; const wchar_t* text; BossPresenceEdit action; };
inline constexpr BossPresenceMenuItem kBossPresenceMenuItems[] = {
	{UiId::BossPresenceTank, L"[1] 显示 Tank 数量 %s", BossPresenceEdit::Tank},
	{UiId::BossPresenceWitch, L"[2] 显示 Witch 数量 %s", BossPresenceEdit::Witch},
	{UiId::Text_97b80292, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+`-`/`=`", BossPresenceEdit::Scale},
	{UiId::Text_96a4811a, L"[4] 复位位置（上中）", BossPresenceEdit::Reset},
};
bool BossPresenceHudMenuKey(int digit);
bool BossPresenceHudMenuAdjust(int dir);
void BossPresenceHudMenuPaint(MenuPagePaint& ui);

struct SiPresenceHudMenuItem { SiPresenceHudEdit action; };
inline constexpr SiPresenceHudMenuItem kSiPresenceHudMenuItems[] = {
	{SiPresenceHudEdit::ToggleTotal},
	{SiPresenceHudEdit::ToggleSmoker},
	{SiPresenceHudEdit::ToggleCommon},
	{SiPresenceHudEdit::AdjustScale},
	{SiPresenceHudEdit::ResetPosition},
};
bool SiPresenceHudMenuKey(int digit);
bool SiPresenceHudMenuAdjust(int dir);
void SiPresenceHudMenuPaint(MenuPagePaint& ui);
