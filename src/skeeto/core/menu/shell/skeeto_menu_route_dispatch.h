#pragma once

// Menu-domain routing entry points generated from skeeto_menu_routes.inl.
using MenuMoveOp = void (*)(int dx, int dy, bool fast);

void MenuRouteKey(int digit);
void MenuRouteAdjust(int dir);
MenuMoveOp MenuRouteMove(int page);
int MenuPageSubCount(int page);
void MenuSubSync();
// Every transition that lands on a chosen subpage goes through here: page, subpage,
// page history, nav/radar selection and the viewmodel subpage change together.
void MenuShowSubpage(int page, int sub);
bool HudLayoutSubPage();
