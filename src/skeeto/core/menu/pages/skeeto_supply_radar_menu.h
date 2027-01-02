#pragma once

struct MenuPagePaint;
void SupplyRadarMenuPaint(MenuPagePaint& ui);
int RadarMainMenuPageCount();
int RadarMenuItemCount(bool enabledOnly);
bool RadarMenuAdjust(int direction);
bool SupplyRadarMenuKey(int digit);

void RadarMenuEnter();
int RadarMenuSelectionForReturn();
void RadarMenuRestoreSelection(int selection);
