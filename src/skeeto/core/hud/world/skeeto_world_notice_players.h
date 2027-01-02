#pragma once

inline constexpr int kWorldNoticePlayerMax = 64;
void* WorldNoticeSurvivorPawn(int ent);

// An entity index can be reassigned before the marker expires. The sampled
// pointer is an identity token only. Project the newly resolved pawn.
struct WorldNoticePlayer {
	int ent = 0;
	const void* sampledPawn = nullptr;
};

inline const void* WorldNoticeCurrentPawn(WorldNoticePlayer player) {
	const void* current = WorldNoticeSurvivorPawn(player.ent);
	return current == player.sampledPawn ? current : nullptr;
}
