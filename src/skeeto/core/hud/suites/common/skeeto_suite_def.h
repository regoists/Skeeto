#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"
#include "bus/skeeto_host.h"
#include "hud/team/skeeto_team_roster.h"
#include "killfeed/skeeto_killfeed_mod.h"

// What a suite supplies. Shared runtime reads the game, keeps the state and
// calls these in a fixed order; a suite owns only layout, palette and artwork.
namespace hud_suite {
struct Palette { COLORREF paper, muted, ink, healthy, warning, danger; };

struct Loadout {
	const TeamHudSlot& me;
	const int (&kinds)[5];
	int slot, clip, reserve, capacity;
};

// Shared ammo gauge state, already guarded and sized in screen pixels.
struct Gauge {
	Region base, fill, detail, tip;
	int cx, cy, clip;
	float fraction;
	int pulse, ghost;
};

// One-shot kill announcement, with its entry/exit motion already resolved.
struct Announcement {
	const KillFeedEntry& row;
	COLORREF victim;
	const wchar_t* headline;
	int cx, y, lift, reveal, portrait;
	float entering;
};

struct Suite {
	HudSuite id;
	Palette palette;
	float minScale;
	int minWidth, minHeight;   // design units; 0 accepts every screen
	bool italicHeadlines;
	const SuiteArt& (*art)();

	void (*squad)(const TeamHudSlot* const* rows, int n);
	void (*loadoutHeader)();   // drawn before the ammo read; may be null
	void (*gauge)(const Gauge&);
	void (*weapon)(const Loadout&);

	void (*missionHeader)(const char* time);
	void (*threatBackdrop)();  // may be null
	void (*threat)(int index, int mark, int label, int value);
	void (*kills)();
	void (*director)(bool known, int phase);

	int telemetryInset;        // first telemetry line, above the screen bottom
	void (*telemetry)(const wchar_t* text, COLORREF color, int& line);
	void (*clock)(const char* text, int line);

	int (*feedTop)();
	void (*feed)(const KillFeedEntry& row, int index, int& top, COLORREF victim, float motion);
	int (*announcementMargin)();
	void (*announcement)(const Announcement&);
	// Optional per-frame resource check before a suite can take over stock panels.
	bool (*prepare)(bool continuing) = nullptr;
};

#define SKEETO_HUD_SUITE(id, stem) namespace stem##_suite { const Suite& Definition(); }
#include "hud/suites/skeeto_hud_suite_list.inl"
#undef SKEETO_HUD_SUITE

// Null for Off and unknown ids.
const Suite* FindSuite(HudSuite id);
}
