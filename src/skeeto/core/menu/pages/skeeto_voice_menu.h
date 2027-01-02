#pragma once

#include "hud/satellite/skeeto_voice_hud.h"

struct VoiceHudMenuItem { VoiceHudEdit action; };
inline constexpr VoiceHudMenuItem kVoiceHudMenuItems[] = {
	{VoiceHudEdit::Toggle}, {VoiceHudEdit::AdjustScale}, {VoiceHudEdit::ResetPosition},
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
