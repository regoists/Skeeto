#pragma once

extern void* g_engine;
extern void* g_engineVgui;

int EngLocal();
bool EngInGame();
bool EngDrawingLoading();
bool EngConnected();
float EngLastTimeStamp();
float EngClientCurTime();
bool EngGameUiVisible();
