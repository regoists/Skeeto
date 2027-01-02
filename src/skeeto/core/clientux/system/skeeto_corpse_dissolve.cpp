#include "clientux/system/skeeto_corpse_dissolve.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/skeeto_feature_gate.h"
#include "settings/skeeto_listen_local_settings.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve_effects.h"
#include "shared/skeeto_render_effects.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_runtime.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <optional>

// Periodic cl_destroy_ragdolls. Standalone OK; also compatible with dissolve (unlike no-corpse
// cvar zeroing, does not fight particle parenting).
bool g_optClientDissolveRagClean = false;
// A deadline of zero is valid at the GetTickCount wrap.
static std::optional<DWORD> g_dissRagCleanNextAt;

void ClientUxResetDissolveRagCleanTimer() {
	g_dissRagCleanNextAt.reset();
}

void ClientUxToggleDissolveRagClean() {
	g_optClientDissolveRagClean = !g_optClientDissolveRagClean;
	if (!g_optClientDissolveRagClean) ClientUxResetDissolveRagCleanTimer();
	Log("menu: clientDissolveRagClean=%d", g_optClientDissolveRagClean ? 1 : 0);
}

bool DissSiWanted() { return g_optClientCorpseDissolve && !g_optClientNoCorpseSi; }
bool DissCiWanted() { return g_optClientCorpseDissolveCi && !g_optClientNoCorpseCi; }
bool DissAnyWanted() { return DissSiWanted() || DissCiWanted(); }
static constexpr int kDissPendingMax = 16;
struct DissPending {
	int kind;
	int id;
	int playerUserId;
	unsigned int playerSpawnEpoch;
	int tries;
	DWORD nextAt;
	DWORD bornAt;
	float origin[3];
	bool haveOrigin;
	void* expect; // Death-time pointer guard; SI also carries userid + player_spawn epoch
};
static DissPending g_dissPending[kDissPendingMax]{};
static int g_dissPendingN = 0;
static DissolveStats g_dissStats{};

DissolveStats ClientUxDissolveStats() { return g_dissStats; }

static bool DissPlayerLifeTracked(int userid) {
	for (int i = 0; i < g_dissPendingN; ++i)
		if (g_dissPending[i].kind == 1 && g_dissPending[i].playerUserId == userid) return true;
	return DissEffectsHoldPlayer(userid);
}

static DWORD g_dissWindowAt = 0;
static int g_dissWindowN = 0;
static DWORD g_dissTick = 0;
static int g_dissTickN = 0;
static DWORD g_dissCiLastApplyAt = 0;
static constexpr DWORD kDissCiMinGapMs = 175; // multi-kill hitch: hard gap between CI creates
static constexpr int kDissCiActiveMax = 3;    // CI share of kDissActiveMax
static constexpr DWORD kDissSiPendingLifeMs = 700;
static constexpr DWORD kDissWitchDeferMs = 50; // longest initial delay before target selection
static bool DissLooksAlive(void* e, bool common) {
	const int offLife = common ? g_offLifeStateCommon : g_offLifeState;
	const int offHp = common ? g_offHealthCommon : g_offHealth;
	if (offLife < 0 || offLife > 0x4000 || offHp < 0 || offHp > 0x4000) return false;
	uint8_t* life = (uint8_t*)e + offLife;
	int* hp = (int*)((uint8_t*)e + offHp);
	if (!PtrCommitted(life) || !PtrCommitted(hp)) return false;
	return *life == 0 && *hp > 0;
}

static void DissResetQueue() {
	ClientUxResetDissolveRagCleanTimer();
	g_dissStats = {};
	g_dissPendingN = 0;
	g_dissTick = g_dissWindowAt = 0;
	g_dissWindowN = 0;
	g_dissTickN = 0;
	g_dissCiLastApplyAt = 0;
}

void ClientUxDissolveDrop() {
	DissEffectsDrop();
	DissResetQueue();
}

void ClientUxDissolveShutdown(bool restoreTargets) {
	DissEffectsShutdown(restoreTargets);
	DissResetQueue();
}

static bool DissReadCiOrigin(void* e, float out[3]) {
	const int off = (g_offOriginCommon >= 0 && g_offOriginCommon <= 0x4000)
		? g_offOriginCommon : g_offOrigin;
	if (!e || !out || off < 0 || off > 0x4000) return false;
	float* o = (float*)((uint8_t*)e + off);
	if (!PtrCommitted(o) || !PtrCommitted(o + 2)) return false;
	out[0] = o[0]; out[1] = o[1]; out[2] = o[2];
	return out[0] == out[0] && out[1] == out[1] && out[2] == out[2];
}

void DissEnqueue(int kind, int id, int playerUserId) {
	const bool want = (kind == 1) ? DissSiWanted() : DissCiWanted();
	if (!want || id <= 0 || g_dissPendingN >= kDissPendingMax) return;
	void* e = EntGet(id);
	unsigned int playerSpawnEpoch = 0;
	if (kind == 1) {
		// Caller passes an entity index (not userid); SI also captures its spawn epoch.
		if (!EntReadable(e) || DissTeam(e) != 3 || playerUserId <= 0) return;
		playerSpawnEpoch = DissPlayerLifeEpoch(playerUserId, true);
		for (int i = 0; i < g_dissPendingN; ++i) {
			if (g_dissPending[i].kind != 1) continue;
			if (g_dissPending[i].playerUserId == playerUserId
				&& g_dissPending[i].playerSpawnEpoch == playerSpawnEpoch
				&& (g_dissPending[i].id == id || g_dissPending[i].expect == e)) return;
		}
	} else {
		for (int i = 0; i < g_dissPendingN; ++i)
			if (g_dissPending[i].kind == kind && g_dissPending[i].id == id && g_dissPending[i].expect == e) return;
		if (!EntReadable(e)) return;
	}
	DissPending* p = &g_dissPending[g_dissPendingN++];
	*p = {};
	p->kind = kind;
	p->id = id;
	p->playerUserId = kind == 1 ? playerUserId : 0;
	p->playerSpawnEpoch = kind == 1 ? playerSpawnEpoch : 0;
	p->expect = e;
	if (kind == 2) {
		if (DissReadCiOrigin(e, p->origin) || DissReadOrigin(e, p->origin))
			p->haveOrigin = true;
	} else if (DissReadOrigin(e, p->origin)) {
		p->haveOrigin = true;
	}
	const DWORD t = GetTickCount();
	const DWORD defer = (kind == 3) ? kDissWitchDeferMs : (kind == 2 ? 16u : 32u);
	p->nextAt = t + defer;
	p->bornAt = t;
	++g_dissStats.queued;
}

void ClientUxDissolveOnPlayerSpawn(void* ev) {
	if (!ev) return;
	const int userid = EvInt(ev, "userid");
	if (userid > 0 && DissPlayerLifeTracked(userid))
		DissPlayerLifeAdvance(userid);
}

// Ragdoll only near death anchor. Never "nearest living Infected" — that is the invisible-enemy bug.
// Client cannot reliably tell Infected dead vs alive via lifeState/hp.
static int DissNearestRagAt(const float* org, float maxDist) {
	if (!org || maxDist <= 0.f || !g_entlist) return 0;
	const float maxD = maxDist * maxDist;
	int hi = EntHighestIndex();
	if (hi > 2048) hi = 2048;
	if (hi < 65) return 0;
	int best = 0;
	float bestD = maxD;
	int budget = 192; // was 768; multi-kill miss path hitch
	for (int i = hi; i >= 65 && budget > 0; --i, --budget) {
		if (ClientUxIsPlayerSlot(i)) continue;
		void* e = EntGet(i);
		if (!e) continue;
		if (!EntReadable(e) || DissIsFx(e) || DissTargetBusy(e)) continue;
		float o[3];
		if (!DissReadOrigin(e, o) && !DissReadCiOrigin(e, o)) continue;
		const float dx = o[0] - org[0], dy = o[1] - org[1], dz = o[2] - org[2];
		const float d = dx * dx + dy * dy + dz * dz;
		if (d > bestD) continue;
		const char* cn = EntNetClassName(i);
		if (!ClientUxIsClientRagdollClass(cn)) continue;
		if (IsCommonInfectedClass(cn) || IsWitchClass(cn)) continue;
		bestD = d;
		best = i;
	}
	return best;
}

// Like cfg: alias st "cl_destroy_ragdolls; wait 50; st".
// Must use ClientCmd_Unrestricted: ClientCmd silently drops this command even after
// UnlockConCommand (log showed option on + dissolve working, but never a successful
// UnlockCmd(cl_destroy_ragdolls) fire path that cleared ragdolls).
void ClientUxDissolveRagCleanPump() {
	if (!g_optClientDissolveRagClean) {
		ClientUxResetDissolveRagCleanTimer();
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame()) {
		ClientUxResetDissolveRagCleanTimer();
		return;
	}
	const DWORD now = GetTickCount();
	if (!g_dissRagCleanNextAt) g_dissRagCleanNextAt.emplace(now);
	const LONG dueMs = (LONG)(now - *g_dissRagCleanNextAt);
	if (dueMs < 0) return;
	// Allow one initial target selection window, even in a continuous death queue.
	// Only a client ragdoll parent would lose its effect to cl_destroy_ragdolls.
	if (g_dissPendingN && (DWORD)dueMs < kDissWitchDeferMs) return;
	if (DissEffectsHoldRagdoll()) return;
	g_dissRagCleanNextAt.emplace(now + kDissRagCleanIntervalMs);
	ClientUxFireDestroyRagdolls();
	static int s_fireLog = 12;
	if (s_fireLog > 0) {
		--s_fireLog;
		Log("dissolve-rag-clean: Unrestricted cl_destroy_ragdolls");
	}
}

void ClientUxDissolvePump() {
	if (!DissAnyWanted() && DissEffectsActiveCount() == 0 && g_dissPendingN == 0)
		return;
	if (!DissAnyWanted()) {
		if (DissEffectsActiveCount() || g_dissPendingN) ClientUxDissolveShutdown(true);
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame() || !g_entlist) {
		if (DissEffectsActiveCount() || g_dissPendingN) ClientUxDissolveShutdown(false);
		return;
	}
	const DWORD now = GetTickCount();
	DissEffectsPump(now);
	if (g_dissPendingN <= 0) return;
	if (!ClientUxDissolveResolve()) {
		g_dissPendingN = 0;
		return;
	}
	if (now != g_dissTick) {
		g_dissTick = now;
		g_dissTickN = 0;
	}
	// Elapsed time is unsigned: the first window may start after 2^31 ms of uptime.
	if (now - g_dissWindowAt > 100u) {
		g_dissWindowAt = now;
		g_dissWindowN = 0;
	}
	int ciActiveN = DissEffectsCommonCount();

	struct Cand {
		int idx;
		void* ent;
		float origin[3];
		bool haveOrigin;
	};
	Cand cands[16]{};
	int nc = 0;
	bool scannedRagdolls = false;
	// No scan on the exact path. SI and Witch share one bounded fallback per Paint.
	auto collectRagdolls = [&]() {
		scannedRagdolls = true;
		int hi = EntHighestIndex();
		if (hi > 2048) hi = 2048;
		const int lo = hi > 64 ? hi - 63 : 1;
		for (int i = hi; i >= lo && nc < 16; --i) {
			if (ClientUxIsPlayerSlot(i)) continue;
			void* e = EntGet(i);
			if (!e) continue;
			if (!EntReadable(e) || DissIsFx(e) || DissTargetBusy(e)) continue;
			const char* cn = EntNetClassName(i);
			if (!ClientUxIsClientRagdollClass(cn)) continue;
			cands[nc].idx = i;
			cands[nc].ent = e;
			cands[nc].haveOrigin = DissReadOrigin(e, cands[nc].origin);
			++nc;
		}
	};

	bool scannedCiRagdolls = false;
	int pw = 0;
	for (int i = 0; i < g_dissPendingN; ++i) {
		DissPending item = g_dissPending[i];
		const DWORD lifeMs = (item.kind == 1) ? kDissSiPendingLifeMs
			: ((item.kind == 2) ? 900u : 1200u);
		const int tryCap = (item.kind == 1) ? 10 : ((item.kind == 2) ? 8 : 20);
		if ((LONG)(now - item.bornAt) > (LONG)lifeMs || item.tries >= tryCap)
			continue;
		if ((LONG)(now - item.nextAt) < 0) {
			g_dissPending[pw++] = item;
			continue;
		}
		if (DissTargetBusy(item.expect)) continue; // A second death event arrived after apply.
		// CI create budget before any expensive match/scan — defer only.
		if (item.kind == 2) {
			if (!DissCiWanted() || !item.haveOrigin) continue;
			if (ciActiveN >= kDissCiActiveMax
				|| DissEffectsActiveCount() >= kDissActiveMax
				|| g_dissTickN >= 1
				|| g_dissWindowN >= 1
				|| (g_dissCiLastApplyAt
					&& now - g_dissCiLastApplyAt < kDissCiMinGapMs)) {
				DWORD due = now + 40u;
				if (g_dissCiLastApplyAt) {
					const DWORD gapDue = g_dissCiLastApplyAt + kDissCiMinGapMs;
					if ((LONG)(gapDue - due) > 0) due = gapDue;
				}
				item.nextAt = due;
				g_dissPending[pw++] = item;
				continue;
			}
		}
		void* chosen = nullptr;
		int chosenIdx = 0;
		auto pickNear = [&](float maxDist) -> int {
			// Only typed ragdolls qualify; client life/health fields cannot prove a corpse.
			int best = -1;
			float bestD = maxDist * maxDist;
			if (!item.haveOrigin || maxDist <= 0.f) return -1;
			if (!scannedRagdolls) collectRagdolls();
			for (int c = 0; c < nc; ++c) {
				if (DissTargetBusy(cands[c].ent) || !cands[c].haveOrigin) continue;
				const float dx = item.origin[0] - cands[c].origin[0];
				const float dy = item.origin[1] - cands[c].origin[1];
				const float dz = item.origin[2] - cands[c].origin[2];
				const float d = dx * dx + dy * dy + dz * dz;
				if (d <= bestD) {
					bestD = d;
					best = c;
				}
			}
			return best;
		};
		if (item.kind == 1) {
			if (!DissSiWanted()) continue;
			// The event-time pointer is an extra guard; userid + spawn epoch catches
			// the same pointer reused for a later player life.
			if (!DissPlayerLifeCurrent(item.playerUserId, item.playerSpawnEpoch)) continue;
			void* pawn = EntGet(item.id);
			if (pawn != item.expect || EngPlayerForUserID(item.playerUserId) != item.id) continue;
			const int team = DissTeam(pawn);
			if (team == 2) continue;
			if (team == 3 && EntReadable(pawn)) {
				// Death-frame lifeState often still "alive". Only reject when the
				// same pointer looks alive well after the death enqueue (respawn reuse).
				if (DissLooksAlive(pawn, false) && (LONG)(now - item.bornAt) > 150)
					continue;
				if (!item.haveOrigin && DissReadOrigin(pawn, item.origin))
					item.haveOrigin = true;
				chosen = pawn;
				chosenIdx = item.id;
			}
			// Distance-limited ragdoll backup only. No "any ragdoll" fallback.
			if (!chosen && item.haveOrigin) {
				const int best = pickNear(192.f);
				if (best >= 0) {
					chosen = cands[best].ent;
					chosenIdx = cands[best].idx;
				}
			}
		} else if (item.kind == 2) {
			// Identity only — never "nearest Infected" (picks living neighbors → invisible enemy).
			// Client lifeState cannot prove dead; trust the death identity at its anchor,
			// else a ragdoll at the anchor. Miss if neither.
			auto glued = [&](void* e) -> bool {
				float o[3];
				if (!DissReadCiOrigin(e, o) && !DissReadOrigin(e, o)) return false;
				const float dx = o[0] - item.origin[0];
				const float dy = o[1] - item.origin[1];
				const float dz = o[2] - item.origin[2];
				return dx * dx + dy * dy + dz * dz <= 96.f * 96.f;
			};
			int idx = 0;
			if (item.id > 0) {
				void* e0 = EntGet(item.id);
				if (e0 && e0 == item.expect && EntReadable(e0)
					&& !ClientUxIsPlayerSlot(item.id)) {
					const char* cn0 = EntNetClassName(item.id);
					if (IsCommonInfectedClass(cn0) && !IsWitchClass(cn0) && glued(e0))
						idx = item.id;
				}
			}
			// Ragdoll scan only when cheap identity missed (budget already gated above).
			if (idx <= 0) {
				if (scannedCiRagdolls) {
					g_dissPending[pw++] = item;
					continue;
				}
				scannedCiRagdolls = true;
				idx = DissNearestRagAt(item.origin, 128.f);
			}
			void* e = idx > 0 ? EntGet(idx) : nullptr;
			if (e && EntReadable(e) && !DissTargetBusy(e)) {
				chosen = e;
				chosenIdx = idx;
			}
			if (!chosen) {
				if (item.tries < 4) {
					++item.tries;
					item.nextAt = now + 40u;
					g_dissPending[pw++] = item;
				}
				continue; // miss — do not grab a living neighbor
			}
		} else if (item.kind == 3) {
			if (!DissCiWanted()) continue;
			if (item.id > 0) {
				void* e = EntGet(item.id);
				if (e == item.expect && EntReadable(e) && IsWitchClass(EntNetClassName(item.id))) {
					if (!item.haveOrigin && DissReadOrigin(e, item.origin))
						item.haveOrigin = true;
					chosen = e;
					chosenIdx = item.id;
				}
			}
			if (!chosen && item.haveOrigin) {
				const int best = pickNear(128.f);
				if (best >= 0) {
					chosen = cands[best].ent;
					chosenIdx = cands[best].idx;
				}
			}
		}
		// 1 new DissApply / Paint. CI also gated by kDissCiMinGapMs / kDissCiActiveMax above.
		const int tickCap = 1;
		const int windowCap = 1;
		if (chosen && DissEffectsActiveCount() < kDissActiveMax
			&& g_dissTickN < tickCap && g_dissWindowN < windowCap) {
			const bool trustExact = chosenIdx == item.id && chosen == item.expect;
			if (DissApply(chosen, chosenIdx, trustExact,
				item.playerUserId, item.playerSpawnEpoch)) {
				++g_dissStats.attached;
				++g_dissTickN;
				++g_dissWindowN;
				if (item.kind == 2) {
					g_dissCiLastApplyAt = now;
					++ciActiveN;
				}
				continue;
			}
			DissLog("apply failed");
			if (item.kind == 2) continue; // one death → one apply attempt
		} else if (chosen) {
			g_dissPending[pw++] = item; // rate-limited: keep without burning tries
			continue;
		}
		++item.tries;
		item.nextAt = now + 80u;
		if (item.tries < tryCap && (LONG)(now - item.bornAt) <= (LONG)lifeMs)
			g_dissPending[pw++] = item;
	}
	g_dissPendingN = pw;
}
