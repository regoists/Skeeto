#include "clientux/system/skeeto_no_corpse.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/skeeto_feature_gate.h"
#include "settings/skeeto_listen_local_settings.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "shared/skeeto_render_effects.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"
#include "settings/skeeto_client_visual_settings.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>

bool g_optClientNoCorpseSi = false;   // zero SI/Tank ragdoll cvars; never hide pawn slots
bool g_optClientNoCorpseCi = false;   // zombie_death exact CI/Witch hide + maxcount cvars
bool g_optClientCorpseDissolve = false;   // SI/Tank particle dissolve (remote OK)
bool g_optClientCorpseDissolveCi = false; // Common + Witch particle dissolve (remote OK)
bool g_optIncapRoll = false;
bool g_optScorch = false;

// Enemy corpse clear: event-driven only (never scan the whole entlist each paint —
// that dropped 250fps→50). -lv death anims are NOT ragdolls.
// Hard rule: NEVER hide player slots 1–64 (SI/Tank/survivors). Hiding those
// made fast-respawn SI invisible.
// A slot can be reused while our hide is active. Keep the full handle and
// only restore the render fields we actually changed on this generation.
struct CorpseTrack {
	int handle;
	DWORD until;
	bool special;
	bool hidEffects, hidMode, hidColor;
	uint8_t mode;
	uint32_t color;
};
static constexpr int kNoCorpseTrackMax = 64;
static CorpseTrack g_corpses[kNoCorpseTrackMax]{};
static int g_noCorpseN = 0;
static int g_noCorpseRagLeft = 0;
static DWORD g_noCorpseRagNextAt = 0;
static int g_noCorpseDestroyLeft = 0;
static DWORD g_noCorpseDestroyNextAt = 0;
static constexpr int kNoCorpseDestroyPulses = 4;
static constexpr DWORD kNoCorpseDestroyFirstDelayMs = 50;
static constexpr DWORD kNoCorpseDestroyGapMs = 50;

void ClientUxClearNoCorpseTracks() {
	g_noCorpseN = 0;
	g_noCorpseRagLeft = 0;
	g_noCorpseRagNextAt = 0;
	g_noCorpseDestroyLeft = 0;
	g_noCorpseDestroyNextAt = 0;
}

// Event/HandleEvent: arm only. Ragdoll often appears a tick after death.
static void ClientUxArmNoCorpseDestroy() {
	if (DissAnyWanted()) return; // cl_destroy_ragdolls removes both groups.
	if (!g_noCorpseDestroyLeft) g_noCorpseDestroyNextAt = GetTickCount() + kNoCorpseDestroyFirstDelayMs;
	g_noCorpseDestroyLeft = kNoCorpseDestroyPulses;
}

void ClientUxNoCorpseDestroyPump() {
	if (g_noCorpseDestroyLeft <= 0) return;
	if ((!g_optClientNoCorpseSi && !g_optClientNoCorpseCi) || DissAnyWanted()) {
		g_noCorpseDestroyLeft = 0;
		g_noCorpseDestroyNextAt = 0;
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame()) {
		g_noCorpseDestroyLeft = 0;
		g_noCorpseDestroyNextAt = 0;
		return;
	}
	const DWORD now = GetTickCount();
	if ((LONG)(now - g_noCorpseDestroyNextAt) < 0)
		return;
	--g_noCorpseDestroyLeft;
	g_noCorpseDestroyNextAt = g_noCorpseDestroyLeft > 0
		? (now + kNoCorpseDestroyGapMs) : 0;
	ClientUxFireDestroyRagdolls();
}

struct CorpseLimit {
	bool owned;
	int original;
};
static CorpseLimit g_all{}, g_special{}, g_boss{}, g_generic{};

static void ApplyLimit(CorpseLimit& limit, const char* name, bool wanted) {
	if (!wanted && !limit.owned) return;
	if (!limit.owned) {
		void* var = CvarFind(name);
		if (!var || !CvarReadPair(var, &limit.original, nullptr)) return;
	}
	char value[24]{};
	snprintf(value, sizeof(value), "%d", wanted ? 0 : limit.original);
	if (CvarWriteValue(name, value)) limit.owned = wanted;
}

bool ClientUxCorpseLimitOwned() {
	return g_all.owned || g_special.owned || g_boss.owned || g_generic.owned;
}

void ClientUxApplyNoCorpseCvars(bool /*force*/) {
	if (!g_run.load(std::memory_order_relaxed) || !g_cvar) return;
	const bool features = SkeetoFeaturesOn();
	const bool si = features && g_optClientNoCorpseSi, ci = features && g_optClientNoCorpseCi;
	// The independent "no ground corpses" setting explicitly owns the global cap.
	// Otherwise keep the opposite group's dissolve parent available in mixed mode.
	const bool all = (features && g_optClientNoGroundCorpses) || ((si || ci) && !DissAnyWanted());
	ApplyLimit(g_all, "cl_ragdoll_maxcount", all);
	ApplyLimit(g_special, "cl_ragdoll_maxcount_special", si);
	ApplyLimit(g_boss, "cl_ragdoll_maxcount_boss", si);
	ApplyLimit(g_generic, "cl_ragdoll_maxcount_generic", ci);
}

static void HideCorpse(CorpseTrack& t, void* e) {
	int effects;
	if (EntRead(e, g_offEffects, &effects) && !(effects & kEfNoDraw)
		&& EntWrite(e, g_offEffects, effects | int(kEfNoDraw)))
		t.hidEffects = true;
	uint8_t mode;
	if (EntRead(e, g_offRenderMode, &mode) && mode != kRenderNone
		&& EntWrite(e, g_offRenderMode, uint8_t(kRenderNone))) {
		t.mode = mode;
		t.hidMode = true;
	}
	uint32_t color;
	if (EntRead(e, g_offClrRender, &color) && color
		&& EntWrite(e, g_offClrRender, uint32_t(0))) {
		t.color = color;
		t.hidColor = true;
	}
}

static void RestoreCorpse(const CorpseTrack& t, void* e) {
	if (!e) return;
	int effects;
	if (t.hidEffects && EntRead(e, g_offEffects, &effects) && (effects & kEfNoDraw))
		EntWrite(e, g_offEffects, effects & ~int(kEfNoDraw));
	uint8_t mode;
	if (t.hidMode && EntRead(e, g_offRenderMode, &mode) && mode == kRenderNone)
		EntWrite(e, g_offRenderMode, t.mode);
	uint32_t color;
	if (t.hidColor && EntRead(e, g_offClrRender, &color) && !color)
		EntWrite(e, g_offClrRender, t.color);
}

static void ClientUxArmRagdollPulse() {
	if (!g_noCorpseRagLeft) g_noCorpseRagNextAt = GetTickCount();
	g_noCorpseRagLeft = 3;
}

static void ClientUxReleaseNoCorpseTracks() {
	if (!g_entlist || !g_engine || !EngInGame()) {
		ClientUxClearNoCorpseTracks();
		return;
	}
	for (int i = 0; i < g_noCorpseN; ++i)
		RestoreCorpse(g_corpses[i], EntFromHandleStrict(g_corpses[i].handle));
	ClientUxClearNoCorpseTracks();
}

static void ClientUxDropNoCorpseKind(bool si) {
	if (!g_entlist || !g_engine || !EngInGame()) {
		ClientUxClearNoCorpseTracks();
		return;
	}
	int w = 0;
	for (int i = 0; i < g_noCorpseN; ++i) {
		const auto& t = g_corpses[i];
		if (t.special == si) RestoreCorpse(t, EntFromHandleStrict(t.handle));
		else g_corpses[w++] = t;
	}
	g_noCorpseN = w;
}

// Only called for a confirmed common/Witch death or a typed ragdoll.
// Event callbacks record identity only. Paint owns all render writes.
static void ClientUxTrackCorpse(int ent, bool si) {
	if (ent <= 0 || ent >= 2048 || ClientUxIsPlayerSlot(ent)) return;
	if (!g_entlist) return;
	const int handle = EntGetRefHandle(EntGet(ent));
	if ((handle & 0xfff) != ent) return;
	const DWORD until = GetTickCount() + 2500u;
	for (int i = 0; i < g_noCorpseN; ++i) {
		if (g_corpses[i].handle != handle) continue;
		g_corpses[i].until = until;
		return;
	}
	if (g_noCorpseN >= kNoCorpseTrackMax) return;
	auto& entry = g_corpses[g_noCorpseN++];
	entry = {};
	entry.handle = handle;
	entry.until = until;
	entry.special = si;
}

static void ClearInfectedCorpse(int victim, bool special) {
	if (!special) ClientUxTrackCorpse(victim, false);
	ClientUxArmRagdollPulse();
	ClientUxArmNoCorpseDestroy();
}

static bool CorpseSpecialName(const char* name) {
	return !_stricmp(name, "Tank") || !_stricmp(name, "Boomer") || !_stricmp(name, "Hunter")
		|| !_stricmp(name, "Smoker") || !_stricmp(name, "Jockey") || !_stricmp(name, "Charger")
		|| !_stricmp(name, "Spitter");
}

// Some modes do not send zombie_death. Only the confirmed CI victim can
// be hidden directly. SI cleanup never touches a player slot.
void ClientUxOnCorpsePlayerDeath(void* ev, const char* victimName, bool localKill) {
	if (!victimName || !*victimName) return;
	const int uid = EvInt(ev, "userid", 0);
	if (!strcmp(victimName, "Infected")) {
		if (uid > 0 || (!g_optClientNoCorpseCi && !(localKill && DissCiWanted()))) return;
		const int victim = EvInt(ev, "entityid", 0);
		if (victim <= 0 || victim >= 2048 || ClientUxIsPlayerSlot(victim)) return;
		const char* cn = EntNetClassName(victim);
		if (!IsCommonInfectedClass(cn) || IsWitchClass(cn)) return;
		// Reject stale/recycled edicts. Never search for a nearby living
		// Infected when the original victim or its death anchor is missing.
		const float x = EvFloat(ev, "victim_x"), y = EvFloat(ev, "victim_y"), z = EvFloat(ev, "victim_z");
		if (x == 0.f && y == 0.f && z == 0.f) return;
		float origin[3];
		if (!EntReadBlock(EntGet(victim), g_offOriginCommon, origin, sizeof(origin))) return;
		const float dx = origin[0] - x, dy = origin[1] - y, dz = origin[2] - z;
		if (dx * dx + dy * dy + dz * dz <= 96.f * 96.f) {
			if (g_optClientNoCorpseCi) ClearInfectedCorpse(victim, false);
			else DissEnqueue(2, victim);
		}
		return;
	}
	if (uid <= 0 || (!g_optClientNoCorpseSi && !(localKill && DissSiWanted()))
		|| !CorpseSpecialName(victimName)) return;
	const int victim = EngPlayerForUserID(uid);
	if (!ClientUxIsPlayerSlot(victim)) return;
	const char* cn = EntNetClassName(victim);
	if (!cn || (_stricmp(cn, victimName) && !ClientUxIsPlayerPawnClass(cn))) return;
	PlayerInfo pi{};
	if (!EngPlayerInfo(victim, &pi) || pi.userid != uid) return;
	if (g_optClientNoCorpseSi) ClearInfectedCorpse(victim, true);
	else DissEnqueue(1, victim, uid); // Queue checks team 3 and captures the spawn epoch.
}

void ClientUxOnCorpseWitchKilled(int victim) {
	if (victim <= 0 || victim >= 2048 || ClientUxIsPlayerSlot(victim)) return;
	if (!IsWitchClass(EntNetClassName(victim))) return;
	if (g_optClientNoCorpseCi) ClearInfectedCorpse(victim, false);
	else if (DissCiWanted()) DissEnqueue(3, victim);
}

// Both zombie_death indices are entity indices, not user IDs.
void ClientUxOnZombieDeath(void* ev) {
	if (!ev || (!DissAnyWanted() && !g_optClientNoCorpseSi && !g_optClientNoCorpseCi)) return;
	const int attacker = EvInt(ev, "attacker", 0);
	const int victim = EvInt(ev, "victim", 0);
	if (victim <= 0 || victim >= 2048) return;

	const char* cn = EntNetClassName(victim);
	if (!cn || !cn[0]) return;

	enum { kNone, kCi, kWitch, kSi } kind = kNone;
	if (IsWitchClass(cn)) kind = kWitch;
	else if (!_stricmp(cn, "Infected") || !_stricmp(cn, "C_Infected")) kind = kCi;
	else if (CorpseSpecialName(cn)) kind = kSi;
	else if ((g_optClientNoCorpseSi || DissSiWanted()) && ClientUxIsPlayerSlot(victim) && ClientUxIsPlayerPawnClass(cn)) {
		// Human infected share their network class with survivors.
		const int zc = EvInt(ev, "infected_id", -1);
		if ((zc < 1 || zc > 6) && zc != 8) return;
		kind = kSi;
	}
	else
		return;

	const int local = EngLocal();
	const bool localKill = local > 0 && attacker == local;

	if (kind == kCi || kind == kWitch) {
		if (g_optClientNoCorpseCi) ClearInfectedCorpse(victim, false);
		else if (DissCiWanted() && (localKill || kind == kWitch))
			DissEnqueue(kind == kCi ? 2 : 3, victim);
		return;
	}
	// Special deaths only arm cleanup of client ragdolls, never a player hide.
	if (g_optClientNoCorpseSi) ClearInfectedCorpse(victim, true);
	else if (DissSiWanted() && localKill) {
		PlayerInfo pi{};
		if (EngPlayerInfo(victim, &pi) && pi.userid > 0)
			DissEnqueue(1, victim, pi.userid);
	}
}

static void ScanClientRagdolls(DWORD now) {
	if (!g_noCorpseRagLeft || (LONG)(now - g_noCorpseRagNextAt) < 0) return;
	--g_noCorpseRagLeft;
	g_noCorpseRagNextAt = now + 90u;
	int hi = EntHighestIndex();
	if (hi >= 2048) hi = 2047;
	for (int i = hi; i > 64 && i > hi - 48 && g_noCorpseN < kNoCorpseTrackMax; --i) {
		const char* cn = EntNetClassName(i);
		if (!ClientUxIsClientRagdollClass(cn)) continue;
		const bool special = !ClientUxIsInfectedRagdollClass(cn);
		if (special ? g_optClientNoCorpseSi : g_optClientNoCorpseCi)
			ClientUxTrackCorpse(i, special);
	}
}

void ClientUxPaintNoCorpse() {
	if (!g_noCorpseN && !g_noCorpseRagLeft) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame() || !g_entlist) return;
	const DWORD now = GetTickCount();
	ScanClientRagdolls(now);
	int w = 0;
	for (int i = 0; i < g_noCorpseN; ++i) {
		auto& entry = g_corpses[i];
		void* e = EntFromHandleStrict(entry.handle);
		if (!e) continue; // entry or serial changed: never touch the new occupant
		const bool enabled = entry.special ? g_optClientNoCorpseSi : g_optClientNoCorpseCi;
		if (!enabled || (LONG)(now - entry.until) >= 0) {
			RestoreCorpse(entry, e);
			continue;
		}
		HideCorpse(entry, e);
		g_corpses[w++] = entry;
	}
	g_noCorpseN = w;
}

static void ReleaseHiddenGroup(bool si) {
	ClientUxDropNoCorpseKind(si);
	if (!g_optClientNoCorpseSi && !g_optClientNoCorpseCi) ClientUxReleaseNoCorpseTracks();
}

void ClientUxToggleNoCorpse(CorpseGroup group) {
	const bool si = group == CorpseGroup::Special;
	bool& hidden = si ? g_optClientNoCorpseSi : g_optClientNoCorpseCi;
	bool& dissolve = si ? g_optClientCorpseDissolve : g_optClientCorpseDissolveCi;
	hidden = !hidden;
	if (hidden) dissolve = false;
	Log(si ? "menu: clientNoCorpseSi=%d" : "menu: clientNoCorpseCi=%d", hidden ? 1 : 0);
	ClientUxApplyNoCorpseCvars(true);
	if (!hidden) ReleaseHiddenGroup(si);
}

void ClientUxToggleCorpseDissolve(CorpseGroup group) {
	const bool si = group == CorpseGroup::Special;
	bool& hidden = si ? g_optClientNoCorpseSi : g_optClientNoCorpseCi;
	bool& dissolve = si ? g_optClientCorpseDissolve : g_optClientCorpseDissolveCi;
	dissolve = !dissolve;
	if (dissolve && hidden) {
		hidden = false;
		ReleaseHiddenGroup(si);
	}
	const bool otherHidden = si ? g_optClientNoCorpseCi : g_optClientNoCorpseSi;
	if (otherHidden || ClientUxCorpseLimitOwned()) ClientUxApplyNoCorpseCvars(true);
	Log(si ? "menu: clientCorpseDissolveSi=%d" : "menu: clientCorpseDissolveCi=%d", dissolve ? 1 : 0);
}

#include "settings/skeeto_settings_registry.h"

static bool g_loadHadDissolveCiKey = false;

void NoCorpseSettingsLoadEnd() {
	// Old single toggle (dissolve=1, no ci key) → both SI and CI/Witch on.
	if (!g_loadHadDissolveCiKey && g_optClientCorpseDissolve)
		g_optClientCorpseDissolveCi = true;
	// Pairwise mutex with no-corpse. Keep dissolve; leave file until user edits.
	if (g_optClientCorpseDissolve && g_optClientNoCorpseSi)
		g_optClientNoCorpseSi = false;
	if (g_optClientCorpseDissolveCi && g_optClientNoCorpseCi)
		g_optClientNoCorpseCi = false;
}

static const SkeetoSettingsField kNoCorpseFields[] = {
	SkeetoField("client_no_corpse_si", g_optClientNoCorpseSi),
	SkeetoField("client_no_corpse_ci", g_optClientNoCorpseCi),
	SkeetoField("client_corpse_dissolve", g_optClientCorpseDissolve),
	SkeetoField("client_corpse_dissolve_ci", g_optClientCorpseDissolveCi).OnSet([] { g_loadHadDissolveCiKey = true; }),
	SkeetoField("client_corpse_dissolve_type", g_optClientDissolveType).Clamp(0, 3),
	SkeetoField("client_corpse_dissolve_ms", g_optClientDissolveMs).Clamp(kDissMsMin, kDissMsMax),
	SkeetoField("client_dissolve_rag_clean", g_optClientDissolveRagClean),
	SkeetoField("script_incap_roll", g_optIncapRoll),
	SkeetoField("script_scorch", g_optScorch),
};

static void NoCorpseSettingsReset() {
	g_loadHadDissolveCiKey = false;
	ClientUxResetDissolveRagCleanTimer();
}

struct NoCorpseSettingsReg {
	NoCorpseSettingsReg() {
		SkeetoSettingsRegisterFields("no_corpse", kNoCorpseFields, nullptr, &NoCorpseSettingsReset);
	}
};
static NoCorpseSettingsReg g_noCorpseSettingsReg;
