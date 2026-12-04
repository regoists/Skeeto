#pragma once

enum class TabPrField : unsigned {
	Ping,
	Alive,
	Health,
	MaxHealth,
	ZombieClass,
	Ghost,
	Team,
	Incapacitated,
	Connected,
	Count,
};

void TabPrResolveOffsets();
int TabPrHumanSpectatorOffset();
// The resource is borrowed for the current call and never retained by callers.
void* TabPrFindResource();
bool TabPrHasField(TabPrField field);
bool TabPrRead(void* resource, TabPrField field, int slot, int* out);

struct TabPrInfectedRow {
	int team;
	int alive;
	int zombieClass;
	int ghost;
};

// Borrowed for the current Paint call. Null selects entity-slot fallback.
void* TabPrFindInfectedResource();
bool TabPrReadInfected(void* resource, int slot, TabPrInfectedRow& row);
