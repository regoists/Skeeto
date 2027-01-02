#pragma once

// Persisted by skeeto_background_settings.cpp, independent of the decoder.
extern bool g_optBackgroundEngine;
extern bool g_optBackgroundRandomStart;
extern int g_optBackgroundMp4Advance;
extern char g_backgroundId[64];
extern int g_backgroundFit;
extern int g_backgroundVolume;

void BackgroundRememberAsset(const char* id);
