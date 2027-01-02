#include "clientux/combat/skeeto_attack_attribution.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "clientux/combat/skeeto_stagger_hud.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "shared/skeeto_runtime.h"
#include "clientux/combat/skeeto_stagger_hud_externs.h"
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

bool g_optStaggerHud = false;         // local-interaction SI stagger window (single world target)
int g_staggerHudStyle = 0;            // 0=yellow vertical strip (side), 1=hourglass above head

// =============================================================================
// SI stagger window HUD. Event-selected single target from player_shoved;
// Paint samples shove activity (621..643) + optional m_staggerTimer.
// Resolver lives in client_runtime (shared with tank predict / auto-reach).
// =============================================================================

static int g_staggerTrackEnt = 0;
static int g_staggerTrackUid = 0;
static int g_staggerTrackZc = 0;
static DWORD g_staggerProbeUntil = 0;
static bool g_staggerAnimSeen = false;
static int g_staggerAnimSequence = -1;
static unsigned long g_staggerHudFont = 0;

bool StaggerHudHasTarget() {
	return g_staggerTrackEnt > 0;
}

void StaggerHudInvalidateFont() {
	g_staggerHudFont = 0;
}

void StaggerHudClear() {
	g_staggerTrackEnt = 0;
	g_staggerTrackUid = 0;
	g_staggerTrackZc = 0;
	g_staggerProbeUntil = 0;
	g_staggerAnimSeen = false;
	g_staggerAnimSequence = -1;
}

static void StaggerHudTrackVictim(void* ev) {
	if (!g_optStaggerHud || !ev || !IsLocalAttacker(ev)) return;
	const int uid = EvInt(ev, "userid");
	const int ent = EngPlayerForUserID(uid);
	if (ent < 1 || ent > 64) return;
	void* e = EntGet(ent);
	if (!EntReadable(e) || g_offTeam < 0 || g_offTeam > 0x4000) return;
	if (*(int*)((uint8_t*)e + g_offTeam) != 3 || LocalPlayEntIsDead(e)) return;

	if (ent != g_staggerTrackEnt) {
		g_staggerAnimSeen = false;
		g_staggerAnimSequence = -1;
	}
	g_staggerTrackEnt = ent;
	g_staggerTrackUid = uid;
	g_staggerTrackZc = (g_offZombieClass >= 0 && g_offZombieClass <= 0x4000)
		? *(int*)((uint8_t*)e + g_offZombieClass) : 0;
	// The timer may arrive one or two snapshots after the event. Probe only this entity briefly.
	g_staggerProbeUntil = GetTickCount() + 900;
}

void StaggerHudOnPlayerShoved(void* ev) {
	StaggerHudTrackVictim(ev);
}

void StaggerHudOnPlayerDeath(void* ev) {
	if (!ev || g_staggerTrackEnt <= 0) return;
	const int uid = EvInt(ev, "userid");
	const int ent = EngPlayerForUserID(uid);
	if ((uid > 0 && uid == g_staggerTrackUid) || (ent > 0 && ent == g_staggerTrackEnt))
		StaggerHudClear();
}

static bool StaggerHudAnimSample(uint8_t* base, int* seqOut, float* remainFracOut) {
	if (!base || !seqOut || !remainFracOut) return false;
	if (g_offAnimSequence < 0 || g_offAnimSequence > 0x3FF0
		|| g_offAnimCycle < 0 || g_offAnimCycle > 0x3FF0) return false;
	const int* seqP = (const int*)(base + g_offAnimSequence);
	const float* cycleP = (const float*)(base + g_offAnimCycle);
	if (!PtrCommitted(seqP) || !PtrCommitted(cycleP)) return false;
	const int seq = *seqP;
	float cycle = *cycleP;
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
	*seqOut = seq;
	*remainFracOut = 1.f - cycle;
	return true;
}

static float StaggerHudRemainingSeconds(uint8_t* base, float remainFrac) {
	// m_staggerTimer stores its end timestamp in the second float. Use it when
	// the recvprop is available, otherwise retain a bounded visual fallback.
	if (base && g_offStaggerTimer >= 0 && g_offStaggerTimer <= 0x3FF8) {
		const float* endTime = (const float*)(base + g_offStaggerTimer + sizeof(float));
		if (PtrCommitted(endTime)) {
			const float now = EngClientCurTime();
			const float remain = *endTime - now;
			if (now > 0.f && remain == remain && remain > 0.f && remain <= 5.f)
				return remain;
		}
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
	if (!g_optStaggerHud || g_staggerTrackEnt < 1 || g_staggerTrackEnt > 64) return;
	if (!g_run.load(std::memory_order_relaxed) || !g_engine || !EngInGame()) return;
	if (!sequence_activity::Available() || g_offAnimSequence < 0 || g_offAnimCycle < 0) return;

	void* e = EntGet(g_staggerTrackEnt);
	if (!EntReadable(e) || g_offTeam < 0 || *(int*)((uint8_t*)e + g_offTeam) != 3
		|| LocalPlayEntIsDead(e)) {
		StaggerHudClear();
		return;
	}
	int animSeq = -1;
	float frac = 0.f;
	if (!StaggerHudAnimSample((uint8_t*)e, &animSeq, &frac)) {
		// Once the shove activity changes, the SI has entered its next actionable animation.
		if (g_staggerAnimSeen || GetTickCount() > g_staggerProbeUntil)
			StaggerHudClear();
		return;
	}
	g_staggerAnimSeen = true;
	g_staggerAnimSequence = animSeq;

	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	using SzFn = void(__thiscall*)(void*, int*, int*);
	static SzFn s_getSz = nullptr;
	if (!s_getSz) {
		s_getSz = (SzFn)VGet(g_surf, 35);
		if (!s_getSz || !IsExec((void*)s_getSz)) { s_getSz = nullptr; return; }
	}
	s_getSz(g_surf, &sw, &sh);
	if (sw < 80 || sh < 80 || g_offOrigin < 0 || g_offOrigin > 0x4000) return;

	const float* o = (const float*)((const uint8_t*)e + g_offOrigin);
	if (!PtrCommitted(o)) return;
	float world[3] = { o[0], o[1], o[2] };
	float lift = LocalPlayHeadLift(g_staggerTrackZc);
	if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000) {
		const float* vo = (const float*)((const uint8_t*)e + g_offViewOffset);
		if (PtrCommitted(vo) && vo[2] > 20.f && vo[2] < 120.f)
			lift = vo[2] + 2.f;
	}
	world[2] += lift;
	float sx = 0.f, sy = 0.f;
	WorldHudScale scale;
	if (!WorldHudProject(world, &sx, &sy, sw, sh, scale)) return;

	const int widgetW = scale.Px(g_staggerHudStyle == 0 ? 10 : 36);
	const int widgetH = scale.Px(g_staggerHudStyle == 0 ? 58 : 46);
	int x0 = 0, y0 = 0;
	if (g_staggerHudStyle == 0) {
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
		const int classExtra = scale.Px(g_staggerTrackZc == 8 ? 22 : (g_staggerTrackZc == 6 ? 10 : 0));
		x0 = (int)(sx + 0.5f) - widgetW / 2;
		y0 = (int)(sy + 0.5f) - hpBarAbove - hpName - extra - classExtra - widgetH;
	}
	if (x0 < -widgetW || y0 < -widgetH || x0 > sw || y0 > sh) return;

	if (g_staggerHudStyle == 0) {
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
	int seconds = (int)ceilf(StaggerHudRemainingSeconds((uint8_t*)e, frac));
	if (seconds < 1) seconds = 1;
	if (seconds > 5) seconds = 5;
	StaggerHudDrawHourglass(x0 + widgetW / 2, y0, widgetW, widgetH, frac, seconds, 235);
}

static const SkeetoSettingsField kStaggerHudFields[] = {
	SkeetoField("staggerhud", g_optStaggerHud),
	SkeetoField("staggerhud_style", g_staggerHudStyle).Normalize([](int v) -> int { return v < 0 || v > 1 ? 0 : v; }),
};

struct StaggerHudSettingsReg {
	StaggerHudSettingsReg() {
		SkeetoSettingsRegisterFields("stagger_hud", kStaggerHudFields);
	}
};
static StaggerHudSettingsReg g_staggerHudSettingsReg;
