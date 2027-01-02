#pragma once

int FpbMenuPageCount(int page);
bool FpbMenuKey(int digit);
bool FpbMenuAdjust(int dir);

struct MenuPagePaint;
void FpbMenuPaint(MenuPagePaint& ui);