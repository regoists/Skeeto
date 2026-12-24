#pragma once

#include <cstdio>

enum class LastMusicMenuAction : unsigned char {
	ToggleEnabled, CycleMode, AdjustVolume, CycleVolumeStep, RescanTrack,
	ToggleAutoStop, ToggleNotice, SelectNoticeSize, SelectNoticePosition,
};

struct LastMusicMenuState {
	bool enabled;
	int mode;
	int volumeStep;
	int volume;
	bool autoStop;
	bool notice;
	int noticeScale;
	int adjustSelection;
};

LastMusicMenuState LastMusicMenuOptions();
const wchar_t* LastMusicModeName(int mode);
void LastMusicBeginMenu();
// True when the action changed a saved setting.
bool LastMusicApplyMenuAction(LastMusicMenuAction action, int direction = 0);
void LastMusicAdjustSelected(int direction);
void LastMusicAdjustVolume(int delta);
void LastMusicResetVolume();
int* LastMusicVolumePtr();
void LastMusicNudgeNotice(int dx, int dy);


void LastMusicRequestReset();
void LastMusicOnLevelInit();
void LastMusicOnEvent(const char* name);

void LastMusicPaintPump();
bool LastMusicNoticeWanted();
void LastMusicNoticePaint();
void LastMusicInvalidateFont();
