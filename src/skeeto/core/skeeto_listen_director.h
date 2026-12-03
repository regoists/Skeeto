#pragma once
#include <Windows.h>

const wchar_t* DirectorTempoName(int tempo);
COLORREF DirectorTempoColor(int tempo);
void ListenDirectorPanelPaint();
void LocalDirectorNudgeScreen(int dx, int dy);
void LocalListenMenuResetDirectorFontId();
