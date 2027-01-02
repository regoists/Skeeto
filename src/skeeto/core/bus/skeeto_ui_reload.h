#pragma once

// Menu and console requests coalesce by kind until the next Paint.
void SktUiRequestReload();
void SktUiRequestVideoReload();
bool SktUiReloadNoticeActive();

// Paint-thread SKT font/texture reload and the one-shot video-mode bounce.
void SktUiPumpReload();
void SktUiWatchScreen();
void SktUiReloadNoticePaint();
