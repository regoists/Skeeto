#pragma once
struct PlayerInfo;

constexpr int kTeamHudCharMax = 8;

// Borrowed only for the current gather. No pointers to PlayerInfo enter a published card.
struct SurvivorIdentity {
	void* pawn;
	int ent;
	int character;
	const PlayerInfo* player;
};

const wchar_t* TeamHudCharName(int ch);
// Portraits retain an explicit L4D1 ID. TAB can prefer an exact stock model.
int TeamHudResolveAvatarProp(void* e, int rawProp, const PlayerInfo* playerInfo);
int TeamHudTabCharacter(void* e, const PlayerInfo& playerInfo);
void ResolveSurvivorCast(SurvivorIdentity* rows, int count);
void ResetSurvivorCast();
