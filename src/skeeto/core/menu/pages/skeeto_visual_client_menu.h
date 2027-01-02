#pragma once

enum class ColorCorrectionMenuAction : unsigned char { ToggleAll, ToggleEntities };
struct ColorCorrectionMenuItem { ColorCorrectionMenuAction action; };
inline constexpr ColorCorrectionMenuItem kColorCorrectionMenuItems[] = {
	{ColorCorrectionMenuAction::ToggleAll}, {ColorCorrectionMenuAction::ToggleEntities},
};

enum class SpotlightVisionMenuAction : unsigned char {
	Toggle, SelectBrightness, SelectRadius, SelectColorR, SelectColorG, SelectColorB,
	PresetNatural, PresetWarm, PresetCool,
};
struct SpotlightVisionMenuItem { SpotlightVisionMenuAction action; };
inline constexpr SpotlightVisionMenuItem kSpotlightVisionMenuItems[] = {
	{SpotlightVisionMenuAction::Toggle}, {SpotlightVisionMenuAction::SelectBrightness},
	{SpotlightVisionMenuAction::SelectRadius}, {SpotlightVisionMenuAction::SelectColorR},
	{SpotlightVisionMenuAction::SelectColorG}, {SpotlightVisionMenuAction::SelectColorB},
	{SpotlightVisionMenuAction::PresetNatural}, {SpotlightVisionMenuAction::PresetWarm},
	{SpotlightVisionMenuAction::PresetCool},
};

bool VisualClientMenuKey(int digit);

struct MenuPagePaint;
void ColorCorrectionMenuPaint(MenuPagePaint& ui);
void SpotlightVisionMenuPaint(MenuPagePaint& ui);