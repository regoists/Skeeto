#pragma once

#include <atomic>

// Paint publishes each observation separately, not as a coherent frame.
// No entity pointer survives the sample. Unknown fields stay at -1.
struct PaintLocalPawn {
	std::atomic<int> index{0};
	std::atomic<int> lifeState{-1};
	std::atomic<int> team{-1};
	std::atomic<int> observerMode{-1};

	bool IsActiveSurvivor() const {
		return lifeState.load(std::memory_order_relaxed) == 0
			&& team.load(std::memory_order_relaxed) == 2
			&& observerMode.load(std::memory_order_relaxed) == 0;
	}
};

extern const PaintLocalPawn& g_paintPawn;
