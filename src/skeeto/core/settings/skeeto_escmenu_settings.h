#pragma once

extern bool g_optSktCvarRemember;

constexpr int kEscUiThemeCount = 7;
int EscUiTheme();
bool EscUiMotionEnabled();
void EscUiSetTheme(int theme);
void EscUiToggleMotion();
void EscUiScheduleSettingsSave();
