#include "clientux/system/skeeto_corpse_dissolve_effects.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_no_corpse_externs.h"
#include "bus/skeeto_proxy_bridge.h"
#include "shared/skeeto_render_effects.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_runtime.h"
#include <cstdint>
#include <cstring>

int g_optClientDissolveType = 2;        // 0 Normal / 1 Electrical / 2 Electrical Light / 3 Core
int g_optClientDissolveMs = 550;        // effect lifetime + timing scale basis

// Client-only C_EntityDissolve. Game thread only. Paint calls the pump before the
// in-game panel early-out so a closed switch or a map edge can still release
// effects. Not a HUD: do not hang this on HudAnyCustomPaintWanted.
// Backend addresses come from the loaded client.dll. A signature miss leaves
// the menu switch on and spawns nothing.
static constexpr int kDissBytes = 0x680;
static constexpr int kDissStart = 0x63C;
static constexpr int kDissFadeInStart = 0x640;
static constexpr int kDissFadeInLen = 0x644;
static constexpr int kDissFadeModelStart = 0x648;
static constexpr int kDissFadeModelLen = 0x64C;
static constexpr int kDissFadeOutStart = 0x650;
static constexpr int kDissFadeOutLen = 0x654;
static constexpr int kDissType = 0x658;
static constexpr int kDissNextSpark = 0x65C;

struct DissActive {
	int fxIndex;
	void* fx;
	int targetIndex;
	void* target;
	int playerUserId;
	unsigned int playerSpawnEpoch;
	uint8_t oldMode;
	uint32_t oldClr;
	int oldEffects;
	bool haveRender;
	bool commonTarget; // CI/Infected class — concurrent budget + never NODRAW
	bool ragdollTarget;
	DWORD expireAt;
};
struct DissRecent {
	int playerUserId;
	void* ptr;
	DWORD at;
};
static DissActive g_dissActive[kDissActiveMax]{};
static int g_dissActiveN = 0;

static constexpr int kDissPlayerLifeMax = 64;
struct DissPlayerLife {
	int userid;
	unsigned int spawnEpoch;
	DWORD touchedAt;
};
static DissPlayerLife g_dissPlayerLife[kDissPlayerLifeMax]{};
static DissRecent g_dissRecent[16]{};
static int g_dissRecentN = 0;

static DissPlayerLife* DissPlayerLifeFind(int userid, bool create) {
	if (userid <= 0) return nullptr;
	const DWORD now = GetTickCount();
	int empty = -1;
	int oldest = -1;
	DWORD oldestAge = 0;
	for (int i = 0; i < kDissPlayerLifeMax; ++i) {
		DissPlayerLife& life = g_dissPlayerLife[i];
		if (life.userid == userid) {
			life.touchedAt = now;
			return &life;
		}
		if (life.userid == 0) {
			if (empty < 0) empty = i;
			continue;
		}
		const DWORD age = now - life.touchedAt;
		if (oldest < 0 || age > oldestAge) {
			oldest = i;
			oldestAge = age;
		}
	}
	if (!create) return nullptr;
	const int slot = empty >= 0 ? empty : oldest;
	if (slot < 0) return nullptr;
	DissPlayerLife& life = g_dissPlayerLife[slot];
	life = {};
	life.userid = userid;
	life.touchedAt = now;
	return &life;
}

unsigned int DissPlayerLifeEpoch(int userid, bool create) {
	DissPlayerLife* life = DissPlayerLifeFind(userid, create);
	return life ? life->spawnEpoch : 0xFFFFFFFFu;
}

bool DissPlayerLifeCurrent(int userid, unsigned int spawnEpoch) {
	return userid > 0 && DissPlayerLifeEpoch(userid, false) == spawnEpoch;
}

void DissPlayerLifeAdvance(int userid) {
	DissPlayerLife* life = DissPlayerLifeFind(userid, true);
	if (!life) return;
	++life->spawnEpoch;
	if (life->spawnEpoch == 0) ++life->spawnEpoch;
	// A server can respawn an SI on the same pawn inside the duplicate window.
	for (int i = 0; i < g_dissRecentN; ++i)
		if (g_dissRecent[i].playerUserId == userid) g_dissRecent[i] = {};
}

static int g_dissBackend = 0;
static int g_dissLogLeft = 6;
static void* (__cdecl* g_dissAlloc)(int) = nullptr;
static void* (__thiscall* g_dissCtor)(void*) = nullptr;
static void (__thiscall* g_dissSetModel)(void*, const void*) = nullptr;
static void (__thiscall* g_dissSetParent)(void*, void*, int) = nullptr;
static void (__thiscall* g_dissSetOrigin)(void*, const float*) = nullptr;
static void (__thiscall* g_dissDelete)(void*, void*) = nullptr;
static void** g_dissDeleteMgr = nullptr;
static void** g_dissVt = nullptr;
static void (__thiscall* g_dissAddFlags)(void*, int) = nullptr;
static void (__thiscall* g_dissSetEffect)(void*, void*) = nullptr;
static void (__thiscall* g_dissAddLeaf)(void*, int) = nullptr;
static void (__thiscall* g_dissThink)(void*) = nullptr;
static void* g_dissModelInfo = nullptr;
static const void* (__thiscall* g_dissFindModel)(void*, const char*) = nullptr;
static const void* g_dissGlow = nullptr;
static DWORD g_dissGlowRetryAt = 0;
static DWORD g_dissBackendRetryAt = 0;
static int g_dissApplyLogLeft = 3;
// Deferred hide of -lv client ragdoll that spawns a tick after dissolve apply.
static float g_dissPulseOrg[3]{};
static DWORD g_dissPulseNextAt = 0;
static DWORD g_dissPulseUntil = 0;
static int g_dissPulseLeft = 0;

void DissLog(const char* msg) {
	if (g_dissLogLeft <= 0) return;
	--g_dissLogLeft;
	Log("dissolve: %s", msg);
}

static bool DissBytes(const void* p, const void* sig, int n) {
	if (n <= 0 || !PtrCommitted(p) || !PtrCommitted((const uint8_t*)p + n - 1)) return false;
	return memcmp(p, sig, (size_t)n) == 0;
}

static uintptr_t DissRelCall(uintptr_t insn) {
	if (!PtrCommitted((void*)insn) || *(uint8_t*)insn != 0xE8) return 0;
	const int32_t rel = *(int32_t*)(insn + 1);
	const uintptr_t dest = insn + 5 + (uintptr_t)rel;
	return IsExec((void*)dest) ? dest : 0;
}

static void** DissRttiVtable(HMODULE mod, const char* rttiName) {
	// Disabled: a previous page-walk called VirtualQuery per byte across client.dll
	// and froze the game on the first SI death before backend-ready could log.
	(void)mod;
	(void)rttiName;
	return nullptr;
}

bool ClientUxDissolveResolve() {
	if (g_dissBackend != 0) return g_dissBackend > 0;
	// Do not latch a transient missing dependency as a build mismatch.
	// Pattern and slot failures below remain terminal for this map.
	const DWORD now = GetTickCount();
	if (g_dissBackendRetryAt && (LONG)(now - g_dissBackendRetryAt) < 0) return false;
	HMODULE client = GetModuleHandleA("client.dll");
	void* mi = GetIface("engine.dll", "VModelInfoClient004");
	if (!mi) mi = GetIface("engine.dll", "VModelInfoClient006");
	if (!client || !IfaceAlive(mi)) {
		g_dissBackendRetryAt = now + 2000u;
		DissLog(!client ? "client.dll missing" : "VModelInfo missing");
		return false;
	}
	g_dissBackendRetryAt = 0;
	g_dissBackend = -1;
	uintptr_t hits[4]{};
	const int nHits = CountPat("client.dll", "55 8B EC 56 68 80 06 00 00 E8", hits, 4);
	if (nHits <= 0) {
		DissLog("DissolveEffect prologue not found");
		return false;
	}
	const uint8_t* fn = nullptr;
	const uint8_t kPushSize[] = { 0x68, 0x80, 0x06, 0x00, 0x00 };
	const uint8_t kInitSlot[] = { 0x8B, 0x90, 0x70, 0x01, 0x00, 0x00 };
	const uint8_t kParent[] = { 0x6A, 0x00, 0x57, 0x8B, 0xCE, 0xE8 };
	const uint8_t kOrigin[] = { 0x50, 0x8B, 0xCE, 0xE8 };
	const uint8_t kOnData[] = { 0x8B, 0x46, 0x08, 0x8B, 0x50, 0x10, 0x8D, 0x4E, 0x08, 0x6A, 0x00, 0xFF, 0xD2 };
	const uint8_t kStart[] = { 0xF3, 0x0F, 0x11, 0x86, 0x3C, 0x06, 0x00, 0x00 };
	for (int i = 0; i < nHits && i < 4; ++i) {
		const uint8_t* cand = (const uint8_t*)hits[i];
		if (!DissBytes(cand + 4, kPushSize, 5) || *(cand + 9) != 0xE8 || *(cand + 0x17) != 0xE8
			|| !DissBytes(cand + 0x24, kInitSlot, 6) || !DissBytes(cand + 0x39, "\x8B\x0D", 2)
			|| *(cand + 0x3F) != 0x56 || *(cand + 0x40) != 0xE8
			|| !DissBytes(cand + 0x5A, kParent, 6) || !DissBytes(cand + 0x7A, kOrigin, 4)
			|| !DissBytes(cand + 0x64, kOnData, 13) || !DissBytes(cand + 0x87, kStart, 8)
			|| *(cand + 0x4E) != 0x68 || *(cand + 0x55) != 0xE8 || *(cand + 0xFE) != 0xE8)
			continue;
		fn = cand;
		break;
	}
	if (!fn) {
		DissLog("DissolveEffect body does not match this build");
		return false;
	}
	const uintptr_t alloc = DissRelCall((uintptr_t)fn + 9);
	const uintptr_t ctor = DissRelCall((uintptr_t)fn + 0x17);
	const uintptr_t setParent = DissRelCall((uintptr_t)fn + 0x5F);
	const uintptr_t setOrigin = DissRelCall((uintptr_t)fn + 0x7D);
	const uintptr_t del = DissRelCall((uintptr_t)fn + 0x40);
	const uintptr_t addFlags = DissRelCall((uintptr_t)fn + 0x55);
	const uintptr_t setEffect = DissRelCall((uintptr_t)fn + 0xFE);
	void** mgr = *(void***)(fn + 0x3B);
	if (!alloc || !ctor || !setParent || !setOrigin || !del || !addFlags || !setEffect
		|| !mgr || !PtrCommitted(mgr)) {
		DissLog("DissolveEffect call targets failed");
		return false;
	}
	void** vt = nullptr;
	const uint8_t* c = (const uint8_t*)ctor;
	for (int i = 0; i < 0x40; ++i) {
		if (!PtrCommitted(c + i + 6)) break;
		if (c[i] == 0xC7 && c[i + 1] == 0x06) {
			vt = *(void***)(c + i + 2);
			break;
		}
	}
	if (!vt || !PtrCommitted(vt) || !IsExec(vt[0]) || !IsExec(vt[0x170 / 4])) {
		DissLog("C_EntityDissolve vtable failed");
		return false;
	}
	uintptr_t modelHits[2]{};
	if (CountPat("client.dll", "55 8B EC 56 57 8B 7D 08 8B F1 3B 7E 60 74 41", modelHits, 2) != 1) {
		DissLog("SetModelPointer is not unique");
		return false;
	}
	auto findModel = (const void* (__thiscall*)(void*, const char*))VGet(mi, 41);
	if (!IsExec((void*)findModel)) {
		DissLog("FindOrLoadModel slot failed");
		return false;
	}
	g_dissAlloc = (void* (__cdecl*)(int))alloc;
	g_dissCtor = (void* (__thiscall*)(void*))ctor;
	g_dissSetParent = (void (__thiscall*)(void*, void*, int))setParent;
	g_dissSetOrigin = (void (__thiscall*)(void*, const float*))setOrigin;
	g_dissDelete = (void (__thiscall*)(void*, void*))del;
	g_dissDeleteMgr = mgr;
	g_dissVt = vt;
	g_dissSetModel = (void (__thiscall*)(void*, const void*))modelHits[0];
	g_dissModelInfo = mi;
	g_dissFindModel = findModel;
	void** thinkVt = nullptr;
	for (int i = 0; i < 0x60; ++i) {
		if (!PtrCommitted(c + i + 7)) break;
		if (c[i] == 0xC7 && c[i + 1] == 0x46 && c[i + 2] == 0x0C) {
			thinkVt = *(void***)(c + i + 3);
			break;
		}
	}
	void* think = (thinkVt && PtrCommitted(thinkVt)) ? thinkVt[1] : nullptr;
	g_dissAddFlags = (void (__thiscall*)(void*, int))addFlags;
	g_dissSetEffect = (void (__thiscall*)(void*, void*))setEffect;
	g_dissAddLeaf = nullptr;
	g_dissThink = IsExec(think) ? (void (__thiscall*)(void*))think : nullptr;
	g_dissLogLeft = 24;
	g_dissBackend = 1;
	Log("dissolve: backend ready think=%d", g_dissThink ? 1 : 0);
	return true;
}

bool ClientUxDissolveBackendFailed() {
	return g_dissBackend < 0 || g_dissBackendRetryAt != 0;
}

bool DissIsFx(void* fx) {
	if (!fx || !g_dissVt || !EntReadable(fx)) return false;
	void** vt = *(void***)fx;
	return vt == g_dissVt;
}

static void DissDeleteFx(void* fx) {
	if (!DissIsFx(fx) || !g_dissDelete || !g_dissDeleteMgr || !PtrCommitted(g_dissDeleteMgr)) return;
	void* mgr = *g_dissDeleteMgr;
	if (!mgr || !EntReadable(mgr)) return;
	g_dissDelete(mgr, fx);
}

static void DissDrawFx(void* fx) {
	if (!DissIsFx(fx)) return;
	void* rend = (uint8_t*)fx + 4;
	if (!EntReadable(rend)) return;
	void** rvt = *(void***)rend;
	if (!PtrCommitted(rvt) || !IsExec(rvt[9])) return;
	auto drawModel = (int (__thiscall*)(void*, int, void*))rvt[9];
	uint8_t inst[16]{};
	inst[0] = 255;
	drawModel(rend, 1, inst);
}

bool DissReadOrigin(void* e, float out[3]) {
	if (!e || !out || g_offOrigin < 0 || g_offOrigin > 0x2000) return false;
	float* o = (float*)((uint8_t*)e + g_offOrigin);
	if (!PtrCommitted(o) || !PtrCommitted(o + 2)) return false;
	out[0] = o[0];
	out[1] = o[1];
	out[2] = o[2];
	return out[0] == out[0] && out[1] == out[1] && out[2] == out[2];
}

int DissTeam(void* e) {
	if (!e || g_offTeam < 0 || g_offTeam > 0x4000) return -1;
	int* t = (int*)((uint8_t*)e + g_offTeam);
	return PtrCommitted(t) ? *t : -1;
}

static void DissRemember(int playerUserId, void* ptr) {
	if (!ptr) return;
	const DWORD now = GetTickCount();
	for (int i = 0; i < g_dissRecentN; ++i) {
		if (g_dissRecent[i].ptr == ptr) {
			g_dissRecent[i].playerUserId = playerUserId;
			g_dissRecent[i].at = now;
			return;
		}
	}
	if (g_dissRecentN >= 16) {
		memmove(g_dissRecent, g_dissRecent + 1, 15 * sizeof(DissRecent));
		g_dissRecentN = 15;
	}
	g_dissRecent[g_dissRecentN].playerUserId = playerUserId;
	g_dissRecent[g_dissRecentN].ptr = ptr;
	g_dissRecent[g_dissRecentN].at = now;
	++g_dissRecentN;
}

static bool DissRecentHit(void* ptr) {
	const DWORD now = GetTickCount();
	int w = 0;
	bool hit = false;
	for (int i = 0; i < g_dissRecentN; ++i) {
		if (!g_dissRecent[i].ptr || now - g_dissRecent[i].at > 2000u) continue;
		if (g_dissRecent[i].ptr == ptr) hit = true;
		g_dissRecent[w++] = g_dissRecent[i];
	}
	g_dissRecentN = w;
	return hit;
}

bool DissTargetBusy(void* ptr) {
	for (int i = 0; i < g_dissActiveN; ++i)
		if (g_dissActive[i].target == ptr) return true;
	return DissRecentHit(ptr);
}

static const void* DissGlowModel() {
	if (g_dissGlow) return g_dissGlow;
	const DWORD now = GetTickCount();
	if (g_dissGlowRetryAt && (LONG)(now - g_dissGlowRetryAt) < 0) return nullptr;
	g_dissGlowRetryAt = now + 2000u;
	if (!g_dissFindModel || !g_dissModelInfo) return nullptr;
	// Prefer retail L4D2 sprites that exist in pak01 (not HL2-only blueglow1).
	static const char* kPaths[] = {
		"sprites/glow01.vmt",
		"sprites/light_glow01.vmt",
		"sprites/glow.vmt",
		"sprites/laserbeam.vmt",
	};
	for (int i = 0; i < 4; ++i) {
		const void* model = g_dissFindModel(g_dissModelInfo, kPaths[i]);
		if (model) {
			g_dissGlow = model;
			Log("dissolve: glow model=%s", kPaths[i]);
			break;
		}
	}
	if (!g_dissGlow) DissLog("glow sprite model missing");
	return g_dissGlow;
}

static int DissFindIndex(void* fx) {
	if (!fx || !g_entlist) return 0;
	int hi = EntHighestIndex();
	if (hi > 2048) hi = 2048;
	int lo = hi > 96 ? hi - 96 : 1;
	if (lo < 1) lo = 1;
	for (int i = hi; i >= lo; --i) {
		if (EntGet(i) == fx) return i;
	}
	return 0;
}

static void DissWriteFloat(void* fx, int off, float v) {
	float* p = (float*)((uint8_t*)fx + off);
	if (PtrCommitted(p)) *p = v;
}

static void DissHideTarget(const DissActive* slot);
static void DissHideNearOrigin(const float* origin, void* except);
static void DissArmRagPulse(const float* origin);
static void DissPumpRagPulse(DWORD now);

bool DissApply(void* target, int targetIndex, bool trustExactId,
	int playerUserId, unsigned int playerSpawnEpoch) {
	if (!ClientUxDissolveResolve() || !target || !EntReadable(target)) {
		DissLog("apply reject: resolve/target");
		return false;
	}
	const char* tcn = EntNetClassName(targetIndex);
	const bool ragdoll = ClientUxIsClientRagdollClass(tcn);
	const bool common = IsCommonInfectedClass(tcn) && !IsWitchClass(tcn);
	// Client lifeState/hp on Infected is unreliable (often still "alive" after death).
	// Do NOT gate dissolve on DissLooksAlive — that path was already proven dead.
	// Use the event identity and death position for commons.
	// Some servers expose no separate SI ragdoll, so the effect may target the
	// dead player pawn. Its userid + spawn epoch, not pointer equality, guards reuse.
	const bool playerPawn = ClientUxIsPlayerSlot(targetIndex) || ClientUxIsPlayerPawnClass(tcn);
	if (playerPawn) {
		if (DissTeam(target) != 3 || !DissPlayerLifeCurrent(playerUserId, playerSpawnEpoch)) {
			DissLog("apply reject: player");
			return false;
		}
	}
	if (DissIsFx(target) || DissTargetBusy(target)) {
		DissLog("apply reject: busy");
		return false;
	}
	const void* glow = DissGlowModel();
	void* storage = g_dissAlloc(kDissBytes);
	if (!storage) {
		DissLog("apply reject: alloc");
		return false;
	}
	void* fx = g_dissCtor(storage);
	if (!DissIsFx(fx)) {
		DissLog("constructor did not publish the dissolve vtable");
		return false;
	}
	void** vt = *(void***)fx;
	auto init = (bool (__thiscall*)(void*, const char*, int))vt[0x170 / 4];
	if (!IsExec((void*)init) || !init(fx, nullptr, 0)) {
		DissDeleteFx(fx);
		DissLog("model-less init failed");
		return false;
	}
	// Must SetParent to the corpse: sparks are emitted from parent hitboxes.
	// Skipping parent (previous light path) made Witch/CI dissolve invisible.
	if (glow && g_dissSetModel) g_dissSetModel(fx, glow);
	// Never AddFlags on player pawns — FL_DISSOLVING can stick across SI respawn.
	if (g_dissAddFlags
		&& !ClientUxIsPlayerSlot(targetIndex)
		&& !ClientUxIsPlayerPawnClass(tcn))
		g_dissAddFlags(target, 0x10000000);
	g_dissSetParent(fx, target, 0);
	void* net = (uint8_t*)fx + 8;
	if (!EntReadable(net)) {
		DissDeleteFx(fx);
		DissLog("apply reject: net");
		return false;
	}
	void** nvt = *(void***)net;
	auto onData = (void (__thiscall*)(void*, int))nvt[4];
	if (!IsExec((void*)onData)) {
		DissDeleteFx(fx);
		DissLog("apply reject: ondata");
		return false;
	}
	onData(net, 0);
	void** tvt = *(void***)target;
	auto getOrg = (const float* (__thiscall*)(void*))tvt[0x2C / 4];
	if (IsExec((void*)getOrg)) {
		const float* org = getOrg(target);
		if (org && PtrCommitted(org)) g_dissSetOrigin(fx, org);
	} else {
		float orgBuf[3];
		if (DissReadOrigin(target, orgBuf)) g_dissSetOrigin(fx, orgBuf);
	}
	const float nowT = EngClientCurTime();
	int ms = g_optClientDissolveMs;
	if (ms < kDissMsMin) ms = kDissMsMin;
	if (ms > kDissMsMax) ms = kDissMsMax;
	// Respect menu type + duration for everyone. Hitch control is defer/rate-limit only.
	const float scale = (float)ms / 550.f;
	DissWriteFloat(fx, kDissStart, nowT);
	DissWriteFloat(fx, kDissFadeInStart, 0.f);
	DissWriteFloat(fx, kDissFadeInLen, 0.45f * scale);
	DissWriteFloat(fx, kDissFadeModelStart, 0.02f * scale);
	DissWriteFloat(fx, kDissFadeModelLen, 0.28f * scale);
	DissWriteFloat(fx, kDissFadeOutStart, 0.02f * scale);
	DissWriteFloat(fx, kDissFadeOutLen, 0.35f * scale);
	DissWriteFloat(fx, kDissNextSpark, nowT + 0.06f);
	int* kind = (int*)((uint8_t*)fx + kDissType);
	int dtype = g_optClientDissolveType;
	if (dtype < 0) dtype = 0;
	if (dtype > 3) dtype = 3;
	if (PtrCommitted(kind)) *kind = dtype;
	uint8_t* flag = (uint8_t*)fx + 0x678;
	if (PtrCommitted(flag)) *flag = 0;
	if (playerPawn && !DissPlayerLifeCurrent(playerUserId, playerSpawnEpoch)) {
		DissDeleteFx(fx);
		return false;
	}
	if (g_dissSetEffect) g_dissSetEffect(target, fx);
	// Do not Think here — death-frame Think+DrawModel on SI hitboxes hitch hard.
	if (g_dissActiveN >= kDissActiveMax) {
		DissDeleteFx(fx);
		DissLog("apply reject: full");
		return false;
	}
	DissActive* slot = &g_dissActive[g_dissActiveN++];
	*slot = {};
	slot->fx = fx;
	// Skip DissFindIndex (up to 96 EntGet) on the hot apply path.
	slot->fxIndex = 0;
	slot->target = target;
	slot->targetIndex = targetIndex;
	slot->playerUserId = playerPawn ? playerUserId : 0;
	slot->playerSpawnEpoch = playerPawn ? playerSpawnEpoch : 0;
	slot->commonTarget = common;
	slot->ragdollTarget = ragdoll;
	slot->expireAt = GetTickCount() + (DWORD)ms;
	if (g_offRenderMode >= 0 && g_offRenderMode <= 0x4000) {
		uint8_t* mode = (uint8_t*)target + g_offRenderMode;
		if (PtrCommitted(mode)) {
			slot->oldMode = *mode;
			slot->haveRender = true;
		}
	}
	if (g_offClrRender >= 0 && g_offClrRender <= 0x4000) {
		uint32_t* clr = (uint32_t*)((uint8_t*)target + g_offClrRender);
		if (PtrCommitted(clr)) slot->oldClr = *clr;
	}
	if (g_offEffects >= 0 && g_offEffects <= 0x4000) {
		int* fxFlags = (int*)((uint8_t*)target + g_offEffects);
		if (PtrCommitted(fxFlags)) slot->oldEffects = *fxFlags;
	}
	DissRemember(slot->playerUserId, target);
	// Commons: never NODRAW (wrong near-matches → invisible living CI).
	// Player slots: never NODRAW (same hard rule as NoCorpse — see DissHideTarget).
	// Witch / high-index ragdolls may still be hidden.
	if (!common)
		DissHideTarget(slot);
	if (g_dissApplyLogLeft > 0) {
		--g_dissApplyLogLeft;
		Log("dissolve: apply ok idx=%d exact=%d glow=%d", targetIndex, trustExactId ? 1 : 0, glow ? 1 : 0);
	}
	return true;
}

static void DissRestoreTarget(const DissActive* slot) {
	if (!slot || !slot->haveRender || !slot->target) return;
	// Render snapshots belong to one player life. Never copy a dead-life snapshot
	// onto the same pawn after a player_spawn event.
	if (slot->playerUserId > 0
		&& (!DissPlayerLifeCurrent(slot->playerUserId, slot->playerSpawnEpoch)
			|| EngPlayerForUserID(slot->playerUserId) != slot->targetIndex)) return;
	if (slot->targetIndex <= 0 || EntGet(slot->targetIndex) != slot->target) return;
	// Pointer equality alone does not identify a player life; the epoch guard above
	// prevents a death snapshot from being copied onto a respawned pawn.
	if (g_offRenderMode >= 0 && g_offRenderMode <= 0x4000) {
		uint8_t* mode = (uint8_t*)slot->target + g_offRenderMode;
		if (PtrCommitted(mode)) *mode = slot->oldMode;
	}
	if (g_offClrRender >= 0 && g_offClrRender <= 0x4000) {
		uint32_t* clr = (uint32_t*)((uint8_t*)slot->target + g_offClrRender);
		if (PtrCommitted(clr)) *clr = slot->oldClr;
	}
	if (g_offEffects >= 0 && g_offEffects <= 0x4000) {
		int* fxFlags = (int*)((uint8_t*)slot->target + g_offEffects);
		if (PtrCommitted(fxFlags)) *fxFlags = slot->oldEffects;
	}
}

static void DissHideTarget(const DissActive* slot) {
	if (!slot || !slot->target || slot->targetIndex <= 0) return;
	if (EntGet(slot->targetIndex) != slot->target) return;
	// Hard rule (same as ClientUxHideEntHard / NoCorpse): NEVER NODRAW slots 1–64
	// or TerrorPlayer pawns. Dead SI still occupy a player slot; hiding that pawn
	// made fast-respawn living SI invisible. DissLooksAlive cannot tell a corpse
	// from a recycled living pawn on the same pointer — do not rely on it here.
	if (ClientUxIsPlayerSlot(slot->targetIndex)) return;
	{
		const char* hn = EntNetClassName(slot->targetIndex);
		if (ClientUxIsPlayerPawnClass(hn)) return;
		// Hard rule: never NODRAW commons — wrong matches were turning living CI invisible.
		if (IsCommonInfectedClass(hn) && !IsWitchClass(hn))
			return;
	}
	if (g_offEffects >= 0 && g_offEffects <= 0x4000) {
		int* fxFlags = (int*)((uint8_t*)slot->target + g_offEffects);
		if (PtrCommitted(fxFlags)) *fxFlags |= kEfNoDraw;
	}
	if (g_offRenderMode >= 0 && g_offRenderMode <= 0x4000) {
		uint8_t* mode = (uint8_t*)slot->target + g_offRenderMode;
		if (PtrCommitted(mode)) *mode = (uint8_t)kRenderNone;
	}
}

static bool DissNear(const float* a, const float* b) {
	const float dx = a[0] - b[0];
	const float dy = a[1] - b[1];
	const float dz = a[2] - b[2];
	return dx * dx + dy * dy + dz * dz <= 384.f * 384.f;
}

// Hide at most ONE leftover client ragdoll near the dissolve target.
// Never hide Infected class entities here — wrong lifeState would make living commons vanish.
static bool DissHideOneRagdollNear(const float* origin, void* except, float maxDist) {
	if (!origin || !g_entlist || maxDist <= 0.f) return false;
	const float maxD2 = maxDist * maxDist;
	int hi = EntHighestIndex();
	if (hi > 2048) hi = 2048;
	int lo = hi > 64 ? hi - 64 : 1;
	if (lo < 1) lo = 1;
	int bestIdx = -1;
	void* bestE = nullptr;
	float bestD = maxD2;
	for (int i = hi; i >= lo; --i) {
		if (ClientUxIsPlayerSlot(i)) continue;
		void* e = EntGet(i);
		if (!e || e == except || !EntReadable(e) || DissIsFx(e)) continue;
		const char* cn = EntNetClassName(i);
		if (!ClientUxIsClientRagdollClass(cn)) continue;
		if (IsCommonInfectedClass(cn) || IsWitchClass(cn)) continue;
		float o[3];
		if (!DissReadOrigin(e, o)) continue;
		const float dx = origin[0] - o[0];
		const float dy = origin[1] - o[1];
		const float dz = origin[2] - o[2];
		const float d = dx * dx + dy * dy + dz * dz;
		if (d > bestD) continue;
		bestD = d;
		bestIdx = i;
		bestE = e;
	}
	if (!bestE || bestIdx <= 0) return false;
	if (g_offEffects >= 0 && g_offEffects <= 0x4000) {
		int* fxFlags = (int*)((uint8_t*)bestE + g_offEffects);
		if (PtrCommitted(fxFlags)) *fxFlags |= kEfNoDraw;
	}
	if (g_offRenderMode >= 0 && g_offRenderMode <= 0x4000) {
		uint8_t* mode = (uint8_t*)bestE + g_offRenderMode;
		if (PtrCommitted(mode)) *mode = (uint8_t)kRenderNone;
	}
	return true;
}

static void DissHideNearOrigin(const float* origin, void* except) {
	DissHideOneRagdollNear(origin, except, 128.f);
}

static void DissArmRagPulse(const float* origin) {
	if (!origin) return;
	g_dissPulseOrg[0] = origin[0];
	g_dissPulseOrg[1] = origin[1];
	g_dissPulseOrg[2] = origin[2];
	const DWORD now = GetTickCount();
	g_dissPulseUntil = now + 450;
	g_dissPulseNextAt = now + 50;
	g_dissPulseLeft = 5;
}

static void DissPumpRagPulse(DWORD now) {
	if (g_dissPulseLeft <= 0) return;
	if ((LONG)(now - g_dissPulseUntil) >= 0) {
		g_dissPulseLeft = 0;
		return;
	}
	if ((LONG)(now - g_dissPulseNextAt) < 0) return;
	g_dissPulseNextAt = now + 80;
	--g_dissPulseLeft;
	// One hide attempt per pulse tick; stop early once a ragdoll was found.
	if (DissHideOneRagdollNear(g_dissPulseOrg, nullptr, 160.f))
		g_dissPulseLeft = 0;
}

int DissEffectsActiveCount() { return g_dissActiveN; }

int DissEffectsCommonCount() {
	int n = 0;
	for (int a = 0; a < g_dissActiveN; ++a)
		if (g_dissActive[a].commonTarget) ++n;
	return n;
}

bool DissEffectsHoldRagdoll() {
	for (int i = 0; i < g_dissActiveN; ++i)
		if (g_dissActive[i].ragdollTarget) return true;
	return false;
}

bool DissEffectsHoldPlayer(int userid) {
	for (int i = 0; i < g_dissActiveN; ++i)
		if (g_dissActive[i].playerUserId == userid) return true;
	for (int i = 0; i < g_dissRecentN; ++i)
		if (g_dissRecent[i].playerUserId == userid) return true;
	return false;
}

void DissEffectsPump(DWORD now) {
	int w = 0;
	for (int i = 0; i < g_dissActiveN; ++i) {
		DissActive slot = g_dissActive[i];
		if (slot.playerUserId > 0
			&& (!DissPlayerLifeCurrent(slot.playerUserId, slot.playerSpawnEpoch)
				|| EngPlayerForUserID(slot.playerUserId) != slot.targetIndex)) {
			// A respawn reused this player pawn. Remove the old effect without
			// restoring render values captured from its previous life.
			DissDeleteFx(slot.fx);
			continue;
		}
		const bool alive = DissIsFx(slot.fx)
			&& (slot.fxIndex <= 0 || EntGet(slot.fxIndex) == slot.fx);
		const bool sameTarget = slot.target && slot.targetIndex > 0
			&& EntGet(slot.targetIndex) == slot.target;
		const bool playerPawn = sameTarget
			&& (slot.playerUserId > 0 || ClientUxIsPlayerSlot(slot.targetIndex));
		if (!alive) {
			if (playerPawn)
				DissRestoreTarget(&slot);
			else
				DissHideTarget(&slot);
			continue;
		}
		if ((LONG)(now - slot.expireAt) >= 0) {
			if (playerPawn)
				DissRestoreTarget(&slot);
			else
				DissHideTarget(&slot);
			DissDeleteFx(slot.fx);
			continue;
		}
		// No manual Think — engine ClientThink is enough; calling it from Paint hitch.
		g_dissActive[w++] = slot;
	}
	g_dissActiveN = w;
}

void DissEffectsDrop() {
	g_dissActiveN = 0;
	g_dissRecentN = 0;
	g_dissGlow = nullptr;
	g_dissGlowRetryAt = 0;
	g_dissBackendRetryAt = 0;
	g_dissApplyLogLeft = 3;
	g_dissLogLeft = 6;
	g_dissPulseLeft = 0;
	g_dissPulseUntil = 0;
	if (g_dissBackend < 0) g_dissBackend = 0;
}

void DissEffectsShutdown(bool restoreTargets) {
	const bool live = g_engine && EngInGame() && g_entlist;
	for (int i = 0; i < g_dissActiveN; ++i) {
		if (!live) continue;
		// Player targets are never hidden; their render snapshot is life-epoch guarded.
		if (restoreTargets || ClientUxIsPlayerSlot(g_dissActive[i].targetIndex)
			|| g_dissActive[i].playerUserId > 0)
			DissRestoreTarget(&g_dissActive[i]);
		else
			DissHideTarget(&g_dissActive[i]);
		DissDeleteFx(g_dissActive[i].fx);
	}
	DissEffectsDrop();
}
