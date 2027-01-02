#pragma once

// Handle lookups require the current entity generation.
int EntIndexFromHandle(int h);
void* EntFromHandle(int h);
void* EntFromHandleStrict(int h); // game/Paint only; requires the exact current handle
int EntGetRefHandle(void* entity); // game/Paint only; returns 0 when unavailable
bool HandleLookupUsable();

// Zero until proven, 1 for supported lookup, -1 when rejected.
extern int g_handleLookupState;

int EntReadHandleIndex(void* e, int off);
