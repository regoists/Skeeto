#pragma once

enum class ColorCorrectionMenuAction : unsigned char { ToggleAll, ToggleEntities };
struct ColorCorrectionMenuItem { ColorCorrectionMenuAction action; };
inline constexpr ColorCorrectionMenuItem kColorCorrectionMenuItems[] = {
	{ColorCorrectionMenuAction::ToggleAll}, {ColorCorrectionMenuAction::ToggleEntities},
};

bool VisualClientMenuKey(int digit);

struct MenuPagePaint;
void ColorCorrectionMenuPaint(MenuPagePaint& ui);
void SpotlightVisionMenuPaint(MenuPagePaint& ui);