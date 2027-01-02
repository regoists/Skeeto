#pragma once
// Shared KillFeed victim-kind helpers used by KillFeed and chapter stats.
#include <cstring>

constexpr int kKfVicPlayer = 0, kKfVicHunter = 1, kKfVicSmoker = 2, kKfVicBoomer = 3,
	kKfVicSpitter = 4, kKfVicJockey = 5, kKfVicCharger = 6, kKfVicTank = 7, kKfVicWitch = 8;

inline int KillFeedVicKind(const char* vn) {
	if (!vn || !vn[0]) return kKfVicPlayer;
	if (!_stricmp(vn, "Hunter")) return kKfVicHunter;
	if (!_stricmp(vn, "Smoker")) return kKfVicSmoker;
	if (!_stricmp(vn, "Boomer")) return kKfVicBoomer;
	if (!_stricmp(vn, "Spitter")) return kKfVicSpitter;
	if (!_stricmp(vn, "Jockey")) return kKfVicJockey;
	if (!_stricmp(vn, "Charger")) return kKfVicCharger;
	if (!_stricmp(vn, "Tank")) return kKfVicTank;
	if (!_stricmp(vn, "Witch")) return kKfVicWitch;
	return kKfVicPlayer;
}

inline void KillFeedVicRgb(int kind, int* r, int* g, int* b) {
	switch (kind) {
	case kKfVicSmoker: *r = 235; *g = 76; *b = 76; return;
	case kKfVicBoomer: *r = 185; *g = 210; *b = 80; return;
	case kKfVicHunter: *r = 92; *g = 151; *b = 255; return;
	case kKfVicSpitter: *r = 90; *g = 230; *b = 90; return;
	case kKfVicJockey: *r = 255; *g = 157; *b = 62; return;
	case kKfVicCharger: *r = 170; *g = 145; *b = 190; return;
	case kKfVicTank: *r = 255; *g = 186; *b = 150; return;
	case kKfVicWitch: *r = 255; *g = 150; *b = 170; return;
	default: *r = 210; *g = 214; *b = 226; return;
	}
}
