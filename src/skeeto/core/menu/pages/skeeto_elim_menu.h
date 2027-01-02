#pragma once

#include <cstdlib>
#include "hud/satellite/skeeto_elim_hud.h"
#include "settings/skeeto_elim_hud_settings.h"

enum class ElimHudMenuAction : unsigned char {
	Toggle, CycleMode, AdjustScale, CycleLang, CyclePreset, OpenLineSettings, ResetCounts, CycleNumStyle, ToggleTexture,
	CycleTankMode, TogglePositionEdit,
};
struct ElimHudMenuItem { ElimHudMenuAction action; };
inline constexpr ElimHudMenuItem kElimHudMenuItems[] = {
	{ElimHudMenuAction::Toggle}, {ElimHudMenuAction::CycleMode}, {ElimHudMenuAction::AdjustScale},
	{ElimHudMenuAction::CycleLang}, {ElimHudMenuAction::CyclePreset}, {ElimHudMenuAction::OpenLineSettings},
	{ElimHudMenuAction::ResetCounts}, {ElimHudMenuAction::CycleNumStyle}, {ElimHudMenuAction::ToggleTexture},
	{ElimHudMenuAction::CycleTankMode}, {ElimHudMenuAction::TogglePositionEdit},
};
// Row-settings page: one toggle per HUD line.
enum class ElimLinesMenuAction : unsigned char { ToggleLine };
struct ElimLinesMenuItem { ElimLinesMenuAction action; int line; };  // line: ElimLineOn index
inline constexpr ElimLinesMenuItem kElimLinesMenuItems[] = {
	{ElimLinesMenuAction::ToggleLine, 0}, {ElimLinesMenuAction::ToggleLine, 1}, {ElimLinesMenuAction::ToggleLine, 2},
	{ElimLinesMenuAction::ToggleLine, 3}, {ElimLinesMenuAction::ToggleLine, 4}, {ElimLinesMenuAction::ToggleLine, 5},
	{ElimLinesMenuAction::ToggleLine, 6}, {ElimLinesMenuAction::ToggleLine, 7},
};
static_assert(_countof(kElimLinesMenuItems) == kElimLineCount, "one row per HUD line");

enum class InstrumentHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition, ToggleTexture };
struct InstrumentHudMenuItem { InstrumentHudMenuAction action; };
inline constexpr InstrumentHudMenuItem kSpeedMenuItems[] = {
	{InstrumentHudMenuAction::Toggle},
	{InstrumentHudMenuAction::ToggleTexture},
	{InstrumentHudMenuAction::AdjustScale},
	{InstrumentHudMenuAction::ResetPosition},
};
inline constexpr InstrumentHudMenuItem kRoundTimerMenuItems[] = {
	{InstrumentHudMenuAction::Toggle},
	{InstrumentHudMenuAction::ToggleTexture},
	{InstrumentHudMenuAction::AdjustScale},
	{InstrumentHudMenuAction::ResetPosition},
};

const wchar_t* ElimHudMenuModeLabel();

bool ElimHudMenuKey(int digit);
bool ElimHudLinesMenuKey(int digit);
bool SpeedHudMenuKey(int digit);
bool RoundTimerHudMenuKey(int digit);
bool ElimHudMenuAdjust(int dir);
bool SpeedHudMenuAdjust(int dir);
bool RoundTimerHudMenuAdjust(int dir);

struct MenuPagePaint;
void ElimHudMenuPaint(MenuPagePaint& ui);
void ElimHudLinesMenuPaint(MenuPagePaint& ui);
void SpeedHudMenuPaint(MenuPagePaint& ui);
void RoundTimerHudMenuPaint(MenuPagePaint& ui);
