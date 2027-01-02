#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_event_player.h"
#include "hud/world/skeeto_rescue_notice.h"
#include "hud/world/skeeto_world_notice_players.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "hud/team/skeeto_mate_alert.h"
#include "shared/skeeto_animation_clock.h"

#include <cstring>

bool g_optWorldRescue = false;
static WorldNoticeState g_worldRescueNotice{};
static int g_worldControlledBy = 0;
static int g_worldPinKind = 0;
static int g_worldRescueCandidate = 0;
static DWORD g_worldRescueCandidateAt = 0;
static DWORD g_worldControlPollAt = 0;
static DWORD g_worldPinArmedAt = 0;
static DWORD g_worldPinReleaseAt = 0;
static int g_worldRecentController = 0;
static int g_worldRecentPinKind = 0;
static DWORD g_worldControlledRecentUntil = 0;
static int g_worldPendingShoveHelper = 0;
static int g_worldPendingShoveTarget = 0;
static DWORD g_worldPendingShoveAt = 0;
static int g_worldPendingKillVictim = 0;
static int g_worldPendingKillHelper = 0;
static DWORD g_worldPinProbeUntil = 0;
static constexpr DWORD kWorldPinPollMs = 200;
static constexpr DWORD kWorldPinArmMs = 500;
static constexpr DWORD kWorldPinKillWaitMs = 200;
static constexpr DWORD kWorldPinKillGraceMs = 1200;
static constexpr DWORD kWorldPinShoveMs = 3000;

static bool WorldNoticeEventIsLocal(void* ev, const char* key, const char* fallbackKey = nullptr) {
	const int local = EngLocal();
	return local > 0 && EventPlayerSlot(ev, key, fallbackKey) == local;
}

// Screen "关键保护" shares the badge. The world marker still draws only when
// g_optWorldRescue is on.
static bool RescueTrackWanted() {
	return g_optWorldRescue || g_optMateSave;
}

static void WorldNoticeClearActivePin() {
	g_worldControlledBy = 0;
	g_worldPinKind = 0;
	g_worldRescueCandidate = 0;
	g_worldRescueCandidateAt = 0;
	g_worldControlPollAt = 0;
	g_worldPinArmedAt = 0;
	g_worldPinReleaseAt = 0;
	g_worldRecentController = 0;
	g_worldRecentPinKind = 0;
	g_worldControlledRecentUntil = 0;
}

static void WorldNoticeClearPending() {
	g_worldPendingShoveHelper = 0;
	g_worldPendingShoveTarget = 0;
	g_worldPendingShoveAt = 0;
	g_worldPendingKillVictim = 0;
	g_worldPendingKillHelper = 0;
	g_worldPinProbeUntil = 0;
}

void WorldRescueReset() {
	g_worldRescueNotice = {};
	WorldNoticeClearActivePin();
	WorldNoticeClearPending();
}

void WorldRescueOptionsChanged() {
	if (!RescueTrackWanted()) WorldRescueReset();
	else if (!g_optWorldRescue) g_worldRescueNotice = {};
}

void WorldRescueForgetPlayer(int slot) {
	if (!RescueTrackWanted()) return;
	if (g_worldRescueNotice.player.ent == slot) g_worldRescueNotice = {};
	if (g_worldControlledBy == slot || g_worldRecentController == slot) WorldNoticeClearActivePin();
	if (g_worldRescueCandidate == slot) {
		g_worldRescueCandidate = 0;
		g_worldRescueCandidateAt = 0;
	}
	if (g_worldPendingShoveHelper == slot || g_worldPendingShoveTarget == slot) {
		g_worldPendingShoveHelper = 0;
		g_worldPendingShoveTarget = 0;
		g_worldPendingShoveAt = 0;
	}
	if (g_worldPendingKillHelper == slot || g_worldPendingKillVictim == slot) {
		g_worldPendingKillHelper = 0;
		g_worldPendingKillVictim = 0;
	}
	if (!g_worldPendingShoveHelper && !g_worldPendingKillVictim) g_worldPinProbeUntil = 0;
}

void WorldRescueToggle() {
	g_optWorldRescue = !g_optWorldRescue;
	WorldRescueOptionsChanged();
}

WorldNoticeState WorldRescueSnapshot(DWORD now) {
	if (!g_optWorldRescue) return {};
	WorldNoticeRefresh(g_worldRescueNotice, now);
	return g_worldRescueNotice;
}

static bool WorldNoticeReadLocalPin(int* entOut, int* kindOut) {
	const int local = EngLocal();
	void* me = local > 0 ? EntGet(local) : nullptr;
	if (!EntReadable(me)) return false;
	const int offsets[] = { g_offTongueOwner, g_offPounceAttacker, g_offJockeyAttacker,
		g_offCarryAttacker, g_offPummelAttacker };
	const int kinds[] = { kWorldPinTongue, kWorldPinPounce, kWorldPinJockey,
		kWorldPinCharger, kWorldPinCharger };
	for (int i = 0; i < 5; ++i) {
		const int ent = EntReadHandleIndex(me, offsets[i]);
		if (ent > 0 && ent <= kWorldNoticePlayerMax) {
			if (entOut) *entOut = ent;
			if (kindOut) *kindOut = kinds[i];
			return true;
		}
	}
	return false;
}

static void WorldNoticeRememberPin(int controller, int kind) {
	if (controller <= 0 || controller > kWorldNoticePlayerMax) return;
	if (controller != g_worldControlledBy) {
		g_worldRescueCandidate = 0;
		g_worldRescueCandidateAt = 0;
		g_worldPinArmedAt = GetTickCount();
	}
	g_worldControlledBy = controller;
	g_worldPinKind = kind;
	g_worldRecentController = controller;
	g_worldRecentPinKind = kind;
	g_worldControlledRecentUntil = GetTickCount() + kWorldPinKillGraceMs;
	g_worldPinReleaseAt = 0;
}

static int WorldNoticeKillController() {
	const DWORD now = GetTickCount();
	if (g_worldControlledBy > 0) return g_worldControlledBy;
	if (g_worldRecentController > 0 && g_worldControlledRecentUntil
		&& now <= g_worldControlledRecentUntil)
		return g_worldRecentController;
	return 0;
}

static bool WorldNoticeShoveCanFree(int kind) {
	return kind == kWorldPinTongue || kind == kWorldPinPounce || kind == kWorldPinJockey;
}

static bool WorldNoticeShoveMatches(int kind, int controller, int shoved) {
	if (kind == kWorldPinPounce || kind == kWorldPinJockey)
		return controller > 0 && shoved == controller;
	// Smoker: shove the victim or shove/interrupt the controlling Smoker.
	if (kind == kWorldPinTongue)
		return shoved == EngLocal() || (controller > 0 && shoved == controller);
	return false;
}

static void WorldNoticeAcceptShove(int shoved, int helper, DWORD at) {
	if (helper <= 0 || !at || GetTickCount() - at > kWorldPinShoveMs) return;
	const int kind = g_worldControlledBy > 0 ? g_worldPinKind : g_worldRecentPinKind;
	const int controller = g_worldControlledBy > 0 ? g_worldControlledBy : g_worldRecentController;
	if (!WorldNoticeShoveCanFree(kind)) return;
	if (!WorldNoticeShoveMatches(kind, controller, shoved)) return;
	g_worldRescueCandidate = helper;
	g_worldRescueCandidateAt = at;
}

static void WorldNoticeAskPinProbe() {
	const DWORD until = GetTickCount() + kWorldPinArmMs;
	if (until > g_worldPinProbeUntil) g_worldPinProbeUntil = until;
}

void WorldNoticeOnControlStarted(void* ev, int kind) {
	if (!RescueTrackWanted() || !ev) return;
	if (kind == kWorldPinNone) return;
	if (!WorldNoticeEventIsLocal(ev, "victim", "subject")) return;
	const int controller = EventPlayerSlot(ev, "userid", "attacker");
	WorldNoticeRememberPin(controller, kind);
	g_worldRescueCandidate = 0;
	g_worldRescueCandidateAt = 0;
	WorldNoticeClearPending();
}

static void WorldNoticeTriggerRescue(int helper) {
	if (!RescueTrackWanted()) return;
	const void* pawn = WorldNoticeSurvivorPawn(helper);
	if (!pawn) return;
	if (g_optMateSave)
		MateAlertOnRescue(helper);
	if (!g_optWorldRescue) return;
	g_worldRescueNotice = {{helper, pawn}, {SkeetoAnimationMs(), 2000u}};
}

static void WorldNoticeBeginReleaseWait() {
	if (g_worldPinReleaseAt) return;
	if (g_worldControlledBy > 0) {
		g_worldRecentController = g_worldControlledBy;
		g_worldRecentPinKind = g_worldPinKind;
		g_worldControlledRecentUntil = GetTickCount() + kWorldPinKillGraceMs;
	}
	g_worldControlledBy = 0;
	g_worldPinKind = 0;
	g_worldPinArmedAt = 0;
	g_worldPinReleaseAt = GetTickCount();
	g_worldControlPollAt = g_worldPinReleaseAt;
}

static void WorldNoticeFinishShoveCandidate() {
	const int kind = g_worldRecentPinKind;
	const int helper = g_worldRescueCandidate;
	const DWORD marked = g_worldRescueCandidateAt;
	g_worldPinReleaseAt = 0;
	g_worldRescueCandidate = 0;
	g_worldRescueCandidateAt = 0;
	g_worldControlledBy = 0;
	g_worldPinKind = 0;
	if (!WorldNoticeShoveCanFree(kind) || helper <= 0 || !marked) return;
	if (GetTickCount() - marked > kWorldPinShoveMs) return;
	WorldNoticeTriggerRescue(helper);
}

void WorldNoticeRescuePump() {
	if (!RescueTrackWanted()) return;
	const DWORD now = GetTickCount();
	const bool probing = g_worldPinProbeUntil && now <= g_worldPinProbeUntil;
	if (g_worldControlledBy <= 0 && !g_worldPinReleaseAt && !probing) {
		if (g_worldPendingShoveHelper || g_worldPendingKillVictim) WorldNoticeClearPending();
		return;
	}
	if (g_worldControlPollAt && now - g_worldControlPollAt < kWorldPinPollMs) return;
	g_worldControlPollAt = now;
	if (g_worldPinReleaseAt) {
		if (now - g_worldPinReleaseAt >= kWorldPinKillWaitMs)
			WorldNoticeFinishShoveCandidate();
		return;
	}
	int ent = 0, kind = 0;
	if (WorldNoticeReadLocalPin(&ent, &kind)) {
		if (ent != g_worldControlledBy)
			WorldNoticeRememberPin(ent, kind);
		else {
			g_worldRecentController = ent;
			g_worldControlledRecentUntil = now + kWorldPinKillGraceMs;
		}
		if (g_worldPendingKillVictim == ent && WorldNoticeSurvivorEnt(g_worldPendingKillHelper)) {
			const int helper = g_worldPendingKillHelper;
			WorldNoticeClearPending();
			g_worldRescueCandidate = 0;
			g_worldRescueCandidateAt = 0;
			g_worldPinReleaseAt = 0;
			g_worldControlledBy = 0;
			g_worldPinKind = 0;
			g_worldControlledRecentUntil = 0;
			WorldNoticeTriggerRescue(helper);
			return;
		}
		if (g_worldPendingShoveHelper)
			WorldNoticeAcceptShove(g_worldPendingShoveTarget, g_worldPendingShoveHelper,
				g_worldPendingShoveAt);
		WorldNoticeClearPending();
		return;
	}
	if (g_worldControlledBy <= 0) {
		if (!probing) WorldNoticeClearPending();
		return;
	}
	if (g_worldPinArmedAt && now - g_worldPinArmedAt < kWorldPinArmMs) return;
	WorldNoticeBeginReleaseWait();
}

void WorldNoticeOnPinShove(void* ev) {
	if (!RescueTrackWanted() || !ev) return;
	int shoved = EventPlayerSlot(ev, "userid", "entityid");
	int helper = EventPlayerSlot(ev, "attacker", "attackerentid");
	if (!WorldNoticeSurvivorEnt(helper) && WorldNoticeSurvivorEnt(shoved)) {
		const int swap = shoved;
		shoved = helper;
		helper = swap;
	}
	if (!WorldNoticeSurvivorEnt(helper)) return;
	const DWORD now = GetTickCount();
	const int kind = g_worldControlledBy > 0 ? g_worldPinKind
		: ((g_worldPinReleaseAt || (g_worldControlledRecentUntil && now <= g_worldControlledRecentUntil))
			? g_worldRecentPinKind : 0);
	if (kind != 0) {
		WorldNoticeAcceptShove(shoved, helper, now);
		return;
	}
	g_worldPendingShoveHelper = helper;
	g_worldPendingShoveTarget = shoved;
	g_worldPendingShoveAt = now;
	WorldNoticeAskPinProbe();
}

void WorldNoticeOnPinKill(void* ev) {
	if (!RescueTrackWanted() || !ev) return;
	const char* name = EvStr(ev, "victimname");
	const bool pinnedSi = name && (!strcmp(name, "Smoker") || !strcmp(name, "Hunter")
		|| !strcmp(name, "Jockey") || !strcmp(name, "Charger"));
	if (!pinnedSi) return;
	const int victim = EventPlayerSlot(ev, "userid", "entityid");
	const int helper = EventPlayerSlot(ev, "attacker", "attackerentid");
	if (victim <= 0 || !WorldNoticeSurvivorEnt(helper)) return;
	const int controller = WorldNoticeKillController();
	if (controller <= 0) {
		g_worldPendingKillVictim = victim;
		g_worldPendingKillHelper = helper;
		WorldNoticeAskPinProbe();
		return;
	}
	if (victim != controller) return;
	WorldNoticeClearPending();
	g_worldRescueCandidate = 0;
	g_worldRescueCandidateAt = 0;
	g_worldPinReleaseAt = 0;
	g_worldControlledBy = 0;
	g_worldPinKind = 0;
	g_worldControlledRecentUntil = 0;
	WorldNoticeTriggerRescue(helper);
}

void WorldNoticeOnPinEnd(void* ev, const char* whoKey) {
	if (!RescueTrackWanted() || !ev) return;
	const int victimId = EvInt(ev, "victim", 0);
	const bool localVictim = WorldNoticeEventIsLocal(ev, "victim", "subject");
	const int eventController = EventPlayerSlot(ev, "userid", "attacker");
	if (victimId > 0 && !localVictim) return;
	if (!localVictim && (g_worldControlledBy <= 0 || eventController != g_worldControlledBy)
		&& (g_worldRecentController <= 0 || eventController != g_worldRecentController))
		return;
	if (whoKey && whoKey[0] && localVictim) {
		const int who = EvInt(ev, whoKey, 0);
		if (who > 0 && who != victimId) {
			WorldNoticeClearPending();
			g_worldRescueCandidate = 0;
			g_worldRescueCandidateAt = 0;
			g_worldPinReleaseAt = 0;
			g_worldControlledBy = 0;
			g_worldPinKind = 0;
			g_worldControlledRecentUntil = 0;
			WorldNoticeTriggerRescue(EventPlayerSlot(ev, whoKey));
			return;
		}
	}
	WorldNoticeBeginReleaseWait();
}

void WorldNoticeOnReviveSuccess(void* ev) {
	if (!RescueTrackWanted() || !ev || !WorldNoticeEventIsLocal(ev, "subject")) return;
	WorldNoticeTriggerRescue(EventPlayerSlot(ev, "userid"));
}

void WorldNoticeOnDefibSuccess(void* ev) {
	if (!RescueTrackWanted() || !ev || !WorldNoticeEventIsLocal(ev, "subject")) return;
	WorldNoticeTriggerRescue(EventPlayerSlot(ev, "userid"));
}
