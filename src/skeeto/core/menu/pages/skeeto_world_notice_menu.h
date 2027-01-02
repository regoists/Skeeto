#pragma once
#include "menu/pages/skeeto_hud_position_menu.h"

struct MenuPagePaint;

inline constexpr PosScaleHudMenuItem kFinaleHudMenuItems[] = {
	{PosScaleHudMenuAction::Toggle}, {PosScaleHudMenuAction::AdjustScale}, {PosScaleHudMenuAction::ResetPosition},
};
bool FinaleHudMenuKey(int digit);
bool FinaleHudMenuAdjust(int dir);
void FinaleHudMenuPaint(MenuPagePaint& ui);

enum class DirectorHudMenuAction : unsigned char { Toggle, ResetPosition };
struct DirectorHudMenuItem { DirectorHudMenuAction action; };
inline constexpr DirectorHudMenuItem kDirectorHudMenuItems[] = {
	{DirectorHudMenuAction::Toggle}, {DirectorHudMenuAction::ResetPosition},
};
bool DirectorHudMenuKey(int digit);
bool DirectorHudMenuAdjust(int dir);
void DirectorHudMenuPaint(MenuPagePaint& ui);

enum class DirectorPhaseHudMenuAction : unsigned char {
	Toggle, CycleMode, AdjustScale, CycleFont, ResetPosition,
};
struct DirectorPhaseHudMenuItem { DirectorPhaseHudMenuAction action; };
inline constexpr DirectorPhaseHudMenuItem kDirectorPhaseHudMenuItems[] = {
	{DirectorPhaseHudMenuAction::Toggle}, {DirectorPhaseHudMenuAction::CycleMode},
	{DirectorPhaseHudMenuAction::AdjustScale}, {DirectorPhaseHudMenuAction::CycleFont},
	{DirectorPhaseHudMenuAction::ResetPosition},
};
bool DirectorPhaseHudMenuKey(int digit);
bool DirectorPhaseHudMenuAdjust(int dir);
void DirectorPhaseHudMenuPaint(MenuPagePaint& ui);
