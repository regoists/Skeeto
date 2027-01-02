#pragma once

// Paint borrows the status font for the current Surface epoch. Other HUD
// elements also align to the latest available line height without acquiring.
extern unsigned long g_hudFont;
extern int g_hudFontTall;
void HudStatusEnsureFont();
void HudStatusInvalidateFont();
