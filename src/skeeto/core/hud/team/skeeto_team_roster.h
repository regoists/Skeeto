#pragma once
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
enum TeamWep : int {
	TW_None = 0,
	TW_Pistol, TW_Magnum, TW_Melee, TW_Saw,
	TW_Smg, TW_SmgS, TW_Mp5,
	TW_Pump, TW_Chrome, TW_Auto, TW_Spas,
	TW_M16, TW_Ak, TW_Scar, TW_Sg, TW_M60,
	TW_Hunt, TW_Mil, TW_Scout, TW_Awp, TW_GL,
	TW_Molly, TW_Pipe, TW_Bile,
	TW_Kit, TW_Defib, TW_Exp, TW_Inc,
	TW_Pills, TW_Adren,
	TW_Carry,
	TW_Count
};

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
	int wep;
	int side;
	int clip;
	int ammo;
	int sideClip; // secondary gun magazine (-1 if none / melee)
	int priWepIdx;
	int sideWepIdx;
	int nadeIdx, kitIdx, pillsIdx;
	int nade;
	bool nadeValid;
	int kit;
	int pills;
	int intensity;
	char melee[24];
	wchar_t name[24];
};
struct ModelNameCacheEntry {
	int idx;
	char name[80];
};
struct TeamHudGearCache {
	void* pawn;
	DWORD nextReadAt;
	TeamHudSlot gear;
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
