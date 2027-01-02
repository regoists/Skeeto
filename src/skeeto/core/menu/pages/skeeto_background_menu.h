#pragma once

enum class BackgroundEngineMenuAction : unsigned char {
	ToggleEnabled, CycleBackground, CycleFit, AdjustVolume, ToggleRandomStart, CycleMp4Advance, ReloadList,
};
struct BackgroundEngineMenuItem { BackgroundEngineMenuAction action; };
static constexpr BackgroundEngineMenuItem kBackgroundEngineMenuItems[] = {
	{BackgroundEngineMenuAction::ToggleEnabled}, {BackgroundEngineMenuAction::CycleBackground},
	{BackgroundEngineMenuAction::CycleFit}, {BackgroundEngineMenuAction::AdjustVolume},
	{BackgroundEngineMenuAction::ToggleRandomStart}, {BackgroundEngineMenuAction::CycleMp4Advance},
	{BackgroundEngineMenuAction::ReloadList},
};

bool BackgroundEngineMenuKey(int digit);
bool BackgroundEngineMenuAdjust(int dir);

struct MenuPagePaint;
void BackgroundEngineMenuPaint(MenuPagePaint& ui);
