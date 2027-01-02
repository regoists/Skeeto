#pragma once

// Menu-domain routing entry points generated from skeeto_menu_routes.inl.
using MenuMoveOp = void (*)(int dx, int dy, bool fast);

// The one place a numbered-menu action persists: handlers call SaveSettings() to declare the
// effect, and the outermost action writes once after it returns.
struct MenuActionSave {
	MenuActionSave();
	~MenuActionSave();
	MenuActionSave(const MenuActionSave&) = delete;
	MenuActionSave& operator=(const MenuActionSave&) = delete;
};

struct MenuPagePaint;
void MenuRoutePaint(MenuPagePaint& painter);
void MenuRouteKey(int digit);
void MenuRouteAdjust(int dir);
MenuMoveOp MenuRouteMove(int page);
bool MenuPositionEditing();
void MenuSetPositionEditing(bool active);
int MenuPageSubCount(int page);
#include "menu/shell/skeeto_menu_navigate.h"
