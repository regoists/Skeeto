#pragma once

#include <cstdint>

void* GetIface(const char* mod, const char* name);
void* VGet(void* inst, int idx);
bool IfaceAlive(void* inst);
bool IsExec(void* p);
bool PtrCommitted(const void* p);
bool VtProtectWrite(void** slot, void* neu, void** prevOut);

uintptr_t FindPat(const char* module, const char* pattern);
int CountPat(const char* module, const char* pattern, uintptr_t* out, int maxOut);
