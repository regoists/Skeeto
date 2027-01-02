#pragma once
#include "hud/team/skeeto_survivor_gear.h"
#include "hud/team/skeeto_survivor_identity.h"
#include <Windows.h>
#include <cstdint>

// Team roster owned by skeeto_team_roster.cpp. Gather and reset are the only writers.
// Readers use the current sample until the next gather or reset on the Paint thread.

// Tracked remote survivors (world names / world HP / bile / idle links).
constexpr int kTeamHudMax = 16;
// On-screen teammate blood-bar cards and their layout slots.
constexpr int kTeamHudCardMax = 8;
constexpr int kTeamHudSelSelf = kTeamHudCardMax;
constexpr int kTeamHudShowAll = 0;
constexpr int kTeamHudShowSelf = 1;

constexpr int kTeamCapCharger = 4;
constexpr int kTeamCapChargerPummel = 5;
constexpr int kTeamCapHunter = 2;
constexpr int kTeamCapJockey = 3;
constexpr int kTeamCapNone = 0;
constexpr int kTeamCapSmoker = 1;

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

// Read-only views of storage private to skeeto_team_roster.cpp; addresses are stable.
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

// TAB takes its own player sample. Only the team roster substitutes a confirmed idle owner.
enum class SurvivorName { Player, IdleOwner };
void SampleSurvivorStatus(TeamHudSlot& slot, const SurvivorIdentity& who, bool isLocal, SurvivorName name);

// Both fields are negative on a failed read. After the action expires, a valid
// revive remains at 100% while the timed interaction has no remaining value.
struct SurvivorProgress {
	float fraction = -1.f;
	float remaining = -1.f;
	float TimedFraction() const { return remaining < 0.f ? -1.f : fraction; }
};
SurvivorProgress ReadSurvivorProgress(void* pawn);

bool TeamHudEntityPaintWanted();
bool TeamHudRosterFresh();
bool TeamHudSteamAvatarsWanted();
int TeamHudSteamAvatarAccounts(uint32_t* accounts, int capacity);
void TeamHudGather(bool suiteProgress);
void TeamHudResetRuntimeState();
void TeamHudResetSurvivorSetCache();
