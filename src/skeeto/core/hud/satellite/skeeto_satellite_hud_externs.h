#pragma once
#include "hud/satellite/skeeto_adren_shove_hud.h"

extern bool g_optWorldFriendlyFireDmgNum;
extern bool g_shoveHudTexture;
extern bool g_optFireGateHud;
extern bool g_fireGateHudReload;
extern bool g_fireGateHudFire;
extern bool g_fireGateHudAbs;
extern int g_fireGateHudOffX;
extern int g_fireGateHudOffY;
extern int g_fireGateHudSize;
extern int g_fireGateHudSide;

void FireGateHudResetPos();
void ClampFireGateHud();
extern bool g_optHazMolotov;
extern bool g_optHazBileJar;
extern bool g_optHazSpitter;
extern int g_hazHudAlign;
extern bool g_hazHudAbs;
extern int g_hazHudOffX;
extern int g_hazHudOffY;
extern int g_hazHudFont;
extern int g_hazHudScale;
extern int g_hazHudLayoutFont;
extern int g_finaleHudAlign;
extern bool g_finaleHudAbs;
extern int g_finaleHudOffX;
extern int g_finaleHudOffY;
extern int g_finaleHudFont;
extern int g_finaleHudScale;
extern int g_finaleHudLayoutFont;

void ClampInteractHud();
void HazHudResetPos();
void ClampHazHud();
void AdrenHudInvalidateFont();
void ShoveHudInvalidateFont();
void HazHudInvalidateFont();
void HazHudClearKind(int kind);