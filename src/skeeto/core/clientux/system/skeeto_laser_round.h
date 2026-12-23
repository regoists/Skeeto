#pragma once

#include <cstdio>

struct ClientClass;
struct RecvTable;

struct LaserRoundHudMenuState {
	int font;
	int scale;
	int offX;
	int offY;
};

void LaserRoundSetUpgradeClass(ClientClass* clientClass);
bool LaserRoundIsUpgradeClass(const ClientClass* clientClass);
void LaserRoundResolveModelProxy(RecvTable* table);
int LaserRoundModelKey();

bool LaserRoundNoticeEnabled();
bool LaserRoundNoticePending();
void LaserRoundSetEnabled(bool enabled);
LaserRoundHudMenuState LaserRoundMenuState();
void LaserRoundSetHudFont(int font);
void LaserRoundSetHudScale(int scale);
void LaserRoundHudResetPos();
void LaserRoundHudNudgeScreen(int dx, int dy);
void ClampLaserRoundHud();

void LaserRoundRequestArm();
void LaserRoundRequestClear();
void LaserRoundNoticeTick();
void LaserRoundNoticePaint(int page);
void LaserRoundRestoreProxy();
