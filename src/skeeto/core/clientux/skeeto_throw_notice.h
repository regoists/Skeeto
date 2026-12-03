#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

struct ClientClass;

void ThrowNoticeOnClientClass(ClientClass* clientClass);
void ThrowNoticeHudPump();
void ThrowNoticeHudPaint();
void ThrowNoticeHudClear();
void ThrowNoticeHudResetProjectiles();
void ThrowNoticeHudNudgeScreen(int dx, int dy);
void ThrowNoticeRestoreProxy();
bool ThrowNoticeHudFlashActive(DWORD now);