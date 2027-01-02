#pragma once

bool StockHudMenuKey(int digit);

struct MenuPagePaint;
void HideVanillaHudMenuPaint(MenuPagePaint& ui);
void EmsHudMenuPaint(MenuPagePaint& ui);
void KillStreakHudMenuPaint(MenuPagePaint& ui);

bool KillStreakHudMenuKey(int digit);
bool KillStreakHudMenuAdjust(int dir);
