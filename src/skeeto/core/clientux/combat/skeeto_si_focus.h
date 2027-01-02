#pragma once

#include <cstdint>

// The bar follows one life. A local hit only confirms follow-up attribution
// for a short window and does not renew when an HP update reuses that lock.
struct SiHealthBar {
	int slot = 0;
	int userId = 0;
	const void* pawn = nullptr;
	unsigned spawn = 0;
	int health = 0, maximum = 1;
	int zombieClass = 0;
	std::uint32_t shownAt = 0;
	wchar_t name[32]{};

	bool Active(std::uint32_t now) const {
		return slot > 0 && now - shownAt <= 3500u;
	}
};

struct SiLocalHit {
	int slot = 0;
	const void* pawn = nullptr;
	unsigned generation = 0;
	std::uint32_t at = 0;
	unsigned spawn = 0;

	bool Matches(int candidate, const void* entity, unsigned revision, unsigned currentSpawn, std::uint32_t now) const {
		return slot == candidate && pawn == entity && generation == revision
			&& spawn == currentSpawn && now - at <= 400u;
	}
};
