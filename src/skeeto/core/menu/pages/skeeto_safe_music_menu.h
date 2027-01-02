#pragma once

#include "clientux/music/skeeto_safe_music.h"
#include "menu/shell/skeeto_menu_pages.h"
inline int SafeMusicTrackIndexAt(int subpage, int digit) {
	if (subpage < 0 || digit < 1 || digit > kMenuItemsPerPage) return -1;
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return index >= 0 && index < SafeMusicCatalogEntryCount() ? index : -1;
}

struct SafeMusicMenuItem { SafeMusicMenuAction action; };
static constexpr SafeMusicMenuItem kSafeMusicMenuItems[] = {
	{SafeMusicMenuAction::ToggleEnabled}, {SafeMusicMenuAction::ToggleRandom},
	{SafeMusicMenuAction::OpenTrackList}, {SafeMusicMenuAction::AdjustVolume},
	{SafeMusicMenuAction::CycleVolumeStep}, {SafeMusicMenuAction::RescanTracks},
	{SafeMusicMenuAction::Preview}, {SafeMusicMenuAction::Stop},
};

bool SafeMusicMenuKey(int digit);
bool SafeMusicMenuAdjust(int direction);

struct MenuPagePaint;
void SafeMusicMenuPaint(MenuPagePaint& ui);
