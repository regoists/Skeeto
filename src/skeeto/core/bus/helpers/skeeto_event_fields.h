#pragma once

const char* EvName(void* ev);
bool EvBool(void* ev, const char* k, bool def = false);
float EvFloat(void* ev, const char* k, float def = 0.f);
int EvInt(void* ev, const char* k, int def = 0);
const char* EvStr(void* ev, const char* k, const char* def = "");
