#pragma once

void CacheOffloadHudNudge(int dx, int dy);
void CacheOffloadHudPlace(int sw, int sh, int w, int h, int* x, int* y);
void ClampCacheOffloadHud();
bool CacheOffloadHudWanted();
void CacheOffloadHudPaint();
void CacheOffloadHudInvalidateFont();
