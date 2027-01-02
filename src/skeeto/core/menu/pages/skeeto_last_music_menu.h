#pragma once

#include "clientux/music/skeeto_last_music.h"
struct LastMusicMenuItem { LastMusicMenuAction action; };
static constexpr LastMusicMenuItem kLastMusicMenuItems[] = {
	{LastMusicMenuAction::ToggleEnabled}, {LastMusicMenuAction::CycleMode},
	{LastMusicMenuAction::AdjustVolume}, {LastMusicMenuAction::CycleVolumeStep},
	{LastMusicMenuAction::RescanTrack}, {LastMusicMenuAction::ToggleAutoStop},
	{LastMusicMenuAction::ToggleNotice}, {LastMusicMenuAction::SelectNoticeSize},
	{LastMusicMenuAction::SelectNoticePosition},
};

bool LastMusicMenuKey(int digit);
bool LastMusicMenuAdjust(int direction);

struct MenuPagePaint;
void LastMusicMenuPaint(MenuPagePaint& ui);
