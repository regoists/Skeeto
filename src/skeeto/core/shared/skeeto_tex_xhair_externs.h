#pragma once

#include "shared/skeeto_tex_xhair.h"

extern char g_texXhairList[kTexXhairMax][80];
extern int g_texXhairCount;

void TexXhairRefreshList();
int TexXhairIndexOf(const char* mat);
const char* TexXhairPickCurrent();
void TexXhairForgetBinding();
void TexXhairClearRetry();
void TexXhairRebind();
void SurfDrawTexXhair();
