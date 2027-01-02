#pragma once
#include "hud/team/skeeto_survivor_gear.h"
#include <Windows.h>
#include <cstdint>

// Team roster owned by skeeto_team_hud.cpp. Gather and reset are the only writers.
// Readers use the current sample until the next gather or reset on the Paint thread.

// Tracked remote survivors (world names / world HP / bile / idle links).
constexpr int kTeamHudMax = 16;
// On-screen teammate blood-bar cards and their layout slots.
constexpr int kTeamHudCardMax = 8;
// L4D2 survivor character indices (portraits / glow): Nick..Ellis.
constexpr int kTeamHudCharMax = 8;
constexpr int kTeamHudSelSelf = kTeamHudCardMax;
constexpr int kTeamHudShowAll = 0;
constexpr int kTeamHudShowSelf = 1;

struct TeamHudSlot {
	bool present;
	bool isLocal;
	int idleOwnerUid;
	int ent;
	void* sampledPawn; // identity guard for nameplate projection until the next gather
	int character;
	int hp;
	int maxHp;
	int tempHp;
	bool dead;
	bool incap;
	bool hanging;
	bool third;    // m_bIsOnThirdStrike: second revive done, i.e. black and white
	int cap;       // 0 none, 1 smoker, 2 hunter, 3 jockey, 4 charger carry, 5 charger pummel
	float revive;  // <0 none; 0..1 progress; >1 indeterminate
	float actionProgress; // own generic progress bar: heal/revive/hold-E interaction
	float actionRemain;
	int userid;
	uint32_t steamAccount;
	int capAtk;
	int capAtkUserId;
	wchar_t capAtkName[24];
	int reviveBy;
	int reviveByUserId;
	wchar_t reviveByName[24];
	SurvivorGear gear;
	int intensity;
	wchar_t name[24];
};

// Read-only views of storage private to skeeto_team_hud.cpp; addresses are stable.
extern const TeamHudSlot (&g_teamHudSlots)[kTeamHudMax];
extern const TeamHudSlot& g_teamHudLocal;

// Only the gathered SurvivorBot binding identifies an idle player's body.
// Watching a teammate does not transfer ownership of that teammate's card.
inline const TeamHudSlot* TeamHudIdleBody(int ownerUid) {
	if (ownerUid <= 0) return nullptr;
	for (const auto& slot : g_teamHudSlots)
		if (slot.present && slot.idleOwnerUid == ownerUid) return &slot;
	return nullptr;
}
