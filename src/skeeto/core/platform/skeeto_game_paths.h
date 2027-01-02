#pragma once

#include <cstddef>

// Bootstrap initializes the asset directory before settings, workers or hooks.
// The game root is separate from its left4dead2 content directory.
void InitGamePaths(const wchar_t* bootRoot);
extern const char* const g_gameL4d2Dir;
void SkeetoGameRoot(char* out, size_t n);
