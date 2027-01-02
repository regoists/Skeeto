#pragma once

struct MenuPagePaint;

int ViewModelMenuPageCount();
void ViewModelMenuKey(int digit);
void ViewModelMenuAdjust(int direction);
void ViewModelHeldEditPump();
void ViewModelMenuPaint(MenuPagePaint& ui);
