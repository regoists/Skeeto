#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include "bus/skeeto_game_window.h"
#include <cstdint>
#include "ui_main/skeeto_mainui_background.h"

struct MainUiServerRecord;
bool MainUiTryReadCurrentServer(MainUiServerRecord& out);

DWORD RoundElapsedMs();

void EscUiScheduleSettingsSave();
bool MainUiOpenBattleReport();
