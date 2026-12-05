#include "clientux/system/skeeto_catalog_precache.h"
#include "clientux/system/skeeto_catalog_precache_externs.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "settings/skeeto_hit_feedback_settings.h"
#include "platform/skeeto_style.h"
#include "platform/skeeto_workshop.h"
#include "platform/skeeto_background.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "bus/helpers/skeeto_memread.h"
#include <cstring>

static constexpr int kPtWarmCap = 256;

static int ListenReadAirAccel() {
	void* var = CvarFind("sv_airaccelerate");
	if (!var) return -1;
	int n = 0;
	float f = 0.f;
	if (!CvarReadPair(var, &n, &f)) return -1;
	if (f > 0.5f && f < 100000.f) return (int)(f + 0.5f);
	if (n > 0 && n < 100000) return n;
	return -1;
}

const char* NormSoundSample(const char* relativePath) {
	if (!relativePath || !relativePath[0]) return "";
	if (!_strnicmp(relativePath, "sound/", 6))
		return relativePath + 6;
	return relativePath;
}


void PtWarmEnqueue(const char* name, bool /*worldSpace*/) {
	if (!name || !name[0] || g_ptWarmCount >= kPtWarmCap) return;
	for (int i = 0; i < g_ptWarmCount; ++i) {
		if (!_stricmp(g_ptWarmName[i], name))
			return;
	}
	strncpy(g_ptWarmName[g_ptWarmCount], name, sizeof(g_ptWarmName[0]) - 1);
	g_ptWarmName[g_ptWarmCount][sizeof(g_ptWarmName[0]) - 1] = 0;
	++g_ptWarmCount;
}

static void PtWarmEnqueueFx(const DlcFx* fx) {
	if (!fx || !fx->used) return;
	if (fx->particle[0])
		PtWarmEnqueue(fx->particle, fx->worldSpace);
	for (int i = 0; i < fx->particleExtraCount; ++i) {
		if (fx->particleExtra[i][0])
			PtWarmEnqueue(fx->particleExtra[i], fx->worldSpace);
	}
}

static void PtWarmEnqueueStyle(const DlcStyle* st) {
	if (!st) return;
	PtWarmEnqueueFx(&st->hit);
	if (g_optHitHead) PtWarmEnqueueFx(&st->hitHead);
	PtWarmEnqueueFx(&st->kill);
	PtWarmEnqueueFx(&st->headshot);
	PtWarmEnqueueFx(&st->melee);
	PtWarmEnqueueFx(&st->grenade);
	for (int i = 1; i <= 11; ++i) {
		if (st->streakSlot[i])
			PtWarmEnqueueFx(&st->streak[i]);
	}
	for (int i = 0; i < st->namedCount; ++i)
		PtWarmEnqueueFx(&st->named[i].fx);
}

void PtWarmBuildSelected() {
	g_ptWarmCount = 0;
	static const char* kChannels[] = { "ci", "si", "ff", "fx" };
	for (int i = 0; i < 4; ++i) {
		const char* id = DlcGetSelected(kChannels[i]);
		if (id && id[0] && _stricmp(id, "off"))
			PtWarmEnqueueStyle(DlcFindStyle(id));
	}

	// These are the built-in fallbacks used by FireFX when the selected fx style
	// does not override a named event. Only the enabled feature can emit them.
	if (g_optKillFx) {
		static const char* kKillFx[] = {
			"skeet", "melee_skeet", "headshot_skeet",
			"crown", "perfect_crown", "melee_crown",
			"crit_text", "level", "tongue_cut",
			nullptr
		};
		for (int i = 0; kKillFx[i]; ++i)
			PtWarmEnqueue(kKillFx[i], true);
	}
}

// Current selections > PrecacheParticleSystem. Call only on the game thread.
// Preloading every discovered DIY style on every chapter was unnecessary map-edge
// resource work and could populate the engine with assets the user never selected.
void PrecacheSelectedParticles(const char* reason) {
	if (!g_precache || !IsExec((void*)g_precache)) {
		Log("particle precache skip: PrecacheParticleSystem unavailable");
		return;
	}

	PtWarmBuildSelected();

	int done = 0;
	int known = 0;
	for (int i = 0; i < g_ptWarmCount; ++i) {
		const char* name = g_ptWarmName[i];
		if (!name[0]) continue;
		// FindParticleSystem != usable this map. Necola still calls
		// PrecacheParticleSystemOffset after a successful find; skipping it
		// made combat Dispatch a no-op (queued=N precached=0 already-in-mgr=N).
		if (g_findParticle && g_particleMgr && IsExec((void*)g_findParticle)
			&& g_findParticle(g_particleMgr, name))
			++known;
		g_precache(name);
		++done;
	}
	Log("particle precache (selected): reason=%s queued=%d precached=%d already-in-mgr=%d styles=%d",
		reason ? reason : "?", g_ptWarmCount, done, known, DlcGetCatalog()->count);
}

// Shared with the main-menu Addons indicator. Game/Paint thread only; callers
// own their cadence. Signature binding is process/module-once, then three small
// guarded reads with no page queries, enumeration, allocation or engine calls.
// Retail gameui.dll SHA256 321ec9b5... / timestamp 6A440E8A / x86:
// BasePanel queues update_addon_paths/mission_reload before setting +0x2D0.
// It may defer that work while connected; never force addon remounts in a map.
int NativeAddonsLoadState() {
	static HMODULE checked = nullptr;
	static void** baseSlot = nullptr;
	static uintptr_t moduleEnd = 0;
	const HMODULE module = GetModuleHandleA("gameui.dll");
	if (!module) return -1;
	__try {
		if (module != checked) {
			checked = module;
			baseSlot = nullptr;
			auto dos = (PIMAGE_DOS_HEADER)module;
			auto nt = (PIMAGE_NT_HEADERS)((unsigned char*)module + dos->e_lfanew);
			if (nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386) return -1;
			moduleEnd = (uintptr_t)module + nt->OptionalHeader.SizeOfImage;
			uintptr_t hits[2]{};
			const char* pattern = "E8 ? ? ? ? 80 B8 D0 02 00 00 00 8B 8E F0 02 00 00 8B 11 8B 92 84 00 00 00 0F 94 C0 0F B6 C0 50 FF D2";
			if (CountPat("gameui.dll", pattern, hits, 2) != 1) {
				Log("addon completion state unavailable: unsupported GameUI signature");
				return -1;
			}
			int relative = 0;
			memcpy(&relative, (void*)(hits[0] + 1), 4);
			const uintptr_t getter = hits[0] + 5 + relative;
			if (!BackgroundPtrInModule((void*)getter, module)
				|| !BackgroundPtrInModule((void*)(getter + 5), module) || !IsExec((void*)getter)
				|| *(unsigned char*)getter != 0xA1 || *(unsigned char*)(getter + 5) != 0xC3) return -1;
			uintptr_t slot = 0;
			memcpy(&slot, (void*)(getter + 1), 4);
			if (!BackgroundPtrInModule((void*)slot, module)
				|| !BackgroundPtrInModule((void*)(slot + 3), module)) return -1;
			baseSlot = (void**)slot;
		}
		void* base = nullptr;
		void* vtable = nullptr;
		unsigned char complete = 0;
		if (!baseSlot || !skmem::Copy(&base, baseSlot, sizeof(base)) || !base) return -1;
		if (!skmem::Copy(&vtable, base, sizeof(vtable))
			|| (uintptr_t)vtable < (uintptr_t)module || (uintptr_t)vtable >= moduleEnd) return -1;
		if (!skmem::Copy(&complete, (const unsigned char*)base + 0x2D0, sizeof(complete)) || complete > 1) return -1;
		return complete ? 0 : 1;
	} __except (skmem::FaultFilter(GetExceptionCode(), GetExceptionInformation())) {
		skmem::NoteFault((uintptr_t)_ReturnAddress());
		baseSlot = nullptr;
		return -1;
	}
}

bool g_feedbackCatalogRecoveryDone = false;
bool g_feedbackCatalogRecoveryRunning = false;
DWORD g_feedbackCatalogReadAt = 0;
int g_feedbackCatalogMountState = -1;

void FeedbackCatalogPump() {
	const bool menu = g_engine && !g_paintConnected.load(std::memory_order_relaxed)
		&& !g_paintInGame.load(std::memory_order_relaxed) && !g_paintLoading.load(std::memory_order_relaxed);
	const bool ingameReady = g_paintInGame.load(std::memory_order_relaxed)
		&& !g_paintLoading.load(std::memory_order_relaxed)
		&& !g_mapEnterGameThreadResetPending.load(std::memory_order_acquire);

	if (!SkeetoFeaturesOn()) {
		if (g_feedbackCatalogRecoveryRunning) DlcCatalogRecoveryCancel();
		g_feedbackCatalogRecoveryRunning = false;
		g_feedbackCatalogRecoveryDone = false;
		g_feedbackCatalogReadAt = 0;
		g_feedbackCatalogMountState = -1;
		// Features off: menu may still list loose or already-mounted styles.
		if (menu && (!DlcEngineGlobTried() || DlcGetCatalog()->count <= 0 || DlcStyleLimitPending())) {
			if (DlcEnsureCatalog(g_gameL4d2Dir, true))
				Log("catalog ready (Paint) styles=%d GAME=%d ms=%d", DlcGetCatalog()->count,
					DlcLastEngineJsonCount(), DlcLastReloadMs());
		} else if (!DlcEngineGlobTried() || DlcGetCatalog()->count <= 0) {
			DlcEnsureCatalog(g_gameL4d2Dir, false);
		}
		return;
	}

	DlcEnsureCatalog(g_gameL4d2Dir, false);
	if (g_paintLoading.load(std::memory_order_relaxed)
		|| g_mapEnterGameThreadResetPending.load(std::memory_order_acquire)
		|| (!menu && !ingameReady)
		|| (!menu && DlcStyleLimitPending())) {
		if (g_feedbackCatalogRecoveryRunning) DlcCatalogRecoveryCancel();
		g_feedbackCatalogRecoveryRunning = false;
		g_feedbackCatalogReadAt = 0;
		g_feedbackCatalogMountState = -1;
		return;
	}

	const DWORD now = GetTickCount();
	const bool sample = !g_feedbackCatalogReadAt || (LONG)(now - g_feedbackCatalogReadAt) >= 0;
	if (sample) {
		g_feedbackCatalogReadAt = now + 500u;
		DlcNoteGameSearchPath();
		if (g_optFeedbackWorkshopRecovery) {
			const int previous = g_feedbackCatalogMountState;
			g_feedbackCatalogMountState = NativeAddonsLoadState();
			// Extra workshop pass only. Local addons do not wait on IconAddons.
			// Completion queues update_addon_paths; wait one spaced sample so
			// this Paint cannot enumerate the pre-command search path.
			if (previous != 0 && g_feedbackCatalogMountState == 0) {
				if (g_feedbackCatalogRecoveryRunning) {
					DlcCatalogRecoveryCancel();
					g_feedbackCatalogRecoveryRunning = false;
				}
				DlcAllowEngineGlobAgain();
				return;
			}
		}
	}

	if (menu && !g_feedbackCatalogRecoveryRunning
		&& (!DlcEngineGlobTried() || DlcStyleLimitPending())) {
		if (DlcEnsureCatalog(g_gameL4d2Dir, true))
			Log("catalog ready (Paint) styles=%d GAME=%d ms=%d", DlcGetCatalog()->count,
				DlcLastEngineJsonCount(), DlcLastReloadMs());
	}

	const bool need = !DlcEngineGlobTried() || (menu && DlcStyleLimitPending());
	if (!need && !g_feedbackCatalogRecoveryRunning) {
		if (sample && DlcSelectedStyleMissing())
			DlcOpenSelectedStyleFiles();
		g_feedbackCatalogRecoveryDone = true;
		return;
	}

	if (!g_feedbackCatalogRecoveryRunning) {
		if (!sample) return;
		if (!DlcEngineCatalogReady()) return;
		if (!DlcCatalogRecoveryBegin()) {
			const int opened = DlcOpenSelectedStyleFiles();
			if (opened > 0 || DlcEngineGlobTried())
				g_feedbackCatalogRecoveryDone = true;
			if (opened > 0 && g_paintInGame.load(std::memory_order_relaxed))
				PrecacheSelectedParticles("catalog-game-open");
			Log("catalog GAME enumeration unavailable; open=%d styles=%d; selections retained",
				opened, DlcGetCatalog()->count);
			return;
		}
		g_feedbackCatalogRecoveryDone = false;
		g_feedbackCatalogRecoveryRunning = true;
		// Separate first enumeration and first JSON read into different Paints.
		return;
	}
	const int result = DlcCatalogRecoveryPump();
	if (result != 0) {
		g_feedbackCatalogRecoveryRunning = false;
		const int opened = (result == 1) ? DlcOpenSelectedStyleFiles() : 0;
		if (result == 1 && DlcGetCatalog()->count <= 0 && !DlcEngineGlobTried()) {
			g_feedbackCatalogReadAt = GetTickCount() + 500u;
			Log("catalog GAME recovery empty; retry after addon paths settle");
		} else {
			g_feedbackCatalogRecoveryDone = true;
			if (result == 1 && g_paintInGame.load(std::memory_order_relaxed)
				&& (DlcLastEngineJsonCount() > 0 || opened > 0))
				PrecacheSelectedParticles("catalog-game-recovery");
			Log("catalog GAME recovery result=%d styles=%d GAME=%d open=%d cpuMs=%d; selections retained",
				result, DlcGetCatalog()->count, DlcLastEngineJsonCount(), opened, DlcLastReloadMs());
		}
	}
}

