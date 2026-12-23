#include "clientux/combat/skeeto_particle_manifest.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "clientux/combat/skeeto_hit_feedback_externs.h"
#include "platform/skeeto_game_files.h"
#include "shared/skeeto_runtime.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

using ParticleManifestFn = void(__cdecl*)(void*);
using ParticleManifestFileFn = void(__cdecl*)(void*, const char*);

// Optional extension of the engine particle manifest. The detour is
// deliberately absent unless it was enabled before process startup.
static ParticleManifestFn g_origSkeetoParticleManifest = nullptr;
static ParticleManifestFileFn g_loadSkeetoParticleManifestFile = nullptr;
static uint8_t* g_skeetoParticleManifestTarget = nullptr;
static uint8_t* g_skeetoParticleManifestTrampoline = nullptr;
static uint8_t* g_skeetoParticleManifestChainTarget = nullptr;
static uint8_t g_skeetoParticleManifestOriginal[6]{};
static bool g_skeetoParticleManifestHookInstalled = false;
static bool g_skeetoParticleManifestInstallRefused = false;
static bool g_skeetoParticleManifestBootEnabled = false;
static bool g_skeetoParticleManifestInjected = false;
// -1: no valid command-line override; 0/1: force this process only.
// The saved menu setting remains independent and is never rewritten here.
static int g_skeetoParticlePlatformCmdOverride = -1;

bool SkeetoParticlePlatformEffectiveEnabled() {
	return g_skeetoParticlePlatformCmdOverride >= 0
		? g_skeetoParticlePlatformCmdOverride != 0
		: g_optSkeetoParticlePlatform;
}

void ParticleManifestSetLaunchOverride(int overrideValue) {
	g_skeetoParticlePlatformCmdOverride = overrideValue;
}

int SkeetoParticlePlatformCmdOverride() { return g_skeetoParticlePlatformCmdOverride; }

bool ParticleManifestHookPending() {
	return SkeetoParticlePlatformEffectiveEnabled()
		&& !g_skeetoParticleManifestHookInstalled
		&& !g_skeetoParticleManifestInstallRefused;
}

// Skeeto particle manifest extension. Let the engine build its normal manifest
// first, then ask its own internal parser to append one Skeeto-owned manifest to
// that same list. It never replaces particles/particles_manifest.txt and never
// enumerates arbitrary PCFs. On the Necola track we chain its already-installed
// detour, so both platforms load the same Skeeto manifest without two hooks
// competing for the original client function.
static constexpr int kSkeetoParticleManifestPatchBytes = 6; // whole x86 instructions
static constexpr const char* kSkeetoParticleManifestGlob = "particles/skeeto_*.txt";

static bool SkeetoParticleManifestWrite(uint8_t* dst, const uint8_t* src, int n) {
	if (!dst || !src || n <= 0 || n > kSkeetoParticleManifestPatchBytes || !PtrCommitted(dst))
		return false;
	DWORD old = 0, tmp = 0;
	if (!VirtualProtect(dst, (SIZE_T)n, PAGE_EXECUTE_READWRITE, &old)) return false;
	memcpy(dst, src, (size_t)n);
	FlushInstructionCache(GetCurrentProcess(), dst, (SIZE_T)n);
	VirtualProtect(dst, (SIZE_T)n, old, &tmp);
	return true;
}

static bool SkeetoParticleManifestBuildTrampoline() {
	if (g_skeetoParticleManifestTrampoline) return true;
	if (!g_skeetoParticleManifestTarget) return false;
	uint8_t* tramp = (uint8_t*)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE,
		PAGE_EXECUTE_READWRITE);
	if (!tramp) return false;
	if (g_skeetoParticleManifestChainTarget) {
		// Necola's original entry has already become "jmp NecolaDetour". Rebuild
		// that one jump for the trampoline. Calling this trampoline therefore
		// executes Necola in full and returns to our detour, without decoding or
		// patching any instruction in Necola itself.
		const intptr_t chainRel = (intptr_t)g_skeetoParticleManifestChainTarget
			- (intptr_t)(tramp + 5);
		const int32_t chainRel32 = (int32_t)chainRel;
		if ((intptr_t)chainRel32 != chainRel) {
			VirtualFree(tramp, 0, MEM_RELEASE);
			return false;
		}
		tramp[0] = 0xE9;
		memcpy(tramp + 1, &chainRel32, sizeof(chainRel32));
		FlushInstructionCache(GetCurrentProcess(), tramp, 5);
		g_skeetoParticleManifestTrampoline = tramp;
		g_origSkeetoParticleManifest = (ParticleManifestFn)tramp;
		return true;
	}
	memcpy(tramp, g_skeetoParticleManifestOriginal, kSkeetoParticleManifestPatchBytes);
	tramp[kSkeetoParticleManifestPatchBytes] = 0xE9;
	// Resume after the six complete instructions bytes copied above. Jumping to
	// the patched entry would re-enter our detour and recurse until stack overflow.
	const intptr_t rel = (intptr_t)(g_skeetoParticleManifestTarget
		+ kSkeetoParticleManifestPatchBytes)
		- (intptr_t)(tramp + kSkeetoParticleManifestPatchBytes + 5);
	const int32_t rel32 = (int32_t)rel;
	if ((intptr_t)rel32 != rel) {
		VirtualFree(tramp, 0, MEM_RELEASE);
		return false;
	}
	memcpy(tramp + kSkeetoParticleManifestPatchBytes + 1, &rel32, sizeof(rel32));
	FlushInstructionCache(GetCurrentProcess(), tramp, kSkeetoParticleManifestPatchBytes + 5);
	g_skeetoParticleManifestTrampoline = tramp;
	g_origSkeetoParticleManifest = (ParticleManifestFn)tramp;
	return true;
}

static void __cdecl Hooked_SkeetoParticleManifest(void* list) {
	ParticleManifestFn original = g_origSkeetoParticleManifest;
	if (original) original(list);

	// This flag is latched only while the process boots. Toggling the menu later
	// changes the next launch, because Source has no safe unregister operation
	// for already parsed PCF libraries.
	if (!g_skeetoParticleManifestBootEnabled || !list || !g_loadSkeetoParticleManifestFile)
		return;
	// This is the exact client-side parser call Necola uses after GetParticleManifest.
	// It executes on the engine's manifest-building thread, not on Paint/worker.
	struct AppendCtx {
		void* list;
		ParticleManifestFileFn parser;
		int appended;
	};
	AppendCtx ctx{ list, g_loadSkeetoParticleManifestFile, 0 };
	auto appendOne = [](const char* filename, void* opaque) {
		auto* c = (AppendCtx*)opaque;
		if (!c || !c->list || !c->parser || !filename || !filename[0]) return;
		char path[260]{};
		snprintf(path, sizeof(path), "particles/%s", filename);
		c->parser(c->list, path);
		++c->appended;
	};
	const int found = DlcForEachGameGlobLimited(kSkeetoParticleManifestGlob,
		g_skeetoParticleManifestLimit, appendOne, &ctx);
	if (found <= 0) {
		if (!g_skeetoParticleManifestInjected)
			Log("particle platform: no manifest matching %s", kSkeetoParticleManifestGlob);
		g_skeetoParticleManifestInjected = true;
		return;
	}
	Log("particle platform: appended %d manifest(s) matching %s", ctx.appended,
		kSkeetoParticleManifestGlob);
	g_skeetoParticleManifestInjected = true;
}

static bool SkeetoParticleManifestPointerInModule(const void* p, HMODULE module) {
	if (!p || !module) return false;
	auto* dos = (const IMAGE_DOS_HEADER*)module;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
	auto* nt = (const IMAGE_NT_HEADERS*)((const uint8_t*)module + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.SizeOfImage == 0) return false;
	const uintptr_t base = (uintptr_t)module;
	const uintptr_t addr = (uintptr_t)p;
	return addr >= base && addr < base + (uintptr_t)nt->OptionalHeader.SizeOfImage;
}

void InstallSkeetoParticleManifestHook(bool necolaPresent, HMODULE necolaRuntime) {
	if (!SkeetoParticlePlatformEffectiveEnabled() || g_skeetoParticleManifestHookInstalled
		|| g_skeetoParticleManifestInstallRefused) return;
	if (!GetModuleHandleA("client.dll")) return;

	static const char* kManifestPat =
		"55 8B EC 8B 45 08 68 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? 83 C4 08 5D C3";
	// The first five bytes are replaced by Necola's E9 detour. The rest remains
	// original, so this is still a unique, version-specific way to recover the
	// exact client entry without scanning Necola code.
	static const char* kManifestTailPat =
		"?? ?? ?? ?? ?? 08 68 ?? ?? ?? ?? 50 E8 ?? ?? ?? ?? 83 C4 08 5D C3";
	static const char* kManifestFilePat =
		"55 8B EC 83 EC 14 6A 2C E8 ?? ?? ?? ?? 83 C4 04 85 C0 74 14 8B 4D 0C 6A";
	uintptr_t manifestHits[2]{};
	uintptr_t fileHits[2]{};
	const int manifestCount = CountPat("client.dll",
		necolaPresent ? kManifestTailPat : kManifestPat, manifestHits, 2);
	const int fileCount = CountPat("client.dll", kManifestFilePat, fileHits, 2);
	if (manifestCount != 1 || fileCount != 1) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: signature refused manifest=%d parser=%d", manifestCount, fileCount);
		return;
	}
	uint8_t* target = (uint8_t*)manifestHits[0];
	if (!IsExec((void*)fileHits[0])) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: manifest parser is not executable; skip hook");
		return;
	}
	if (!target || !IsExec(target)) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: manifest entry is not executable; skip hook");
		return;
	}

	g_skeetoParticleManifestChainTarget = nullptr;
	if (necolaPresent) {
		// Wait for Necola's own startup worker to finish its supported hook. It is
		// intentionally not patched until that E9 exists.
		if (target[0] != 0xE9) return;
		int32_t existingRel = 0;
		memcpy(&existingRel, target + 1, sizeof(existingRel));
		uint8_t* necolaDetour = target + 5 + existingRel;
		HMODULE necola = necolaRuntime;
		if (!IsExec(necolaDetour) || !SkeetoParticleManifestPointerInModule(necolaDetour, necola)) {
			g_skeetoParticleManifestInstallRefused = true;
			Log("particle platform: existing manifest detour is not Necola; skip chain");
			return;
		}
		g_skeetoParticleManifestChainTarget = necolaDetour;
	} else if (target[0] != 0x55 || target[1] != 0x8B || target[2] != 0xEC
		|| target[3] != 0x8B || target[4] != 0x45 || target[5] != 0x08) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: manifest prologue changed; skip hook");
		return;
	}

	g_skeetoParticleManifestTarget = target;
	memcpy(g_skeetoParticleManifestOriginal, target, kSkeetoParticleManifestPatchBytes);
	if (!SkeetoParticleManifestBuildTrampoline()) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: trampoline allocation/range failed");
		return;
	}
	const intptr_t rel = (intptr_t)&Hooked_SkeetoParticleManifest - (intptr_t)(target + 5);
	const int32_t rel32 = (int32_t)rel;
	if ((intptr_t)rel32 != rel) {
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: detour target out of range");
		return;
	}
	uint8_t patch[kSkeetoParticleManifestPatchBytes] = { 0xE9, 0, 0, 0, 0, 0x90 };
	memcpy(patch + 1, &rel32, sizeof(rel32));
	// The target may run as soon as the jump becomes visible.  Publish all state
	// it needs first, so that first invocation cannot fall through without
	// appending the Skeeto manifest.
	g_loadSkeetoParticleManifestFile = (ParticleManifestFileFn)fileHits[0];
	g_skeetoParticleManifestBootEnabled = true;
	if (!SkeetoParticleManifestWrite(target, patch, kSkeetoParticleManifestPatchBytes)) {
		g_skeetoParticleManifestBootEnabled = false;
		g_loadSkeetoParticleManifestFile = nullptr;
		g_skeetoParticleManifestInstallRefused = true;
		Log("particle platform: failed to write manifest detour");
		return;
	}
	g_skeetoParticleManifestHookInstalled = true;
	Log("particle platform: %s hook installed manifest=%p parser=%p",
		g_skeetoParticleManifestChainTarget ? "Necola chain" : "standalone",
		(void*)target, (void*)fileHits[0]);
}
