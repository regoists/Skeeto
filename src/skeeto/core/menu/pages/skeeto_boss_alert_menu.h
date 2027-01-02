#pragma once
#include "hud/world/skeeto_tank_rock_notice.h"

struct MenuPagePaint;

enum class WitchStartleHudMenuAction : unsigned char { Toggle, AdjustScale, CycleFont, ResetPosition };
struct WitchStartleHudMenuItem { WitchStartleHudMenuAction action; };
inline constexpr WitchStartleHudMenuItem kWitchStartleHudMenuItems[] = {
	{WitchStartleHudMenuAction::Toggle}, {WitchStartleHudMenuAction::AdjustScale},
	{WitchStartleHudMenuAction::CycleFont}, {WitchStartleHudMenuAction::ResetPosition},
};
bool WitchStartleHudMenuKey(int digit);
bool WitchStartleHudMenuAdjust(int dir);
void WitchStartleHudMenuPaint(MenuPagePaint& ui);

enum class TankSpawnNoticeMenuAction : unsigned char {
	ToggleTank, ToggleHorde, AdjustScale, CycleFont, ResetPosition,
};
struct TankSpawnNoticeMenuItem { TankSpawnNoticeMenuAction action; };
inline constexpr TankSpawnNoticeMenuItem kTankSpawnNoticeMenuItems[] = {
	{TankSpawnNoticeMenuAction::ToggleTank}, {TankSpawnNoticeMenuAction::ToggleHorde},
	{TankSpawnNoticeMenuAction::AdjustScale}, {TankSpawnNoticeMenuAction::CycleFont},
	{TankSpawnNoticeMenuAction::ResetPosition},
};
bool TankSpawnNoticeMenuKey(int digit);
bool TankSpawnNoticeMenuAdjust(int dir);
void TankSpawnNoticeMenuPaint(MenuPagePaint& ui);

struct TankRockNoticeMenuItem { TankRockNoticeEdit action; };
inline constexpr TankRockNoticeMenuItem kTankRockNoticeMenuItems[] = {
	{TankRockNoticeEdit::Toggle}, {TankRockNoticeEdit::CycleDuration},
	{TankRockNoticeEdit::AdjustScale}, {TankRockNoticeEdit::CycleFont},
	{TankRockNoticeEdit::ResetPosition},
};
bool TankRockNoticeMenuKey(int digit);
bool TankRockNoticeMenuAdjust(int dir);
void TankRockNoticeMenuPaint(MenuPagePaint& ui);
