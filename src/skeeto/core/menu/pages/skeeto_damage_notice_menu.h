#pragma once

struct MenuPagePaint;

enum class DamageSourceHudMenuAction : unsigned char { Toggle, CycleMode, AdjustScale, ResetPosition };
struct DamageSourceHudMenuItem { DamageSourceHudMenuAction action; };
inline constexpr DamageSourceHudMenuItem kDamageSourceHudMenuItems[] = {
	{DamageSourceHudMenuAction::Toggle}, {DamageSourceHudMenuAction::CycleMode},
	{DamageSourceHudMenuAction::AdjustScale}, {DamageSourceHudMenuAction::ResetPosition},
};
bool DamageSourceHudMenuKey(int digit);
bool DamageSourceHudMenuAdjust(int dir);
void DamageSourceHudMenuPaint(MenuPagePaint& ui);

enum class FriendlyFireHudMenuAction : unsigned char { Toggle, Scope, ReverseCompat, AdjustScale, ResetPosition };
struct FriendlyFireHudMenuItem { FriendlyFireHudMenuAction action; };
inline constexpr FriendlyFireHudMenuItem kFriendlyFireHudMenuItems[] = {
	{FriendlyFireHudMenuAction::Toggle}, {FriendlyFireHudMenuAction::Scope},
	{FriendlyFireHudMenuAction::ReverseCompat}, {FriendlyFireHudMenuAction::AdjustScale},
	{FriendlyFireHudMenuAction::ResetPosition},
};
bool FriendlyFireHudMenuKey(int digit);
bool FriendlyFireHudMenuAdjust(int dir);
void FriendlyFireHudMenuPaint(MenuPagePaint& ui);
