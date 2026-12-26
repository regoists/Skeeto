#pragma once

#include "shared/skeeto_tex_xhair.h"
#include <Windows.h>

// Texture crosshair: material list, binding, retry and Surface draw.
// Owned by skeeto_xhair_texture.cpp. Paint thread only.

extern char g_texXhairList[kTexXhairMax][80];
extern int g_texXhairCount;
extern unsigned int g_texXhairInvalidations;

enum class TexXhairGroup { Presets, Bo6, Bo7, Custom };
struct TexXhairSelection {
	TexXhairGroup group;
	int index; // Zero-based within the group, -1 if unset or missing.
	int count;
	const char* name; // Borrows the selected material until the next change.
};

void TexXhairRefreshList();
TexXhairSelection TexXhairCurrentSelection();
bool TexXhairCycle(bool byGroup, int step);
int TexXhairIndexOf(const char* mat);
const char* TexXhairPickCurrent();
void TexXhairForgetBinding();
void TexXhairClearRetry();
void TexXhairRebind();
bool TexXhairNoteFault(int id, bool immediate);
void SurfDrawTexXhair();
