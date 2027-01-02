#pragma once

struct MenuPagePaint;
int MemoryHudMenuPageCount();
bool MemoryHudMenuKey(int digit);
bool MemoryHudMenuAdjust(int dir);
void MemoryHudMenuPaint(MenuPagePaint& ui);
