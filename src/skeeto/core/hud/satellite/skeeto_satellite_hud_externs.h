#pragma once
#include "hud/satellite/skeeto_adren_shove_hud.h"
#include "hud/satellite/skeeto_fire_gate_hud.h"
#include "hud/satellite/skeeto_haz_hud.h"

extern bool g_optWorldFriendlyFireDmgNum;
extern bool g_shoveHudTexture;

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