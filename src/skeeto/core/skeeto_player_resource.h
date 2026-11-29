#pragma once

struct TabPrInfectedRow {
	int team;
	int alive;
	int zombieClass;
	int ghost;
};

// Borrowed for the current Paint call. Null selects entity-slot fallback.
void* TabPrFindInfectedResource();
bool TabPrReadInfected(void* resource, int slot, TabPrInfectedRow& row);
