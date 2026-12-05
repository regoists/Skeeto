#pragma once
#include <Windows.h>

const wchar_t* DirectorTempoName(int tempo);
COLORREF DirectorTempoColor(int tempo);
void ListenDirectorPanelPaint();
bool ListenCampaignFlowPercent(int* percent);
void LocalDirectorNudgeScreen(int dx, int dy);
