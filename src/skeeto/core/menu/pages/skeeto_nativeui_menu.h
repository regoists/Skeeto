#pragma once

struct MenuPagePaint;

int GameUiHubMenuPageCount();
bool GameUiHubMenuKey(int digit);
void GameUiHubMenuPaint(MenuPagePaint& ui);

int NativeUiMenuPageCount(int page);
int ChatUiPositionMenuPageCount();
bool NativeUiPagesMenuKey(int digit);
void NativeUiMenuAdjust(int delta);
void NativeUiMenuNudge(int dx, int dy, bool fast);
void NativeUiPagesMenuPaint(MenuPagePaint& ui);
