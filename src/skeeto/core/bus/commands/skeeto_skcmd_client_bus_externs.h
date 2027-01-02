#pragma once
#include <Windows.h>
#include <cstdint>

extern bool g_optLocalBug;
extern bool g_optLocalCharChange;

void LocalPlaySetCharChangeEnabled(bool on, const char* reason);
int LocalPlayCharacterFromToken(const char* token);
void LocalPlayQueueCharacter(int character);
