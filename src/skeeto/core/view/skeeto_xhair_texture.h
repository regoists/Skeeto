#pragma once

#include "shared/skeeto_tex_xhair.h"
#include <Windows.h>

// Texture crosshair: material list, binding, retry and Surface draw.
// Owned by skeeto_xhair_texture.cpp. Paint thread only.

extern char g_texXhairList[kTexXhairMax][80];
extern int g_texXhairCount;
extern unsigned int g_texXhairInvalidations;

void TexXhairRefreshList();
int TexXhairIndexOf(const char* mat);
const char* TexXhairPickCurrent();
void TexXhairForgetBinding();
void TexXhairClearRetry();
void TexXhairRebind();
bool TexXhairNoteFault(int id, bool immediate);
void SurfDrawTexXhair();
