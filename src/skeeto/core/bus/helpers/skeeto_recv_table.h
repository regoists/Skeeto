#pragma once

#include <cstdint>

struct RecvTable { void* props; int nProps; void* pad; const char* name; };
struct ClientClass { void* c0; void* c1; const char* name; RecvTable* table; ClientClass* next; int id; };

uint8_t* FindRecvProp(RecvTable* table, const char* propName);
int FindOffset(RecvTable* table, const char* propName);
