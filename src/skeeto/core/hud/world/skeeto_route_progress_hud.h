#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

extern bool g_optRouteProgressHud;
extern int g_routeProgressMode; // 0: threshold notices, 1: live percentage
extern bool g_routeProgressAbs;
extern int g_routeProgressX;
extern int g_routeProgressY;
extern bool g_routeProgressSound;
void RouteProgressSettingsResetDefaults();
void RouteProgressHudPaint();
