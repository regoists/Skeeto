#pragma once

#include <atomic>

extern std::atomic<unsigned> g_campaignMapEpoch;
extern std::atomic_bool g_campaignRoundReset;
void AlarmCarGlowClear(bool restore);