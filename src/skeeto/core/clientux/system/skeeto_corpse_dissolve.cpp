#include "clientux/system/skeeto_corpse_dissolve.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve_effects.h"
#include "clientux/system/skeeto_no_corpse_externs.h"
#include "bus/skeeto_proxy_bridge.h"
#include "shared/skeeto_render_effects.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_runtime.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>

bool g_optClientCorpseDissolve = false;   // SI/Tank particle dissolve (remote OK)
bool g_optClientCorpseDissolveCi = false; // Common + Witch particle dissolve (remote OK)
// Periodic cl_destroy_ragdolls. Standalone OK; also compatible with dissolve (unlike no-corpse
// cvar zeroing, does not fight particle parenting).
bool g_optClientDissolveRagClean = false;
DWORD g_dissRagCleanNextAt = 0;

bool DissSiWanted() { return g_optClientCorpseDissolve; }
bool DissCiWanted() { return g_optClientCorpseDissolveCi; }
bool DissAnyWanted() { return DissSiWanted() || DissCiWanted(); }
// Local CI candidates from the Paint gun trace; death matches these identities.
struct DissCiHurt {
	int idx;
	void* ptr;
	float org[3];
	DWORD at;
	bool haveOrg;
};
constexpr int kDissCiHurtMax = 12;
DissCiHurt g_dissCiHurt[kDissCiHurtMax]{};
static int g_dissCiHurtN = 0;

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
	bool heavy; // retained for enqueue defer hints (Witch); type is never forced from this
	void* expect; // SI/CI pointer guard; SI also carries userid + player_spawn epoch
};
static DissPending g_dissPending[kDissPendingMax]{};
static int g_dissPendingN = 0;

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
static bool DissLooksAlive(void* e, bool common) {
	const int offLife = common ? g_offLifeStateCommon : g_offLifeState;
	const int offHp = common ? g_offHealthCommon : g_offHealth;
	if (offLife < 0 || offLife > 0x4000 || offHp < 0 || offHp > 0x4000) return false;
	uint8_t* life = (uint8_t*)e + offLife;
	int* hp = (int*)((uint8_t*)e + offHp);
	if (!PtrCommitted(life) || !PtrCommitted(hp)) return false;
	return *life == 0 && *hp > 0;
}

void ClientUxDissolveDrop() {
	DissEffectsDrop();
	g_dissPendingN = 0;
	g_dissCiHurtN = 0;
	g_dissWindowN = 0;
	g_dissTickN = 0;
	g_dissCiLastApplyAt = 0;
}

void ClientUxDissolveShutdown(bool restoreTargets) {
	DissEffectsShutdown(restoreTargets);
	g_dissPendingN = 0;
	g_dissCiHurtN = 0;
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

void DissCiHurtNote(int ent, void* ptr) {
	if (ent <= 0 || !ptr || ClientUxIsPlayerSlot(ent)) return;
	const DWORD now = GetTickCount();
	for (int i = 0; i < g_dissCiHurtN; ++i) {
		if (g_dissCiHurt[i].idx != ent) continue;
		// Shotgun pellet storm (mirror CI hit feedback 70ms): keep the slot fresh but
		// Avoid repeated origin reads for the same traced CI candidate.
		if ((LONG)(now - g_dissCiHurt[i].at) < 70) {
			g_dissCiHurt[i].ptr = ptr;
			g_dissCiHurt[i].at = now;
			return;
		}
		g_dissCiHurt[i].ptr = ptr;
		g_dissCiHurt[i].at = now;
		g_dissCiHurt[i].haveOrg = DissReadCiOrigin(ptr, g_dissCiHurt[i].org);
		return;
	}
	if (g_dissCiHurtN >= kDissCiHurtMax) {
		memmove(g_dissCiHurt, g_dissCiHurt + 1, (kDissCiHurtMax - 1) * sizeof(DissCiHurt));
		g_dissCiHurtN = kDissCiHurtMax - 1;
	}
	DissCiHurt* h = &g_dissCiHurt[g_dissCiHurtN++];
	*h = {};
	h->idx = ent;
	h->ptr = ptr;
	h->at = now;
	h->haveOrg = DissReadCiOrigin(ptr, h->org);
}

void DissEnqueue(int kind, int id, bool heavy, int playerUserId) {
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
			if (g_dissPending[i].kind == kind && g_dissPending[i].id == id) return;
		if (kind == 2 && !EntReadable(e)) return; // caller should DissEnqueueAt(victim_*)
	}
	DissPending* p = &g_dissPending[g_dissPendingN++];
	*p = {};
	p->kind = kind;
	p->id = id;
	p->playerUserId = kind == 1 ? playerUserId : 0;
	p->playerSpawnEpoch = kind == 1 ? playerSpawnEpoch : 0;
	p->heavy = heavy;
	p->expect = (kind == 1 || kind == 2) ? e : nullptr;
	if (kind == 2) {
		if (DissReadCiOrigin(e, p->origin) || DissReadOrigin(e, p->origin))
			p->haveOrigin = true;
	} else if (DissReadOrigin(e, p->origin)) {
		p->haveOrigin = true;
	}
	const DWORD t = GetTickCount();
	const DWORD defer = (kind == 3) ? 50u : (kind == 2 ? 16u : 32u);
	p->nextAt = t + defer;
	p->bornAt = t;
	Log("dissolve: enqueue kind=%d id=%d heavy=%d origin=%d pending=%d",
		kind, id, heavy ? 1 : 0, p->haveOrigin ? 1 : 0, g_dissPendingN);
}

static void DissEnqueueAt(int kind, float x, float y, float z, bool heavy = false) {
	const bool want = (kind == 1) ? DissSiWanted() : DissCiWanted();
	if (!want || g_dissPendingN >= kDissPendingMax) return;
	for (int i = 0; i < g_dissPendingN; ++i) {
		if (g_dissPending[i].kind != kind || !g_dissPending[i].haveOrigin) continue;
		const float dx = g_dissPending[i].origin[0] - x;
		const float dy = g_dissPending[i].origin[1] - y;
		const float dz = g_dissPending[i].origin[2] - z;
		if (dx * dx + dy * dy + dz * dz <= 64.f * 64.f) return; // same death
	}
	DissPending* p = &g_dissPending[g_dissPendingN++];
	*p = {};
	p->kind = kind;
	p->id = 0;
	p->haveOrigin = true;
	p->heavy = heavy;
	p->origin[0] = x;
	p->origin[1] = y;
	p->origin[2] = z;
	const DWORD t = GetTickCount();
	p->nextAt = t + ((kind == 3) ? 50u : 16u);
	p->bornAt = t;
	Log("dissolve: enqueue kind=%d at=%.0f,%.0f,%.0f heavy=%d pending=%d",
		kind, x, y, z, heavy ? 1 : 0, g_dissPendingN);
}

void ClientUxDissolveOnPlayerSpawn(void* ev) {
	if (!ev) return;
	const int userid = EvInt(ev, "userid");
	if (userid > 0 && DissPlayerLifeTracked(userid))
		DissPlayerLifeAdvance(userid);
}

static int DissCiHurtTake(float x, float y, float z, bool haveVictim) {
	const DWORD now = GetTickCount();
	int best = 0;
	DWORD bestAt = 0;
	float bestD = 160.f * 160.f;
	int recent = 0;
	DWORD recentAt = 0;
	int w = 0;
	for (int i = 0; i < g_dissCiHurtN; ++i) {
		DissCiHurt h = g_dissCiHurt[i];
		if ((LONG)(now - h.at) > 900) continue;
		void* e = EntGet(h.idx);
		const bool same = (e == h.ptr);
		if (same || h.haveOrg)
			g_dissCiHurt[w++] = h;
		if ((LONG)(now - h.at) > 700) continue;
		float ox = h.org[0], oy = h.org[1], oz = h.org[2];
		bool have = h.haveOrg;
		if (same) {
			float cur[3];
			if (DissReadCiOrigin(e, cur)) {
				ox = cur[0]; oy = cur[1]; oz = cur[2];
				have = true;
			}
		}
		if (!haveVictim) {
			if ((LONG)(now - h.at) <= 400 && (!recent || (LONG)(h.at - recentAt) >= 0)) {
				recent = h.idx;
				recentAt = h.at;
			}
			continue;
		}
		if (!have) continue;
		const float dx = ox - x, dy = oy - y, dz = oz - z;
		const float d = dx * dx + dy * dy + dz * dz;
		if (d > bestD) continue;
		if (!best || d < bestD - 1.f || (d <= bestD && (LONG)(h.at - bestAt) >= 0)) {
			best = h.idx; bestAt = h.at; bestD = d;
		}
	}
	g_dissCiHurtN = w;
	return haveVictim ? best : recent;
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
		if (!DissRagdollNet(cn) && !DissRagdollVt(e)) continue;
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
		g_dissRagCleanNextAt = 0;
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame()) {
		g_dissRagCleanNextAt = 0;
		return;
	}
	const DWORD now = GetTickCount();
	if (g_dissRagCleanNextAt && (LONG)(now - g_dissRagCleanNextAt) < 0)
		return;
	g_dissRagCleanNextAt = now + kDissRagCleanIntervalMs;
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
	if (!DissAnyWanted()
		|| (DissSiWanted() && g_optClientNoCorpseSi)
		|| (DissCiWanted() && g_optClientNoCorpseCi)) {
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
	if ((LONG)(now - g_dissWindowAt) > 100) {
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
	int hi = EntHighestIndex();
	if (hi > 2048) hi = 2048;
	// Cand list is a bounded, typed ragdoll backup for SI/Witch. CI never pays for a wide scan here.
	bool wantCandScan = false;
	for (int i = 0; i < g_dissPendingN; ++i) {
		const DissPending& it = g_dissPending[i];
		if ((LONG)(now - it.nextAt) < 0) continue;
		if (it.kind == 1 || it.kind == 3)
			wantCandScan = true;
	}
	if (hi > 0 && wantCandScan) {
		// Plan + Necola recipe: HighestIndex tail ≤64, empty early-out, class after.
		int lo = hi > 64 ? hi - 64 : 1;
		if (lo < 1) lo = 1;
		for (int i = hi; i >= lo && nc < 16; --i) {
			if (ClientUxIsPlayerSlot(i)) continue;
			void* e = EntGet(i);
			if (!e) continue;
			if (!EntReadable(e) || DissIsFx(e) || DissTargetBusy(e)) continue;
			const char* cn = EntNetClassName(i);
			if (!DissRagdollNet(cn)) continue;
			cands[nc].idx = i;
			cands[nc].ent = e;
			cands[nc].haveOrigin = DissReadOrigin(e, cands[nc].origin);
			++nc;
		}
	}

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
		// CI create budget before any expensive match/scan — defer only.
		if (item.kind == 2) {
			if (!DissCiWanted() || !item.haveOrigin) continue;
			if (ciActiveN >= kDissCiActiveMax
				|| DissEffectsActiveCount() >= kDissActiveMax
				|| g_dissTickN >= 1
				|| g_dissWindowN >= 1
				|| (g_dissCiLastApplyAt
					&& (LONG)(now - g_dissCiLastApplyAt) < (LONG)kDissCiMinGapMs)) {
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
			if (!item.expect || item.id <= 0 || item.playerUserId <= 0
				|| !DissPlayerLifeCurrent(item.playerUserId, item.playerSpawnEpoch)) continue;
			void* pawn = EntGet(item.id);
			if (pawn != item.expect) continue; // recycled — miss rather than NODRAW living SI
			const int team = DissTeam(pawn);
			if (team == 2) continue;
			if (team == 3 && EntReadable(pawn)) {
				// Death-frame lifeState often still "alive". Only reject when the
				// same pointer looks alive well after the death enqueue (respawn reuse).
				if (DissLooksAlive(pawn, false) && (LONG)(now - item.bornAt) > 150)
					continue;
				if (!item.haveOrigin && DissReadOrigin(pawn, item.origin))
					item.haveOrigin = true;
				if (!DissTargetBusy(pawn)) {
					chosen = pawn;
					chosenIdx = item.id;
				}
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
			// Client lifeState cannot prove dead; trust hurt/Trace id glued to death anchor,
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
				if (e0 && (!item.expect || e0 == item.expect) && EntReadable(e0)
					&& !ClientUxIsPlayerSlot(item.id) && !DissTargetBusy(e0)) {
					const char* cn0 = EntNetClassName(item.id);
					if (IsCommonInfectedClass(cn0) && !IsWitchClass(cn0) && glued(e0))
						idx = item.id;
				}
			}
			if (idx <= 0) {
				const int hurt = DissCiHurtTake(item.origin[0], item.origin[1], item.origin[2], true);
				void* he = hurt > 0 ? EntGet(hurt) : nullptr;
				if (he && EntReadable(he) && !ClientUxIsPlayerSlot(hurt) && !DissTargetBusy(he)) {
					const char* hcn = EntNetClassName(hurt);
					if (IsCommonInfectedClass(hcn) && !IsWitchClass(hcn) && glued(he))
						idx = hurt;
				}
			}
			// Ragdoll scan only when cheap identity missed (budget already gated above).
			if (idx <= 0)
				idx = DissNearestRagAt(item.origin, 128.f);
			void* e = idx > 0 ? EntGet(idx) : nullptr;
			if (e && EntReadable(e) && !DissTargetBusy(e)) {
				chosen = e;
				chosenIdx = idx;
				item.id = idx;
				item.expect = e;
				item.heavy = true; // exact kill id / ragdoll at death — OK even if lifeState lags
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
				if (EntReadable(e) && !DissTargetBusy(e)) {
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
			if (item.kind == 2 && ciActiveN >= kDissCiActiveMax) {
				item.nextAt = now + 40u;
				g_dissPending[pw++] = item;
				continue;
			}
			const bool trustExact = (item.kind == 2) ? item.heavy
				: (item.id > 0 && chosenIdx == item.id);
			if (DissApply(chosen, chosenIdx, trustExact,
				item.playerUserId, item.playerSpawnEpoch)) {
				++g_dissTickN;
				++g_dissWindowN;
				if (item.kind == 2) {
					g_dissCiLastApplyAt = now;
					++ciActiveN;
					for (int j = i + 1; j < g_dissPendingN; ++j) {
						DissPending& o = g_dissPending[j];
						if (o.kind != 2) continue;
						if (o.id > 0 && item.id > 0 && o.id == item.id) {
							o.tries = 99;
							continue;
						}
						if (!item.haveOrigin || !o.haveOrigin) continue;
						const float dx = o.origin[0] - item.origin[0];
						const float dy = o.origin[1] - item.origin[1];
						const float dz = o.origin[2] - item.origin[2];
						if (dx * dx + dy * dy + dz * dz <= 64.f * 64.f)
							o.tries = 99;
					}
				}
				continue;
			}
			DissLog("apply failed");
			if (item.kind == 2) continue; // one death → one apply attempt
		} else if (chosen) {
			g_dissPending[pw++] = item; // rate-limited: keep without burning tries
			continue;
		} else if (!chosen && item.tries == 0) {
			Log("dissolve: no target kind=%d id=%d cands=%d haveOrigin=%d",
				item.kind, item.id, nc, item.haveOrigin ? 1 : 0);
		}
		if (item.kind == 2) continue; // CI handled above (retry≤1 or drop)
		++item.tries;
		item.nextAt = now + 80u;
		if (item.tries < tryCap && (LONG)(now - item.bornAt) <= (LONG)lifeMs)
			g_dissPending[pw++] = item;
	}
	g_dissPendingN = pw;
}
