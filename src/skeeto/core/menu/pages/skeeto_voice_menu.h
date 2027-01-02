#pragma once

enum class VoiceHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct VoiceHudMenuItem { VoiceHudMenuAction action; };
inline constexpr VoiceHudMenuItem kVoiceHudMenuItems[] = {
	{VoiceHudMenuAction::Toggle}, {VoiceHudMenuAction::AdjustScale}, {VoiceHudMenuAction::ResetPosition},
};

enum class BwSelfHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition, ToggleStyle };
struct BwSelfHudMenuItem { BwSelfHudMenuAction action; };
inline constexpr BwSelfHudMenuItem kBwSelfHudMenuItems[] = {
	{BwSelfHudMenuAction::Toggle},
	{BwSelfHudMenuAction::ToggleStyle},
	{BwSelfHudMenuAction::AdjustScale},
	{BwSelfHudMenuAction::ResetPosition},
};

bool VoiceHudMenuKey(int digit);
bool VoiceHudMenuAdjust(int dir);

struct MenuPagePaint;
void VoiceHudMenuPaint(MenuPagePaint& ui);
void BwSelfHudMenuPaint(MenuPagePaint& ui);
