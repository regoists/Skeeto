#pragma once
#include "hud/satellite/skeeto_fire_gate_hud.h"
#include "menu/pages/skeeto_hud_position_menu.h"
#include "shared/ui_ids/common.generated.h"

inline constexpr PosScaleHudMenuItem kRescueProgressHudMenuItems[] = {
	{PosScaleHudMenuAction::Toggle}, {PosScaleHudMenuAction::AdjustScale}, {PosScaleHudMenuAction::ResetPosition},
};

enum class ControlHudMenuAction : unsigned char {
	Toggle, AdjustScale, ResetPosition, CycleCapHunter, CycleCapJockey, CycleCapSmoker, CycleCapCharger,
};
struct ControlHudMenuItem { ControlHudMenuAction action; };
inline constexpr ControlHudMenuItem kControlHudMenuItems[] = {
	{ControlHudMenuAction::Toggle},
	{ControlHudMenuAction::CycleCapHunter},
	{ControlHudMenuAction::CycleCapJockey},
	{ControlHudMenuAction::CycleCapSmoker},
	{ControlHudMenuAction::CycleCapCharger},
	{ControlHudMenuAction::AdjustScale},
	{ControlHudMenuAction::ResetPosition},
};

enum class InteractHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition, CycleStyle };
struct InteractHudMenuItem { InteractHudMenuAction action; };
inline constexpr InteractHudMenuItem kInteractHudMenuItems[] = {
	{InteractHudMenuAction::Toggle},
	{InteractHudMenuAction::CycleStyle},
	{InteractHudMenuAction::AdjustScale},
	{InteractHudMenuAction::ResetPosition},
};

struct MenuPagePaint;
void ControlHudMenuPaint(MenuPagePaint& ui);
void RescueProgressHudMenuPaint(MenuPagePaint& ui);
void InteractHudMenuPaint(MenuPagePaint& ui);

bool ControlHudMenuKey(int digit);
bool RescueProgressHudMenuKey(int digit);
bool InteractHudMenuKey(int digit);
bool SatelliteHudMenuAdjust(int dir);

// WAVE4
enum class AdrenalineHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct AdrenalineHudMenuItem { AdrenalineHudMenuAction action; };
inline constexpr AdrenalineHudMenuItem kAdrenalineHudMenuItems[] = {
	{AdrenalineHudMenuAction::Toggle}, {AdrenalineHudMenuAction::AdjustScale}, {AdrenalineHudMenuAction::ResetPosition},
};

enum class ShoveHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition, ToggleTexture };
struct ShoveHudMenuItem { ShoveHudMenuAction action; };
inline constexpr ShoveHudMenuItem kShoveHudMenuItems[] = {
	{ShoveHudMenuAction::Toggle},
	{ShoveHudMenuAction::ToggleTexture},
	{ShoveHudMenuAction::AdjustScale},
	{ShoveHudMenuAction::ResetPosition},
};

enum class HazardHudMenuAction : unsigned char {
	ToggleMolotov, ToggleBile, ToggleSpitter, AdjustScale, ResetPosition,
};
struct HazardHudMenuItem { HazardHudMenuAction action; };
inline constexpr HazardHudMenuItem kHazardHudMenuItems[] = {
	{HazardHudMenuAction::ToggleMolotov}, {HazardHudMenuAction::ToggleBile}, {HazardHudMenuAction::ToggleSpitter},
	{HazardHudMenuAction::AdjustScale}, {HazardHudMenuAction::ResetPosition},
};

bool AdrenalineHudMenuKey(int digit);
bool ShoveHudMenuKey(int digit);
bool HazardHudMenuKey(int digit);
bool SatelliteHudMenuAdjust(int dir);

void AdrenalineHudMenuPaint(MenuPagePaint& ui);
void ShoveHudMenuPaint(MenuPagePaint& ui);
void HazardHudMenuPaint(MenuPagePaint& ui);

// WAVE5

inline const wchar_t* FireGateHudSideLabel() {
	switch (g_fireGateHudSide) {
	case 1: return UiText(UiId::Text_f4055f32, L"上");
	case 2: return UiText(UiId::Text_7ed414c4, L"左");
	case 3: return UiText(UiId::Text_631946f8, L"右");
	default: return UiText(UiId::Text_ed1e6e73, L"下");
	}
}

enum class FireGateHudMenuAction : unsigned char {
	Toggle, CycleSize, ResetPosition, CycleSide, ToggleReload, ToggleFire,
};
struct FireGateHudMenuItem { FireGateHudMenuAction action; };
inline constexpr FireGateHudMenuItem kFireGateHudMenuItems[] = {
	{FireGateHudMenuAction::Toggle},
	{FireGateHudMenuAction::ToggleReload},
	{FireGateHudMenuAction::ToggleFire},
	{FireGateHudMenuAction::CycleSide},
	{FireGateHudMenuAction::CycleSize},
	{FireGateHudMenuAction::ResetPosition},
};

bool FireGateHudMenuKey(int digit);

void FireGateHudMenuPaint(MenuPagePaint& ui);
