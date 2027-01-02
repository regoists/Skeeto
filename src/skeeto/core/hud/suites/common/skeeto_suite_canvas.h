#pragma once
// Frame state and design-unit drawing shared by the suite layouts.
#include "hud/suites/common/skeeto_suite_def.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_voice_speakers.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "shared/skeeto_ui_text.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace hud_suite {
struct Frame {
	float scale;
	int w, h, centerX, centerY;
	const Suite* suite;
	const Atlas* atlas;
	DWORD now;
	SurfOwnedHudFont name, caption, title, micro;
	const TeamHudSlot* self;
	VoiceSpeakers speakers;
	int px(int v) const { return int(v*scale + .5f); }

	// Measure the actual row, including any map-dependent shift and roster wrap.
	bool measuring;
	RECT extent;
	void include(int x, int y, int right, int bottom) {
		if (!measuring) return;
		if (extent.right <= extent.left) extent = {x,y,right,bottom};
		else {
			if (x < extent.left) extent.left = x;
			if (y < extent.top) extent.top = y;
			if (right > extent.right) extent.right = right;
			if (bottom > extent.bottom) extent.bottom = bottom;
		}
	}
};
inline Frame ui{};

// The active suite's palette, assigned before its atlas is acquired.
inline Palette colors{};
inline const COLORREF& Paper = colors.paper;
inline const COLORREF& Muted = colors.muted;
inline const COLORREF& Ink = colors.ink;
inline const COLORREF& Mint = colors.healthy;
inline const COLORREF& Gold = colors.warning;
inline const COLORREF& Coral = colors.danger;

// Font epoch at which a suite's texture draw failed; held until it changes.
inline std::array<int,int(HudSuite::Count)> failedEpoch = [] {
	std::array<int,int(HudSuite::Count)> epochs{};
	epochs.fill(-1);
	return epochs;
}();

struct HealthTrail {
	void* pawn;
	int userid, capacity, last, peak;
	DWORD seen, hit;
};
inline std::array<HealthTrail,kTeamHudCardMax+1> trails{};

struct Level {
	DWORD sampled;
	int chapter, total;
	wchar_t name[80];
	wchar_t lines[8][80];
	int lineCount, width, fontEpoch;
};
inline Level level{};

void tint(COLORREF c, int a);
void box(int x, int y, int w, int h, COLORREF c, int a = 255);
// Source-pixel rectangle from the atlas to screen pixels.
void blit(Region r, int x, int y, int w, int h, COLORREF c, int alpha,
	bool mirror = false, bool flip = false);
void soft(int mark, int x, int y, int w, int h, COLORREF c, int alpha,
	bool mirror=false, bool flip=false);
void stamp(int mark, int x, int y, COLORREF c, int alpha=255, int from=0, int to=-1);
// Reserve a badge only for an active speaker. Centered layouts include it
// in the measured title span before positioning adjacent status icons.
constexpr int voiceSpan = 34;
bool speaking(const TeamHudSlot& slot);
void survivorLabel(const TeamHudSlot& slot, const SurfOwnedHudFont& font, int x, int cy,
	int width, const wchar_t* text, COLORREF color, bool right = false);
int label(const SurfOwnedHudFont& font, int x, int cy, int width, const wchar_t* text,
	COLORREF color, bool right = false);
int digits(int x, int cy, int h, const char* value, COLORREF c, bool right = false);
int number(int x, int cy, int h, int value, COLORREF c, bool right=false, bool pad=false);
void centeredNumber(int x,int cy,int h,int value,COLORREF color,bool pad=false);
void icon(int x, int y, int w, int h, int kind, const char* melee = nullptr);

COLORREF condition(const TeamHudSlot& s);
const wchar_t* status(const TeamHudSlot& s);
int health(const TeamHudSlot& s);
struct HealthSpan {
	int solid, total, peak, fade;
};
HealthSpan healthSpan(const TeamHudSlot& s,int index,int w);
HealthSpan healthSpan(const TeamHudSlot& s,int index,int w,int capacity,int value);
void healthRail(const TeamHudSlot& s, int index, int x, int y);
void intensity(const TeamHudSlot& s, int x, int y, int meter = Rhythm, int track = 68);
// Survivors other than the local one, honouring the self-only component.
int teammates(const TeamHudSlot** rows);
void missionTitle(int tx,int cy,int available);
COLORREF threatColor(int mark, int value);
COLORREF phaseColor(int phase);
void killCaptions(const wchar_t* (&captions)[5]);
int feedWidth(const SurfOwnedHudFont& font,const wchar_t* text,int limit);
void centeredTelemetry(const wchar_t* text,COLORREF color,int& line);
void feedWeapon(const KillFeedEntry& row,int cx,int cy,int width);
void toastFace(const Announcement& a, int x);

inline COLORREF gaugeColor(float fraction, COLORREF normal) {
	return fraction<=.15f ? Coral : fraction<=.33f ? Gold : normal;
}
void gaugePointer(const Gauge& g, int x, int y, COLORREF c);
// The right-hand column gauge: bed, ghost, engraving and the live crop.
struct VerticalGauge { int x, y, skip, markerX; };
VerticalGauge verticalGauge(const Gauge& g, int dx, COLORREF trim, COLORREF color);
}
