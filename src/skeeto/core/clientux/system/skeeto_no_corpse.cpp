#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_no_corpse_externs.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "bus/skeeto_proxy_bridge.h"
#include "shared/skeeto_fcvar_bits.h"
#include "shared/skeeto_render_effects.h"
#include "bus/skeeto_host.h"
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

bool g_optIncapRoll = false;
bool g_optScorch = false;

// Enemy corpse clear: event-driven only (never scan the whole entlist each paint —
// that dropped 250fps→50). -lv death anims are NOT ragdolls.
// Hard rule: NEVER hide player slots 1–64 (SI/Tank/survivors). Hiding those
// made fast-respawn SI invisible.
// SI: zero special/boss (+ overall) ragdoll cvars; death arms destroy pulses.
// CI/Witch: zero generic (+ overall) maxcount; zombie_death.victim tracks exact
// corpse hide + destroy pulses (no PDU / DME / blind NODRAW scans).
static struct {
	bool have;
	int special;
	int generic;
	int boss;
	bool haveAll;
	int all;
	float lvFade;
} g_ragdollSnap = { false, 8, 8, 8, false, 8, 0.5f };

static constexpr int kNoCorpseTrackMax = 64;
static int g_noCorpseEnt[kNoCorpseTrackMax]{};
static void* g_noCorpsePtr[kNoCorpseTrackMax]{};
static DWORD g_noCorpseUntil[kNoCorpseTrackMax]{};
static bool g_noCorpseIsSi[kNoCorpseTrackMax]{};
static int g_noCorpseN = 0;
static int g_noCorpseRagLeft = 0;
static DWORD g_noCorpseRagNextAt = 0;
static int g_noCorpseDestroyLeft = 0;
static DWORD g_noCorpseDestroyNextAt = 0;
static constexpr int kNoCorpseDestroyPulses = 4;
static constexpr DWORD kNoCorpseDestroyFirstDelayMs = 50;
static constexpr DWORD kNoCorpseDestroyGapMs = 50;

static void ClientUxHideEntHard(void* e, int idx);
void ClientUxTrackCorpse(int ent, DWORD holdMs, bool si);

void ClientUxClearNoCorpseTracks() {
	g_noCorpseN = 0;
	g_noCorpseRagLeft = 0;
	g_noCorpseRagNextAt = 0;
	g_noCorpseDestroyLeft = 0;
	g_noCorpseDestroyNextAt = 0;
	memset(g_noCorpseEnt, 0, sizeof(g_noCorpseEnt));
	memset(g_noCorpsePtr, 0, sizeof(g_noCorpsePtr));
	memset(g_noCorpseUntil, 0, sizeof(g_noCorpseUntil));
	memset(g_noCorpseIsSi, 0, sizeof(g_noCorpseIsSi));
}

// Event/HandleEvent: arm only. Ragdoll often appears a tick after death.
static void ClientUxArmNoCorpseDestroy() {
	if (g_noCorpseDestroyLeft < kNoCorpseDestroyPulses)
		g_noCorpseDestroyLeft = kNoCorpseDestroyPulses;
	const DWORD due = GetTickCount() + kNoCorpseDestroyFirstDelayMs;
	if (!g_noCorpseDestroyNextAt || (LONG)(due - g_noCorpseDestroyNextAt) < 0)
		g_noCorpseDestroyNextAt = due;
}

void ClientUxNoCorpseDestroyPump() {
	if (g_noCorpseDestroyLeft <= 0) return;
	if (!g_optClientNoCorpseSi && !g_optClientNoCorpseCi) {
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
	if (g_noCorpseDestroyNextAt && (LONG)(now - g_noCorpseDestroyNextAt) < 0)
		return;
	--g_noCorpseDestroyLeft;
	g_noCorpseDestroyNextAt = g_noCorpseDestroyLeft > 0
		? (now + kNoCorpseDestroyGapMs) : 0;
	ClientUxFireDestroyRagdolls();
}

static void ClientUxUnlockRagdollCvars() {
	static bool s_done = false;
	if (s_done || !g_cvar) return;
	s_done = true;
	const int clear = kFCvarCheat | kFCvarHidden | kFCvarDevOnly;
	UnlockConCommand("cl_ragdoll_maxcount_special", clear, kFCvarClientCmdCanExecute);
	UnlockConCommand("cl_ragdoll_maxcount_generic", clear, kFCvarClientCmdCanExecute);
	UnlockConCommand("cl_ragdoll_maxcount_boss", clear, kFCvarClientCmdCanExecute);
	UnlockConCommand("cl_ragdoll_maxcount", clear, kFCvarClientCmdCanExecute);
	UnlockConCommand("g_ragdoll_lvfadespeed", clear, kFCvarClientCmdCanExecute);
}

static void ClientUxCvarWriteInt(const char* name, int v) {
	CvarSetInt(name, v);
}

static void ClientUxCvarWriteFloat(const char* name, float v) {
	CvarSetFloatValue(name, v);
}

// Shared global corpse limit ownership begin
static void ClientUxApplyCorpseLimit() {
	const bool wanted = SkeetoFeaturesOn() && (g_optClientNoGroundCorpses || g_optClientNoCorpseSi || g_optClientNoCorpseCi);
	if (!wanted && !g_ragdollSnap.haveAll) return;
	void* var = CvarFind("cl_ragdoll_maxcount");
	if (!var) return;
	if (!wanted) {
		ClientUxCvarWriteInt("cl_ragdoll_maxcount", g_ragdollSnap.all);
		g_ragdollSnap.haveAll = false;
		return;
	}
	if (!g_ragdollSnap.haveAll) {
		int value = 0; float unused = 0.f;
		if (!CvarReadPair(var, &value, &unused)) return;
		g_ragdollSnap.all = value; g_ragdollSnap.haveAll = true;
	}
	UnlockConCommand("cl_ragdoll_maxcount", kFCvarCheat | kFCvarDevOnly | kFCvarHidden, kFCvarClientCmdCanExecute);
	ClientUxCvarWriteInt("cl_ragdoll_maxcount", 0);
}
// Shared global corpse limit ownership end

bool ClientUxCorpseLimitOwned() { return g_ragdollSnap.haveAll; }

static void ClientUxRagdollSnapOnce() {
	if (g_ragdollSnap.have) return;
	g_ragdollSnap.special = CvarGetIntRange("cl_ragdoll_maxcount_special", 0, 64, 8);
	g_ragdollSnap.generic = CvarGetIntRange("cl_ragdoll_maxcount_generic", 0, 64, 8);
	g_ragdollSnap.boss = CvarGetIntRange("cl_ragdoll_maxcount_boss", 0, 64, 8);
	g_ragdollSnap.lvFade = 0.5f;
	g_ragdollSnap.have = true;
}

void ClientUxApplyNoCorpseCvars(bool force) {
	(void)force;
	if (!g_run.load(std::memory_order_relaxed) || !g_cvar) return;
	const bool features = SkeetoFeaturesOn();
	const bool si = features && g_optClientNoCorpseSi, ci = features && g_optClientNoCorpseCi;
	ClientUxApplyCorpseLimit();
	if (!si && !ci) {
		if (!g_ragdollSnap.have) return;
		ClientUxUnlockRagdollCvars();
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_special", g_ragdollSnap.special);
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_boss", g_ragdollSnap.boss);
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_generic", g_ragdollSnap.generic);
		ClientUxCvarWriteFloat("g_ragdoll_lvfadespeed", g_ragdollSnap.lvFade);
		g_ragdollSnap.have = false;
		return;
	}
	ClientUxUnlockRagdollCvars();
	ClientUxRagdollSnapOnce();
	if (si) {
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_special", 0);
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_boss", 0);
	} else if (g_ragdollSnap.have) {
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_special", g_ragdollSnap.special);
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_boss", g_ragdollSnap.boss);
	}
	if (ci) {
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_generic", 0);
	} else if (g_ragdollSnap.have) {
		ClientUxCvarWriteInt("cl_ragdoll_maxcount_generic", g_ragdollSnap.generic);
	}
}

static void ClientUxHideEntHard(void* e, int idx) {
	if (!EntReadable(e)) return;
	// Never hide survivor/SI/Tank pawn slots. That is what made respawned SI invisible.
	if (ClientUxIsPlayerSlot(idx)) return;
	const char* cn = EntNetClassName(idx);
	if (ClientUxIsPlayerPawnClass(cn)) return;
	// Draw flags only — do not move origin (that fought prediction and could not be undone).
	if (g_offEffects >= 0 && g_offEffects <= 0x4000) {
		int* pe = (int*)((uint8_t*)e + g_offEffects);
		if (PtrCommitted(pe)) *pe |= kEfNoDraw;
	}
	if (g_offRenderMode >= 0 && g_offRenderMode <= 0x4000) {
		uint8_t* pm = (uint8_t*)e + g_offRenderMode;
		if (PtrCommitted(pm)) *pm = (uint8_t)kRenderNone;
	}
	if (g_offClrRender >= 0 && g_offClrRender <= 0x4000) {
		uint32_t* pc = (uint32_t*)((uint8_t*)e + g_offClrRender);
		if (PtrCommitted(pc)) *pc = 0;
	}
}

static void ClientUxUnhideEnt(void* e) {
	if (!EntReadable(e)) return;
	if (g_offEffects >= 0 && g_offEffects <= 0x4000) {
		int* pe = (int*)((uint8_t*)e + g_offEffects);
		if (PtrCommitted(pe)) *pe &= ~kEfNoDraw;
	}
	if (g_offRenderMode >= 0 && g_offRenderMode <= 0x4000) {
		uint8_t* pm = (uint8_t*)e + g_offRenderMode;
		if (PtrCommitted(pm)) *pm = 0;
	}
	if (g_offClrRender >= 0 && g_offClrRender <= 0x4000) {
		uint32_t* pc = (uint32_t*)((uint8_t*)e + g_offClrRender);
		if (PtrCommitted(pc)) *pc = 0xFFFFFFFFu;
	}
}

static void ClientUxUnhideIdx(int idx) {
	if (idx <= 0 || ClientUxIsPlayerSlot(idx)) return;
	if (ClientUxIsPlayerPawnClass(EntNetClassName(idx))) return;
	void* e = EntGet(idx);
	if (e) ClientUxUnhideEnt(e);
}

static bool ClientUxStillCorpse(int idx, void* expect, bool si) {
	void* e = EntGet(idx);
	if (!e || e != expect || !EntReadable(e)) return false;
	if (ClientUxIsPlayerSlot(idx)) return false;
	const char* cn = EntNetClassName(idx);
	if (ClientUxIsPlayerPawnClass(cn)) return false;
	if (ClientUxIsClientRagdollClass(cn))
		return !(si && ClientUxIsInfectedRagdollClass(cn));
	if (si)
		return false;
	// zombie_death already nailed this id. Client m_iHealth / m_lifeState on Infected
	// often lag "alive"; do not use them. Keep hiding while the slot is still that
	// common/Witch; drop only on pointer recycle / class change.
	if (IsCommonInfectedClass(cn))
		return true;
	return false;
}

static void ClientUxArmRagdollPulse() {
	g_noCorpseRagLeft = 3;
	g_noCorpseRagNextAt = GetTickCount();
}

void ClientUxReleaseNoCorpseTracks() {
	for (int i = 0; i < g_noCorpseN; ++i)
		ClientUxUnhideIdx(g_noCorpseEnt[i]);
	ClientUxClearNoCorpseTracks();
}

void ClientUxDropNoCorpseKind(bool si) {
	const bool keepRag = si ? g_optClientNoCorpseCi : g_optClientNoCorpseSi;
	int w = 0;
	for (int i = 0; i < g_noCorpseN; ++i) {
		if (g_noCorpseIsSi[i] == si) {
			const char* cn = EntNetClassName(g_noCorpseEnt[i]);
			if (keepRag && ClientUxIsClientRagdollClass(cn)) {
				g_noCorpseEnt[w] = g_noCorpseEnt[i];
				g_noCorpsePtr[w] = g_noCorpsePtr[i];
				g_noCorpseUntil[w] = g_noCorpseUntil[i];
				g_noCorpseIsSi[w] = !si;
				++w;
				continue;
			}
			ClientUxUnhideIdx(g_noCorpseEnt[i]);
			continue;
		}
		g_noCorpseEnt[w] = g_noCorpseEnt[i];
		g_noCorpsePtr[w] = g_noCorpsePtr[i];
		g_noCorpseUntil[w] = g_noCorpseUntil[i];
		g_noCorpseIsSi[w] = g_noCorpseIsSi[i];
		++w;
	}
	g_noCorpseN = w;
}

void ClientUxTrackCorpse(int ent, DWORD holdMs, bool si) {
	if (ent <= 0) return;
	if (ClientUxIsPlayerSlot(ent)) {
		ClientUxArmRagdollPulse();
		return;
	}
	const char* cn = EntNetClassName(ent);
	if (ClientUxIsPlayerPawnClass(cn)) {
		ClientUxArmRagdollPulse();
		return;
	}
	if (si && ClientUxIsInfectedRagdollClass(cn)) return;
	// Dissolve and no-corpse share this list. CI/Witch entries come from zombie_death.victim.
	const bool diss = si ? DissSiWanted() : DissCiWanted();
	if (si && !g_optClientNoCorpseSi && !diss) return;
	if (!si && !g_optClientNoCorpseCi && !diss) return;
	void* e = EntGet(ent);
	if (!EntReadable(e)) return;
	const DWORD until = GetTickCount() + holdMs;
	for (int i = 0; i < g_noCorpseN; ++i) {
		if (g_noCorpseEnt[i] == ent) {
			if (until > g_noCorpseUntil[i])
				g_noCorpseUntil[i] = until;
			g_noCorpseIsSi[i] = si;
			g_noCorpsePtr[i] = e;
			ClientUxHideEntHard(e, ent);
			return;
		}
	}
	if (g_noCorpseN >= kNoCorpseTrackMax) {
		ClientUxUnhideIdx(g_noCorpseEnt[0]);
		memmove(g_noCorpseEnt, g_noCorpseEnt + 1, (kNoCorpseTrackMax - 1) * sizeof(int));
		memmove(g_noCorpsePtr, g_noCorpsePtr + 1, (kNoCorpseTrackMax - 1) * sizeof(void*));
		memmove(g_noCorpseUntil, g_noCorpseUntil + 1, (kNoCorpseTrackMax - 1) * sizeof(DWORD));
		memmove(g_noCorpseIsSi, g_noCorpseIsSi + 1, (kNoCorpseTrackMax - 1) * sizeof(bool));
		g_noCorpseN = kNoCorpseTrackMax - 1;
	}
	g_noCorpseEnt[g_noCorpseN] = ent;
	g_noCorpsePtr[g_noCorpseN] = e;
	g_noCorpseUntil[g_noCorpseN] = until;
	g_noCorpseIsSi[g_noCorpseN] = si;
	++g_noCorpseN;
	ClientUxHideEntHard(e, ent);
	ClientUxArmRagdollPulse();
}

// Unified zombie_death path (verified listen + remote coop).
// victim = entity index; attacker = entity index (not userid).
// Sole source for corpse dissolve and no-corpse clear (CI / Witch / SI / Tank).
void ClientUxOnZombieDeath(void* ev) {
	if (!ev) return;
	const int attacker = EvInt(ev, "attacker", 0);
	const int victim = EvInt(ev, "victim", 0);
	if (victim <= 0 || victim >= 2048) return;

	const char* cn = EntNetClassName(victim);
	if (!cn || !cn[0]) return;

	enum { kNone, kCi, kWitch, kSi } kind = kNone;
	if (IsWitchClass(cn)) kind = kWitch;
	else if (!_stricmp(cn, "Infected") || !_stricmp(cn, "C_Infected")) kind = kCi;
	else if (!_stricmp(cn, "Tank") || !_stricmp(cn, "Boomer") || !_stricmp(cn, "Hunter")
		|| !_stricmp(cn, "Smoker") || !_stricmp(cn, "Jockey") || !_stricmp(cn, "Charger")
		|| !_stricmp(cn, "Spitter"))
		kind = kSi;
	else
		return;

	const int local = EngLocal();
	const bool localKill = local > 0 && attacker == local;

	if (kind == kCi) {
		if (DissCiWanted() && localKill)
			DissEnqueue(2, victim, true);
		if (g_optClientNoCorpseCi && !ClientUxIsPlayerSlot(victim)) {
			ClientUxTrackCorpse(victim, 2500, false);
			ClientUxArmRagdollPulse();
			ClientUxArmNoCorpseDestroy();
		}
		return;
	}
	if (kind == kWitch) {
		if (DissCiWanted())
			DissEnqueue(3, victim, true);
		if (g_optClientNoCorpseCi && !ClientUxIsPlayerSlot(victim)) {
			ClientUxTrackCorpse(victim, 2500, false);
			ClientUxArmRagdollPulse();
			ClientUxArmNoCorpseDestroy();
		}
		return;
	}
	// SI / Tank: never hide player slots 1-64.
	if (DissSiWanted() && localKill) {
		PlayerInfo pi{};
		if (EngPlayerInfo(victim, &pi) && pi.userid > 0)
			DissEnqueue(1, victim, false, pi.userid);
	}
	if (g_optClientNoCorpseSi) {
		ClientUxArmRagdollPulse();
		ClientUxArmNoCorpseDestroy();
	}
}

void ClientUxPaintNoCorpse() {
	const bool noCorpse = g_optClientNoCorpseSi || g_optClientNoCorpseCi;
	const bool dissHide = DissAnyWanted() && (g_noCorpseN > 0 || g_noCorpseRagLeft > 0);
	if (!noCorpse && !dissHide) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || !g_entlist) return;

	const DWORD now = GetTickCount();

	int w = 0;
	for (int i = 0; i < g_noCorpseN; ++i) {
		const int ent = g_noCorpseEnt[i];
		void* expect = g_noCorpsePtr[i];
		void* e = EntGet(ent);
		const bool si = g_noCorpseIsSi[i];
		const bool expired = now > g_noCorpseUntil[i];
		if (ClientUxIsPlayerSlot(ent))
			continue;
		const char* cn = EntNetClassName(ent);
		if (ClientUxIsPlayerPawnClass(cn))
			continue;
		const bool rag = ClientUxIsClientRagdollClass(cn);
		const bool kindOff = rag
			? (!g_optClientNoCorpseSi && !g_optClientNoCorpseCi && !DissAnyWanted())
			: (si ? (!g_optClientNoCorpseSi && !DissSiWanted())
				: (!g_optClientNoCorpseCi && !DissCiWanted()));
		if (!e || e != expect || expired || kindOff || !ClientUxStillCorpse(ent, expect, si)) {
			if (e) ClientUxUnhideEnt(e);
			continue;
		}
		ClientUxHideEntHard(e, ent);
		g_noCorpseEnt[w] = ent;
		g_noCorpsePtr[w] = expect;
		g_noCorpseUntil[w] = g_noCorpseUntil[i];
		g_noCorpseIsSi[w] = si;
		++w;
	}
	g_noCorpseN = w;

	// After a death: at most 3 pulses, newest 48 slots, indices 65+. Budget ~48
	// EntNetClassName calls, not a full entlist walk.
	if (g_noCorpseRagLeft > 0 && now >= g_noCorpseRagNextAt) {
		--g_noCorpseRagLeft;
		g_noCorpseRagNextAt = now + 90;
		int hi = EntHighestIndex();
		if (hi > 2048) hi = 2048;
		if (hi >= 65) {
			int lo = (hi > 48) ? (hi - 48) : 65;
			if (lo < 65) lo = 65;
			for (int i = lo; i <= hi; ++i) {
				if (ClientUxIsPlayerSlot(i)) continue;
				const char* cn = EntNetClassName(i);
				if (!ClientUxIsClientRagdollClass(cn)) continue;
				void* e = EntGet(i);
				if (!e) continue;
				const bool infectedRag = ClientUxIsInfectedRagdollClass(cn);
				if (infectedRag) {
					if (!g_optClientNoCorpseCi && !DissCiWanted()) continue;
					ClientUxTrackCorpse(i, 2500, false);
				} else {
					if (!g_optClientNoCorpseSi && !DissSiWanted()) continue;
					ClientUxTrackCorpse(i, 2500, true);
				}
			}
		}
	}
}

#include "settings/skeeto_settings_registry.h"

static bool g_loadHadDissolveCiKey = false;

void NoCorpseSettingsResetDefaults() {
	g_optClientNoCorpseSi = false;
	g_optClientNoCorpseCi = false;
	g_optClientCorpseDissolve = false;
	g_optClientCorpseDissolveCi = false;
	g_optClientDissolveRagClean = false;
	g_dissRagCleanNextAt = 0;
	g_optClientDissolveType = 2;
	g_optClientDissolveMs = 550;
	g_optIncapRoll = false;
	g_optScorch = false;
}

void NoCorpseSettingsLoadBegin() {
	g_loadHadDissolveCiKey = false;
}
bool NoCorpseHadDissolveCiKey() {
	return g_loadHadDissolveCiKey;
}

static void NoCorpseSettingsSave(FILE* f) {
	if (!f) return;
	fprintf(f, "client_no_corpse_si=%d\n", g_optClientNoCorpseSi ? 1 : 0);
	fprintf(f, "client_no_corpse_ci=%d\n", g_optClientNoCorpseCi ? 1 : 0);
	fprintf(f, "client_corpse_dissolve=%d\n", g_optClientCorpseDissolve ? 1 : 0);
	fprintf(f, "client_corpse_dissolve_ci=%d\n", g_optClientCorpseDissolveCi ? 1 : 0);
	fprintf(f, "client_corpse_dissolve_type=%d\n", g_optClientDissolveType);
	fprintf(f, "client_corpse_dissolve_ms=%d\n", g_optClientDissolveMs);
	fprintf(f, "client_dissolve_rag_clean=%d\n", g_optClientDissolveRagClean ? 1 : 0);
	fprintf(f, "script_incap_roll=%d\n", g_optIncapRoll ? 1 : 0);
	fprintf(f, "script_scorch=%d\n", g_optScorch ? 1 : 0);
}
static void NoCorpseSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "client_no_corpse_si") && sscanf(value, "%d", &v) == 1)
		g_optClientNoCorpseSi = v != 0;
	else if (!_stricmp(key, "client_no_corpse_ci") && sscanf(value, "%d", &v) == 1)
		g_optClientNoCorpseCi = v != 0;
	else if (!_stricmp(key, "client_corpse_dissolve") && sscanf(value, "%d", &v) == 1)
		g_optClientCorpseDissolve = v != 0;
	else if (!_stricmp(key, "client_corpse_dissolve_ci") && sscanf(value, "%d", &v) == 1) {
		g_optClientCorpseDissolveCi = v != 0;
		g_loadHadDissolveCiKey = true;
	} else if (!_stricmp(key, "client_corpse_dissolve_type") && sscanf(value, "%d", &v) == 1) {
		if (v < 0) v = 0;
		if (v > 3) v = 3;
		g_optClientDissolveType = v;
	} else if (!_stricmp(key, "client_corpse_dissolve_ms") && sscanf(value, "%d", &v) == 1) {
		if (v < kDissMsMin) v = kDissMsMin;
		if (v > kDissMsMax) v = kDissMsMax;
		g_optClientDissolveMs = v;
	} else if (!_stricmp(key, "client_dissolve_rag_clean") && sscanf(value, "%d", &v) == 1)
		g_optClientDissolveRagClean = v != 0;
	else if (!_stricmp(key, "script_incap_roll") && sscanf(value, "%d", &v) == 1)
		g_optIncapRoll = v != 0;
	else if (!_stricmp(key, "script_scorch") && sscanf(value, "%d", &v) == 1)
		g_optScorch = v != 0;
}
struct NoCorpseSettingsReg {
	NoCorpseSettingsReg() {
		SkeetoSettingsRegister({ "no_corpse", &NoCorpseSettingsSave, &NoCorpseSettingsLoad, &NoCorpseSettingsResetDefaults });
	}
};
static NoCorpseSettingsReg g_noCorpseSettingsReg;
