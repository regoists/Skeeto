#include "clientux/combat/skeeto_attack_attribution.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "clientux/combat/skeeto_stagger_hud.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "shared/skeeto_runtime.h"
#include "settings/skeeto_settings_registry.h"
#include "hud/shared/skeeto_status_fonts.h"
#include "clientux/combat/skeeto_si_health.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/engine/skeeto_sequence_activity.h"
#include "bus/helpers/skeeto_memread.h"
#include <algorithm>
#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <cstdint>

static StaggerHudSettings staggerHud{};
const StaggerHudSettings& g_staggerHud = staggerHud;

// A local shove starts a short wait for the target's animation to replicate.
struct StaggerTarget {
	int entity = 0, userId = 0, zombieClass = 0;
	const void* pawn = nullptr; // Identity only. Paint resolves a fresh pointer on every use.
	DWORD probeStart = 0;
	bool animationSeen = false;
};
static StaggerTarget target;
static unsigned long g_staggerHudFont = 0;

bool StaggerHudHasTarget() {
	return target.entity > 0;
}

void StaggerHudInvalidateFont() {
	g_staggerHudFont = 0;
}

void StaggerHudClear() {
	target = {};
}

void StaggerHudToggle() {
	staggerHud.enabled = !staggerHud.enabled;
	if (!staggerHud.enabled) StaggerHudClear();
}

void StaggerHudCycleStyle() {
	staggerHud.style = !staggerHud.style;
}

static bool IsLiveInfected(void* entity) {
	int team;
	return EntReadable(entity) && EntRead(entity, g_offTeam, &team) && team == 3 && !LocalPlayEntIsDead(entity);
}

void StaggerHudOnPlayerShoved(void* ev) {
	if (!staggerHud.enabled || !ev || !IsLocalAttacker(ev)) return;
	const int uid = EvInt(ev, "userid");
	const int ent = EngPlayerForUserID(uid);
	if (ent < 1 || ent > 64) return;
	void* e = EntGet(ent);
	if (!IsLiveInfected(e)) return;

	if (ent != target.entity || uid != target.userId || e != target.pawn) target.animationSeen = false;
	target.entity = ent;
	target.userId = uid;
	target.pawn = e;
	if (!EntRead(e, g_offZombieClass, &target.zombieClass)) target.zombieClass = 0;
	// The timer may arrive one or two snapshots after the event. Probe only this entity briefly.
	target.probeStart = GetTickCount();
}

void StaggerHudOnPlayerSpawn(int slot) {
	// The same address and userid may represent the next life of this player.
	if (slot > 0 && slot == target.entity) StaggerHudClear();
}

void StaggerHudOnPlayerDeath(void* ev) {
	if (!ev || target.entity <= 0) return;
	const int uid = EvInt(ev, "userid");
	const int ent = EngPlayerForUserID(uid);
	if ((uid > 0 && uid == target.userId) || (ent > 0 && ent == target.entity))
		StaggerHudClear();
}

static bool StaggerHudAnimSample(void* base, float& remainFrac) {
	if (g_offAnimSequence < 0 || g_offAnimSequence > 0x3FF0
		|| g_offAnimCycle < 0 || g_offAnimCycle > 0x3FF0) return false;
	int seq;
	float cycle;
	if (!EntRead(base, g_offAnimSequence, &seq) || !EntRead(base, g_offAnimCycle, &cycle)) return false;
	if (!(cycle == cycle) || cycle < -0.05f || cycle > 1.25f)
		return false;
	const auto activity = sequence_activity::Read(base, seq);
	if (activity.fault) {
		Log("staggerhud sequence-activity call fault; disabled");
		return false;
	}
	// L4D2 shared activities 621..643: all four shove directions, melee/bat/chainsaw,
	// wall impacts and seated shove variants. Engine IDs are global, not model sequence IDs.
	if (activity.id < 621 || activity.id > 643) return false;
	if (cycle < 0.f) cycle = 0.f;
	if (cycle > 1.f) cycle = 1.f;
	remainFrac = 1.f - cycle;
	return true;
}

static float StaggerHudRemainingSeconds(const void* base, float remainFrac) {
	// m_staggerTimer stores its end timestamp in the second float. Use it when
	// the recvprop is available, otherwise retain a bounded visual fallback.
	float endTime;
	if (g_offStaggerTimer >= 0 && g_offStaggerTimer <= 0x3FF8
		&& EntRead(base, g_offStaggerTimer + sizeof(float), &endTime)) {
		const float now = EngClientCurTime();
		const float remain = endTime - now;
		if (now > 0.f && remain == remain && remain > 0.f && remain <= 5.f)
			return remain;
	}
	return remainFrac * 2.f;
}

static void StaggerHudDrawHourglass(int cx, int top, int w, int h, float remainFrac, int seconds, int alpha) {
	if (w < 8 || h < 10) return;
	const COLORREF ink = seconds <= 1 ? RGB(255, 83, 69) : RGB(255, 206, 70);
	skfinish::Funnel(cx - w/2, top, w, h, remainFrac, ink, alpha);
	wchar_t countdown[8]{};
	swprintf_s(countdown, L"%d", seconds);
	// At half depth scale the hourglass is 23 px high. Keep its single
	// digit legible inside the original silhouette, even at that distance.
	const int tall = (std::max)(kSurfOwnedFontMinPx, h * 2 / 5);
	const int tx = cx - skfinish::DigitsWidth(tall, countdown) / 2;
	const int ty = top + h / 9;
	if (!skfinish::Digits(tx, ty, tall, RGB(255, 255, 255), countdown, alpha))
		SurfTextAt(g_staggerHudFont, cx - SurfTextWFont(g_staggerHudFont, countdown) / 2,
			ty, RGB(255, 255, 255), countdown);
}

void StaggerHudPaint() {
	if (!staggerHud.enabled || target.entity < 1 || target.entity > 64) return;
	if (!g_run.load(std::memory_order_relaxed) || !g_engine || !EngInGame()) return;
	if (!sequence_activity::Available() || g_offAnimSequence < 0 || g_offAnimCycle < 0) return;

	void* e = EntGet(target.entity);
	if (e != target.pawn || !IsLiveInfected(e)) {
		StaggerHudClear();
		return;
	}
	float frac = 0.f;
	if (!StaggerHudAnimSample(e, frac)) {
		// Once the shove activity changes, the SI has entered its next actionable animation.
		if (target.animationSeen || GetTickCount() - target.probeStart > 900u)
			StaggerHudClear();
		return;
	}
	target.animationSeen = true;

	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	float world[3], view[3];
	if (!EntReadBlock(e, g_offOrigin, world, sizeof(world))) return;
	float lift = LocalPlayHeadLift(target.zombieClass);
	if (EntReadBlock(e, g_offViewOffset, view, sizeof(view)) && view[2] > 20.f && view[2] < 120.f)
		lift = view[2] + 2.f;
	world[2] += lift;
	float sx = 0.f, sy = 0.f;
	WorldHudScale scale;
	if (!WorldHudProject(world, &sx, &sy, sw, sh, scale)) return;

	const int widgetW = scale.Px(staggerHud.style == 0 ? 10 : 36);
	const int widgetH = scale.Px(staggerHud.style == 0 ? 58 : 46);
	int x0 = 0, y0 = 0;
	if (staggerHud.style == 0) {
		const int sideGap = scale.Px(34);
		const bool placeRight = (int)sx + sideGap + widgetW <= sw - 4;
		x0 = placeRight ? (int)sx + sideGap : (int)sx - sideGap - widgetW;
		y0 = (int)sy - widgetH / 2 - scale.Px(10);
	} else {
		// Head-centered, above the SI HP world HUD: bar at sy-14, optional
		// name/value text above the bar. Extra gap keeps the two from touching.
		// Tank/Charger HP uses extra world lift; keep the same classes higher here.
		const int hpBarAbove = scale.Px(16);
		const int hpName = (g_hudFontTall > 0 ? g_hudFontTall : 16) + 4;
		const int extra = scale.Px(12);
		const int classExtra = scale.Px(target.zombieClass == 8 ? 22 : (target.zombieClass == 6 ? 10 : 0));
		x0 = (int)(sx + 0.5f) - widgetW / 2;
		y0 = (int)(sy + 0.5f) - hpBarAbove - hpName - extra - classExtra - widgetH;
	}
	if (x0 < -widgetW || y0 < -widgetH || x0 > sw || y0 > sh) return;

	if (staggerHud.style == 0) {
		const int trackX = x0 + 1;
		const int trackY = y0;
		const int trackW = scale.Px(7);
		const int trackH = widgetH;
		int fillH = (int)(trackH * frac + 0.5f);
		if (fillH < 0) fillH = 0;
		if (fillH > trackH) fillH = trackH;
		SurfColor(0, 0, 0, 165);
		SurfFill(trackX - 2, trackY - 2, trackX + trackW + 2, trackY + trackH + 2);
		SurfColor(36, 39, 30, 220);
		SurfFill(trackX, trackY, trackX + trackW, trackY + trackH);
		if (fillH > 0) {
			const int fillTop = trackY + trackH - fillH;
			SurfColor(255, 205, 48, 248);
			SurfFill(trackX, fillTop, trackX + trackW, trackY + trackH);
			SurfColor(255, 249, 184, 220);
			SurfFill(trackX, fillTop, trackX + trackW, fillTop + 2);
		}
		SurfColor(255, 224, 88, 115);
		SurfFill(trackX - 2, trackY, trackX, trackY + trackH);
		return;
	}

	if (!g_staggerHudFont)
		g_staggerHudFont = SurfAcquireFixedFont<18, 800, 0x010 | 0x080 | 0x200>(); // antialias + drop shadow + outline
	if (!g_staggerHudFont) return;
	int seconds = (int)ceilf(StaggerHudRemainingSeconds(e, frac));
	if (seconds < 1) seconds = 1;
	if (seconds > 5) seconds = 5;
	StaggerHudDrawHourglass(x0 + widgetW / 2, y0, widgetW, widgetH, frac, seconds, 235);
}

static const SkeetoSettingsField kStaggerHudFields[] = {
	SkeetoField("staggerhud", staggerHud.enabled),
	SkeetoField("staggerhud_style", staggerHud.style).Normalize([](int v) -> int { return v < 0 || v > 1 ? 0 : v; }),
};

struct StaggerHudSettingsReg {
	StaggerHudSettingsReg() {
		SkeetoSettingsRegisterFields("stagger_hud", kStaggerHudFields);
	}
};
static StaggerHudSettingsReg g_staggerHudSettingsReg;
