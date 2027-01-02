#pragma once
#include <atomic>

// The map name is the last accepted chapter, not a connection or liveness test.
// Only the game thread reads it. Epoch observers must never reuse a stale entity,
// even if the next world has the same map name or recycled handles.
extern char g_lastChapterMap[64];
extern std::atomic<unsigned> g_campaignMapEpoch;
extern std::atomic_bool g_hudPostMissionQuiet;
extern bool g_worldHudRealism;
