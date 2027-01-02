#pragma once
#include "hud/ammo/skeeto_ammo_hud.h"
#include "shared/ui_ids/hud.generated.h"

enum class AmmoGfxHudMenuAction : unsigned char { CycleStyle, AdjustScale, PosOrReset };
struct AmmoGfxHudMenuItem { AmmoGfxHudMenuAction action; };
inline constexpr AmmoGfxHudMenuItem kAmmoGfxHudMenuItems[] = {
	{AmmoGfxHudMenuAction::CycleStyle}, {AmmoGfxHudMenuAction::AdjustScale}, {AmmoGfxHudMenuAction::PosOrReset},
};

enum class UpgradeAmmoHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct UpgradeAmmoHudMenuItem {
	UpgradeAmmoHudMenuAction action;
	UiToken label;
	const wchar_t* chinese;
	bool UpgradeAmmoHudSettings::*option;
};
inline constexpr UpgradeAmmoHudMenuItem kUpgradeAmmoHudMenuItems[] = {
	{UpgradeAmmoHudMenuAction::Toggle, UiId::Text_65bd37b1, L"[1] 显示高爆弹 / 燃烧弹 / 激光 HUD %s", &UpgradeAmmoHudSettings::enabled},
	{UpgradeAmmoHudMenuAction::Toggle, UiId::UpgradeAmmoExplosive, L"[2] 显示高爆弹 %s", &UpgradeAmmoHudSettings::explosive},
	{UpgradeAmmoHudMenuAction::Toggle, UiId::UpgradeAmmoIncendiary, L"[3] 显示燃烧弹 %s", &UpgradeAmmoHudSettings::incendiary},
	{UpgradeAmmoHudMenuAction::Toggle, UiId::UpgradeAmmoLaser, L"[4] 显示激光瞄准器 %s", &UpgradeAmmoHudSettings::laser},
	{UpgradeAmmoHudMenuAction::AdjustScale, UiId::Text_0b10195e, L"[5] 整体 【%d%%】  `-`/`=`", nullptr},
	{UpgradeAmmoHudMenuAction::ResetPosition, UiId::Text_93260568, L"[6] 复位位置（准星左下方）", nullptr},
};

struct MenuPagePaint;
void AmmoGfxHudMenuPaint(MenuPagePaint& ui);
void UpgradeAmmoHudMenuPaint(MenuPagePaint& ui);

bool AmmoHudMenuKey(int digit);
bool AmmoHudMenuAdjust(int dir);

// WAVE4
enum class ExtraAmmoHudMenuAction : unsigned char {
	Toggle, ToggleClipOnly, ToggleSecClip, AdjustScale, ResetPosition,
};
struct ExtraAmmoHudMenuItem { ExtraAmmoHudMenuAction action; };
inline constexpr ExtraAmmoHudMenuItem kExtraAmmoHudMenuItems[] = {
	{ExtraAmmoHudMenuAction::Toggle}, {ExtraAmmoHudMenuAction::ToggleClipOnly},
	{ExtraAmmoHudMenuAction::ToggleSecClip}, {ExtraAmmoHudMenuAction::AdjustScale},
	{ExtraAmmoHudMenuAction::ResetPosition},
};

void ExtraAmmoHudMenuPaint(MenuPagePaint& ui);
