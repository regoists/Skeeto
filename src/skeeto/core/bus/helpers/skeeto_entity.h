#pragma once

struct ClientClass;

extern void* g_entlist;

void* EntGet(int i);
bool EntReadable(void* e);
void* EntNetworkable(int i);
int EntHighestIndex();
const char* EntNetClassName(int i);
ClientClass* EntClientClass(int i);
bool EntNetDormant(int index);
int EntReadIntOr(const void* entity, int offset, int fallback);

bool IsCommonInfectedClass(const char* name);
bool IsWitchClass(const char* name);
