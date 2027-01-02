#pragma once

#include <cstring>

// Read on the game thread. Each sample owns its text, including named
// mutations. An empty name means the current mode could not be observed.
struct MatchMode {
	char name[64]{};

	bool Is(const char* token) const { return std::strcmp(name, token) == 0; }
	bool IsCampaign() const { return Is("coop") || Is("realism"); }
};

enum class MatchDifficulty { Unavailable, Easy, Normal, Hard, Expert };

MatchMode ReadMatchMode();
MatchDifficulty ReadMatchDifficulty();
