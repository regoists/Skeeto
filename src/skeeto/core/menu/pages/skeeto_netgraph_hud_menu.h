#pragma once

struct MenuPagePaint;
int NetGraphHudMenuPageCount();
bool NetGraphHudMenuKey(int digit);
bool NetGraphHudMenuAdjust(int dir);
void NetGraphHudMenuPaint(MenuPagePaint& ui);
