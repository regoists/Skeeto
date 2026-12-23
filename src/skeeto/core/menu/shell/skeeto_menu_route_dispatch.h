#pragma once

// Menu-domain routing entry points generated from skeeto_menu_routes.inl.
using MenuMoveOp = void (*)(int dx, int dy, bool fast);

void MenuRouteKey(int digit);
void MenuRouteAdjust(int dir);
MenuMoveOp MenuRouteMove(int page);
int MenuPageSubCount(int page);
#include "menu/shell/skeeto_menu_navigate.h"
bool HudLayoutSubPage();
