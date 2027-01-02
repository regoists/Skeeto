#pragma once
#include "bus/helpers/skeeto_engine_commands.h"
#include <cstdlib>
#include <cstring>

inline bool SkCmdParseBoundedAt(const int* cmd, int index, int lo, int hi, int* out) {
    if (!out) return false;
    // CmdArg returns an empty string for missing, null or out-of-range arguments.
    const char* s = CmdArg(cmd, index);
    if (!s[0]) return false;
    char* end = nullptr;
    const long v = strtol(s, &end, 10);
    if (!end || *end != 0 || v < lo || v > hi) return false;
    *out = (int)v;
    return true;
}

inline bool SkCmdToggleOrSet(int* cmd, bool current, bool* value) {
    if (!value) return false;
    if (CmdArgC(cmd) < 2) {
        *value = !current;
        return true;
    }
    const char* arg = CmdArg(cmd, 1);
    if (!strcmp(arg, "1") || !_stricmp(arg, "on")) {
        *value = true;
        return true;
    }
    if (!strcmp(arg, "0") || !_stricmp(arg, "off")) {
        *value = false;
        return true;
    }
    return false;
}
