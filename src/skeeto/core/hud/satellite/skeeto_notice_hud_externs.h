#pragma once

#include "hud/world/skeeto_finale_rescue_hud.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "hud/world/skeeto_tank_rock_notice.h"
extern int g_tankRockNoticeMs;
extern bool g_tankRockNoticeHudAbs;
extern int g_tankRockNoticeHudAlign;
extern int g_tankRockNoticeHudOffX;
extern int g_tankRockNoticeHudOffY;
extern int g_tankRockNoticeHudFont;
extern int g_tankRockNoticeHudScale;

void NoticeHudOnTankRockDisabled();
void NoticeHudClampTankRockNoticeMs();
void ClampTankRockNoticeHud();
void TankRockNoticeHudInvalidateFont();
void TankRockNoticeHudResetPos();