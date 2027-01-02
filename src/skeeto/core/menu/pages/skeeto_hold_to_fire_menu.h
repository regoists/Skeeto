#pragma once

struct MenuPagePaint;

int HoldSemiMenuPageCount();
bool HoldSemiMenuKey(int digit);
bool HoldSemiMenuAdjust(int dir);
void HoldSemiMenuPaint(MenuPagePaint& ui);

int ShotgunReloadMenuPageCount();
bool ShotgunReloadMenuKey(int digit);
void ShotgunReloadMenuPaint(MenuPagePaint& ui);
