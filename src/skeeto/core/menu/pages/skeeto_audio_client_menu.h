#pragma once

enum class DspLockMenuAction : unsigned char { ToggleLock, ToggleOff };
struct DspLockMenuItem { DspLockMenuAction action; };
inline constexpr DspLockMenuItem kDspLockMenuItems[] = {
	{DspLockMenuAction::ToggleLock}, {DspLockMenuAction::ToggleOff},
};

enum class GunFeelMenuAction : unsigned char { ToggleEnabled, CyclePreset, AdjustGain };
struct GunFeelMenuItem { GunFeelMenuAction action; };
inline constexpr GunFeelMenuItem kGunFeelMenuItems[] = {
	{GunFeelMenuAction::ToggleEnabled}, {GunFeelMenuAction::CyclePreset}, {GunFeelMenuAction::AdjustGain},
};

bool AudioClientMenuKey(int digit);
bool AudioClientMenuAdjust(int direction);

struct MenuPagePaint;
void GunFeelMenuPaint(MenuPagePaint& ui);
void DspLockMenuPaint(MenuPagePaint& ui);