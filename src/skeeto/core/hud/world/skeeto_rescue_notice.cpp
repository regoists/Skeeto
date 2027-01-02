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
static constexpr DWORD kWorldPinPollMs = 200;
static constexpr DWORD kWorldPinArmMs = 500;
static constexpr DWORD kWorldPinKillWaitMs = 200;
static constexpr DWORD kWorldPinKillGraceMs = 1200;
static constexpr DWORD kWorldPinShoveMs = 3000;

// Event and Paint share the same game thread. A pin's 32-bit clock may read
// zero at any point. Its phase and the presence of a helper determine validity.
struct RescueShove {
	WorldNoticePlayer helper;
	DWORD at = 0;
};

enum class PinPhase { Idle, Held, AwaitingKill, Released };

struct RescuePin {
	PinPhase phase = PinPhase::Idle;
	int controller = 0;
	int kind = 0;
	DWORD since = 0; // Start while held, release time through the kill grace period.
	RescueShove shove;

	bool Held() const { return phase == PinPhase::Held; }
	bool HasController(DWORD now) const {
		return controller && (Held() || now - since <= kWorldPinKillGraceMs);
	}
};

// A shove or kill can precede the first observation of the local pin.
struct RescueProbe {
	RescueShove shove;
	int shoved = 0;
	WorldNoticePlayer killer;
	int victim = 0;
	DWORD requested = 0;

	bool Pending() const { return shove.helper.ent || victim; }
};

static RescuePin s_pin;
static RescueProbe s_probe;
static bool s_polled = false;
static DWORD s_pollAt = 0;

static bool WorldNoticeEventIsLocal(void* ev, const char* key, const char* fallbackKey = nullptr) {
	const int local = EngLocal();
	return local > 0 && EventPlayerSlot(ev, key, fallbackKey) == local;
}

// Screen "关键保护" shares the badge. The world marker still draws only when
// g_optWorldRescue is on.
static bool RescueTrackWanted() {
	return g_optWorldRescue || g_optMateSave;
}

void WorldRescueReset() {
	g_worldRescueNotice = {};
	s_pin = {};
	s_probe = {};
	s_polled = false;
}

void WorldRescueOptionsChanged() {
	if (!RescueTrackWanted()) WorldRescueReset();
	else if (!g_optWorldRescue) g_worldRescueNotice = {};
}

void WorldRescueForgetPlayer(int slot, const void* replacement) {
	if (!RescueTrackWanted()) return;
	const auto stale = [slot, replacement](WorldNoticePlayer player) {
		return player.ent == slot && player.sampledPawn != replacement;
	};
	if (stale(g_worldRescueNotice.player)) g_worldRescueNotice = {};
	if (s_pin.controller == slot) {
		s_pin = {};
		s_polled = false;
	} else if (stale(s_pin.shove.helper)) s_pin.shove = {};
	if (stale(s_probe.shove.helper) || s_probe.shoved == slot) {
		s_probe.shove = {};
		s_probe.shoved = 0;
	}
	if (stale(s_probe.killer) || s_probe.victim == slot) {
		s_probe.killer = {};
		s_probe.victim = 0;
	}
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

static void WorldNoticeRememberPin(int controller, int kind, DWORD now) {
	if (!s_pin.Held() || controller != s_pin.controller)
		s_pin = {PinPhase::Held, controller, kind, now, {}};
	else
		s_pin.kind = kind;
}

static bool WorldNoticeShoveMatches(int kind, int controller, int shoved) {
	if (kind == kWorldPinPounce || kind == kWorldPinJockey)
		return controller > 0 && shoved == controller;
	// Smoker: shove the victim or shove/interrupt the controlling Smoker.
	if (kind == kWorldPinTongue)
		return shoved == EngLocal() || (controller > 0 && shoved == controller);
	return false;
}

static void WorldNoticeAcceptShove(int shoved, RescueShove shove, DWORD now) {
	if (now - shove.at > kWorldPinShoveMs) return;
	if (!WorldNoticeShoveMatches(s_pin.kind, s_pin.controller, shoved)) return;
	s_pin.shove = shove;
}

void WorldNoticeOnControlStarted(void* ev, int kind) {
	if (!RescueTrackWanted() || !ev) return;
	if (kind == kWorldPinNone) return;
	if (!WorldNoticeEventIsLocal(ev, "victim", "subject")) return;
	const int controller = EventPlayerSlot(ev, "userid", "attacker");
	if (controller > 0 && controller <= kWorldNoticePlayerMax)
		WorldNoticeRememberPin(controller, kind, GetTickCount());
	s_pin.shove = {};
	s_probe = {};
}

static void WorldNoticeTriggerRescue(WorldNoticePlayer helper) {
	if (!helper.sampledPawn) return;
	if (g_optMateSave) MateAlertOnRescue(helper.ent);
	if (g_optWorldRescue) g_worldRescueNotice = {helper, {SkeetoAnimationMs(), 2000u}};
}

static void WorldNoticeEventRescue(void* ev, const char* key) {
	const int helper = EventPlayerSlot(ev, key);
	WorldNoticeTriggerRescue({helper, WorldNoticeSurvivorPawn(helper)});
}

static void WorldNoticeBeginReleaseWait(DWORD now) {
	if (s_pin.phase == PinPhase::AwaitingKill) return;
	if (s_pin.Held()) s_pin.since = now;
	s_pin.phase = PinPhase::AwaitingKill;
	s_pollAt = now;
	s_polled = true;
}

static void WorldNoticeFinishShoveCandidate(DWORD now) {
	const RescueShove shove = s_pin.shove;
	s_pin.phase = PinPhase::Released;
	s_pin.shove = {};
	if (!shove.helper.ent || now - shove.at > kWorldPinShoveMs) return;
	if (WorldNoticeCurrentPawn(shove.helper)) WorldNoticeTriggerRescue(shove.helper);
}

void WorldNoticeRescuePump() {
	if (!RescueTrackWanted()) return;
	const bool waiting = s_pin.phase == PinPhase::AwaitingKill;
	if (!s_pin.Held() && !waiting && !s_probe.Pending()) return;
	const DWORD now = GetTickCount();
	if (!s_pin.Held() && !waiting && now - s_probe.requested > kWorldPinArmMs) {
		s_probe = {};
		return;
	}
	if (waiting) {
		if (now - s_pollAt < kWorldPinKillWaitMs) return;
		s_pollAt = now;
		WorldNoticeFinishShoveCandidate(now);
		return;
	}
	if (s_polled && now - s_pollAt < kWorldPinPollMs) return;
	s_polled = true;
	s_pollAt = now;
	int ent = 0, kind = 0;
	if (WorldNoticeReadLocalPin(&ent, &kind)) {
		if (!s_pin.Held() || ent != s_pin.controller)
			WorldNoticeRememberPin(ent, kind, now);
		if (s_probe.victim == ent && WorldNoticeCurrentPawn(s_probe.killer)) {
			const WorldNoticePlayer helper = s_probe.killer;
			s_probe = {};
			s_pin = {};
			WorldNoticeTriggerRescue(helper);
			return;
		}
		if (s_probe.shove.helper.ent)
			WorldNoticeAcceptShove(s_probe.shoved, s_probe.shove, now);
		s_probe = {};
		return;
	}
	if (s_pin.Held() && now - s_pin.since >= kWorldPinArmMs)
		WorldNoticeBeginReleaseWait(now);
}

void WorldNoticeOnPinShove(void* ev) {
	if (!RescueTrackWanted() || !ev) return;
	int shoved = EventPlayerSlot(ev, "userid", "entityid");
	int helper = EventPlayerSlot(ev, "attacker", "attackerentid");
	const void* pawn = WorldNoticeSurvivorPawn(helper);
	if (!pawn) {
		pawn = WorldNoticeSurvivorPawn(shoved);
		if (!pawn) return;
		const int swap = shoved;
		shoved = helper;
		helper = swap;
	}
	const DWORD now = GetTickCount();
	const RescueShove shove{{helper, pawn}, now};
	if (s_pin.HasController(now) || (s_pin.phase == PinPhase::AwaitingKill && s_pin.kind)) {
		WorldNoticeAcceptShove(shoved, shove, now);
		return;
	}
	s_probe.shove = shove;
	s_probe.shoved = shoved;
	s_probe.requested = now;
}

void WorldNoticeOnPinKill(void* ev) {
	if (!RescueTrackWanted() || !ev) return;
	const char* name = EvStr(ev, "victimname");
	const bool pinnedSi = name && (!strcmp(name, "Smoker") || !strcmp(name, "Hunter")
		|| !strcmp(name, "Jockey") || !strcmp(name, "Charger"));
	if (!pinnedSi) return;
	const int victim = EventPlayerSlot(ev, "userid", "entityid");
	const int helper = EventPlayerSlot(ev, "attacker", "attackerentid");
	if (victim <= 0) return;
	const void* pawn = WorldNoticeSurvivorPawn(helper);
	if (!pawn) return;
	const DWORD now = GetTickCount();
	if (!s_pin.HasController(now)) {
		s_probe.victim = victim;
		s_probe.killer = {helper, pawn};
		s_probe.requested = now;
		return;
	}
	if (victim != s_pin.controller) return;
	s_probe = {};
	s_pin = {};
	WorldNoticeTriggerRescue({helper, pawn});
}

void WorldNoticeOnPinEnd(void* ev, const char* whoKey) {
	if (!RescueTrackWanted() || !ev) return;
	const int victimId = EvInt(ev, "victim", 0);
	const bool localVictim = WorldNoticeEventIsLocal(ev, "victim", "subject");
	if (!localVictim && (victimId > 0 || !s_pin.controller
		|| EventPlayerSlot(ev, "userid", "attacker") != s_pin.controller)) return;
	if (whoKey && whoKey[0] && localVictim) {
		const int who = EvInt(ev, whoKey, 0);
		if (who > 0 && who != victimId) {
			s_probe = {};
			s_pin = {};
			WorldNoticeEventRescue(ev, whoKey);
			return;
		}
	}
	WorldNoticeBeginReleaseWait(GetTickCount());
}

void WorldNoticeOnReviveSuccess(void* ev) {
	if (!RescueTrackWanted() || !ev || !WorldNoticeEventIsLocal(ev, "subject")) return;
	WorldNoticeEventRescue(ev, "userid");
}

void WorldNoticeOnDefibSuccess(void* ev) {
	if (!RescueTrackWanted() || !ev || !WorldNoticeEventIsLocal(ev, "subject")) return;
	WorldNoticeEventRescue(ev, "userid");
}
