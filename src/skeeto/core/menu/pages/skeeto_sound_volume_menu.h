#pragma once

struct MenuPagePaint;

void SoundVolumeMenuResetSelection();
int SoundVolumeMenuPageCount();
bool SoundVolumeMenuKey(int digit);
bool SoundVolumeMenuAdjust(int direction);
void SoundVolumeMenuPaint(MenuPagePaint& ui);
