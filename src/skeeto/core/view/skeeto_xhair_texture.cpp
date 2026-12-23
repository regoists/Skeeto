#include "view/skeeto_xhair_texture.h"
#include "view/skeeto_xhair_style.h"
#include "view/skeeto_xhair_runtime.h"
#include "view/skeeto_xhair_runtime_state.h"
#include "view/skeeto_tps_aim.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "platform/skeeto_game_files.h"
#include "shared/skeeto_runtime.h"
#include <cstdio>
#include <cstring>

extern char g_gameL4d2Dir[];

char g_texXhairList[kTexXhairMax][80]{};
int g_texXhairCount = 0;
unsigned int g_texXhairInvalidations = 0;

static bool g_texXhairListScanned = false;
static DWORD g_texXhairMissingUntil = 0;
static char g_texXhairMissingMat[80]{};
static int g_texXhairId = -1;
static char g_texXhairBound[80]{};
static int g_texXhairW = 0;
static int g_texXhairH = 0;
static int g_texXhairProbeMisses = 0;
static DWORD g_texXhairProbeAt = 0;
static int g_texXhairRecoveryCount = 0;
static char g_texXhairRecoveryBlockedMat[80]{};
static DWORD g_texXhairCreateRetryAt = 0;
static int g_texXhairCreateFailures = 0;

static constexpr int kTexXhairRecoveryMax = 4;
static constexpr int kTexXhairCreateFailureMax = 6;

static bool TexXhairMissingLatched(const char* mat) {
	if (!mat || !mat[0] || !g_texXhairMissingMat[0] || !g_texXhairMissingUntil)
		return false;
	if (_stricmp(g_texXhairMissingMat, mat)) return false;
	return (LONG)(GetTickCount() - g_texXhairMissingUntil) < 0;
}

static void TexXhairRememberMissing(const char* mat) {
	const bool same = mat && g_texXhairMissingMat[0] && !_stricmp(g_texXhairMissingMat, mat);
	if (!same && mat && mat[0]) {
		strncpy(g_texXhairMissingMat, mat, sizeof(g_texXhairMissingMat) - 1);
		g_texXhairMissingMat[sizeof(g_texXhairMissingMat) - 1] = 0;
		Log("xhairTex no GAME vmt for %s", g_texXhairMissingMat);
	}
	g_texXhairMissingUntil = GetTickCount() + 30000u;
}

static void TexXhairAdd(const char* mat) {
	if (!mat || !mat[0] || TexXhairIsVanillaTest(mat)) return;
	if (g_texXhairCount >= kTexXhairMax) {
		static bool s_cap = false;
		if (!s_cap) {
			s_cap = true;
			Log("xhairTex list capped at %d", kTexXhairMax);
		}
		return;
	}
	for (int i = 0; i < g_texXhairCount; ++i) {
		if (_stricmp(g_texXhairList[i], mat) == 0)
			return;
	}
	strncpy(g_texXhairList[g_texXhairCount], mat, 79);
	g_texXhairList[g_texXhairCount][79] = 0;
	++g_texXhairCount;
}

static void TexXhairAddVmtFile(const char* filename, void*) {
	if (!filename || !filename[0]) return;
	const size_t n = strlen(filename);
	if (n < 5 || _stricmp(filename + n - 4, ".vmt") != 0) return;
	char stem[64]{};
	const size_t stemLen = n - 4;
	if (stemLen >= sizeof(stem)) return;
	memcpy(stem, filename, stemLen);
	stem[stemLen] = 0;
	char mat[80]{};
	snprintf(mat, sizeof(mat), "skeeto/xhair/%s", stem);
	TexXhairAdd(mat);
}

void TexXhairRefreshList() {
	g_texXhairListScanned = true;
	g_texXhairMissingUntil = 0;
	g_texXhairMissingMat[0] = 0;
	g_texXhairCount = 0;
	if (g_gameL4d2Dir[0]) {
		char pat[MAX_PATH]{};
		snprintf(pat, sizeof(pat), "%s\\materials\\skeeto\\xhair\\*.vmt", g_gameL4d2Dir);
		WIN32_FIND_DATAA fd{};
		HANDLE h = FindFirstFileA(pat, &fd);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
				TexXhairAddVmtFile(fd.cFileName, nullptr);
			} while (FindNextFileA(h, &fd));
			FindClose(h);
		}
	}
	DlcForEachGameGlob("materials/skeeto/xhair/*.vmt", &TexXhairAddVmtFile, nullptr);
	static const char* kWorkshop[] = {
		"vgui/crosshair",
		"vgui/hud/crosshair",
	};
	for (const char* m : kWorkshop) {
		char vmt[96]{};
		snprintf(vmt, sizeof(vmt), "materials/%s.vmt", m);
		if (DlcGameFileExists(vmt))
			TexXhairAdd(m);
	}
	Log("xhairTex list n=%d", g_texXhairCount);
}

int TexXhairIndexOf(const char* mat) {
	if (!mat || !mat[0]) return -1;
	for (int i = 0; i < g_texXhairCount; ++i) {
		if (_stricmp(g_texXhairList[i], mat) == 0)
			return i;
	}
	return -1;
}

const char* TexXhairPickCurrent() {
	if (g_texXhairCount <= 0 && !g_texXhairListScanned)
		TexXhairRefreshList();
	if (g_texXhairCount <= 0) return nullptr;
	int idx = TexXhairIndexOf(g_xhairSettings.textureMaterial);
	if (idx < 0) idx = 0;
	strncpy(g_xhairSettings.textureMaterial, g_texXhairList[idx], sizeof(g_xhairSettings.textureMaterial) - 1);
	g_xhairSettings.textureMaterial[sizeof(g_xhairSettings.textureMaterial) - 1] = 0;
	TexXhairApplyCurrent();
	return g_xhairSettings.textureMaterial;
}

void TexXhairClearRetry() {
	g_texXhairRecoveryBlockedMat[0] = 0;
	g_texXhairRecoveryCount = 0;
	g_texXhairCreateRetryAt = 0;
	g_texXhairCreateFailures = 0;
}

void TexXhairForgetBinding() {
	g_texXhairBound[0] = 0;
	TexXhairClearRetry();
}

void TexXhairRebind() {
	if (!g_surf || g_texXhairId < 0 || !g_texXhairBound[0]) return;
	using SetFileFn = void(__thiscall*)(void*, int, const char*, int, bool);
	auto setFile = (SetFileFn)VGet(g_surf, kVmtSurfDrawSetTextureFile);
	if (!setFile || !IsExec((void*)setFile)) return;
	__try {
		setFile(g_surf, g_texXhairId, g_texXhairBound, 0, false);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_texXhairId = -1;
		g_texXhairBound[0] = 0;
		g_texXhairW = g_texXhairH = 0;
	}
	g_texXhairMissingUntil = 0;
	g_texXhairProbeMisses = 0;
	g_texXhairProbeAt = 0;
}

bool TexXhairNoteFault(int id, bool immediate) {
	if (id < 0 || id != g_texXhairId) return false;
	if (immediate) g_texXhairProbeMisses = 1;
	if (++g_texXhairProbeMisses >= 2) {
		++g_texXhairRecoveryCount;
		++g_texXhairInvalidations;
		if (g_texXhairRecoveryCount > kTexXhairRecoveryMax) {
			strncpy(g_texXhairRecoveryBlockedMat, g_texXhairBound,
				sizeof(g_texXhairRecoveryBlockedMat) - 1);
			g_texXhairRecoveryBlockedMat[sizeof(g_texXhairRecoveryBlockedMat) - 1] = 0;
		}
		g_texXhairId = -1;
		g_texXhairW = g_texXhairH = 0;
		g_texXhairProbeMisses = 0;
		g_texXhairProbeAt = 0;
	}
	return true;
}

static bool TexXhairEnsure() {
	if (!MenuEnsureSurf()) return false;
	const char* mat = g_xhairSettings.textureMaterial[0] ? g_xhairSettings.textureMaterial : TexXhairPickCurrent();
	if (mat && TexXhairIsVanillaTest(mat)) {
		g_xhairSettings.textureMaterial[0] = 0;
		mat = TexXhairPickCurrent();
	}
	if (!mat || !mat[0]) {
		mat = TexXhairPickCurrent();
		if (!mat) return false;
	}
	if (g_texXhairBound[0] && _stricmp(g_texXhairBound, mat))
		g_texXhairRecoveryCount = 0;
	if (g_texXhairRecoveryBlockedMat[0]) {
		if (!_stricmp(g_texXhairRecoveryBlockedMat, mat))
			return false;
		g_texXhairRecoveryBlockedMat[0] = 0;
		g_texXhairRecoveryCount = 0;
	}
	if (g_texXhairId >= 0 && _stricmp(g_texXhairBound, mat) == 0) {
		const DWORD now = GetTickCount();
		if (g_texXhairProbeAt && (LONG)(now - g_texXhairProbeAt) < 0)
			return true;
		g_texXhairProbeAt = now + 1000u;
		int tw = 0, th = 0;
		const bool healthy = SurfTryTextureSize(g_texXhairId, &tw, &th)
			&& (g_texXhairW <= 0 || g_texXhairH <= 0
				|| (tw == g_texXhairW && th == g_texXhairH));
		if (healthy) {
			g_texXhairProbeMisses = 0;
			if (g_texXhairW <= 0 || g_texXhairH <= 0) {
				g_texXhairW = tw;
				g_texXhairH = th;
			}
			return true;
		}
		if (++g_texXhairProbeMisses < 2)
			return true;
		if (g_texXhairRecoveryCount >= kTexXhairRecoveryMax) {
			// Repeated query-only failures are not sufficient reason to leak texture
			// IDs forever. Keep drawing the last ID and disable this soft canary;
			// an actual draw exception still takes the fail-closed path below.
			g_texXhairW = g_texXhairH = 0;
			g_texXhairProbeMisses = 0;
			g_texXhairProbeAt = 0;
			return true;
		}
		SurfTextureFaulted(g_texXhairId);
	}
	const DWORD createNow = GetTickCount();
	if (g_texXhairCreateRetryAt && (LONG)(createNow - g_texXhairCreateRetryAt) < 0)
		return false;
	if (TexXhairMissingLatched(mat))
		return false;

	using CreateIdFn = int(__thiscall*)(void*, bool);
	using SetFileFn = void(__thiscall*)(void*, int, const char*, int, bool);
	using GetSizeFn = void(__thiscall*)(void*, int, int*, int*);
	auto createId = (CreateIdFn)VGet(g_surf, kVmtSurfCreateNewTextureID);
	auto setFile = (SetFileFn)VGet(g_surf, kVmtSurfDrawSetTextureFile);
	auto getSize = (GetSizeFn)VGet(g_surf, kVmtSurfDrawGetTextureSize);
	if (!createId || !setFile || !IsExec((void*)createId) || !IsExec((void*)setFile)) {
		Log("xhairTex missing CreateNewTextureID/DrawSetTextureFile");
		return false;
	}

	char vmt[96]{};
	snprintf(vmt, sizeof(vmt), "materials/%s.vmt", mat);
	if (!DlcGameFileExists(vmt)) {
		const char* picked = TexXhairPickCurrent();
		if (picked && _stricmp(picked, mat)) {
			mat = picked;
			if (TexXhairMissingLatched(mat))
				return false;
			snprintf(vmt, sizeof(vmt), "materials/%s.vmt", mat);
			if (!DlcGameFileExists(vmt)) {
				TexXhairRememberMissing(mat);
				return false;
			}
		} else {
			TexXhairRememberMissing(mat);
			return false;
		}
	}

	int id = -1;
	__try {
		id = createId(g_surf, false);
		if (id >= 0)
			setFile(g_surf, id, mat, 0, false);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		++g_surfTextureCreateFaults;
		id = -1;
	}
	if (id < 0) {
		++g_texXhairCreateFailures;
		if (g_texXhairCreateFailures >= kTexXhairCreateFailureMax) {
			strncpy(g_texXhairRecoveryBlockedMat, mat,
				sizeof(g_texXhairRecoveryBlockedMat) - 1);
			g_texXhairRecoveryBlockedMat[sizeof(g_texXhairRecoveryBlockedMat) - 1] = 0;
		}
		const DWORD retryGap = g_texXhairCreateFailures <= 1 ? 1000u
			: (g_texXhairCreateFailures <= 3 ? 5000u : 30000u);
		g_texXhairCreateRetryAt = createNow + retryGap;
		Log("xhairTex CreateNewTextureID=%d", id);
		return false;
	}

	int tw = 0, th = 0;
	if (getSize && IsExec((void*)getSize))
		SurfTryTextureSize(id, &tw, &th);

	g_texXhairId = id;
	g_texXhairW = tw;
	g_texXhairH = th;
	g_texXhairProbeMisses = 0;
	g_texXhairProbeAt = GetTickCount() + 1000u;
	g_texXhairCreateRetryAt = 0;
	g_texXhairCreateFailures = 0;
	strncpy(g_texXhairBound, mat, sizeof(g_texXhairBound) - 1);
	g_texXhairBound[sizeof(g_texXhairBound) - 1] = 0;
	if (_stricmp(g_xhairSettings.textureMaterial, mat) != 0) {
		strncpy(g_xhairSettings.textureMaterial, mat, sizeof(g_xhairSettings.textureMaterial) - 1);
		g_xhairSettings.textureMaterial[sizeof(g_xhairSettings.textureMaterial) - 1] = 0;
	}
	Log("xhairTex id=%d mat=%s vtf=%dx%d draw=%d", id, mat, tw, th, g_xhairSettings.textureSize);
	return true;
}

void SurfDrawTexXhair() {
	if (!g_xhairSettings.textureEnabled) return;
	if (SkeetoXhairSuppressed()) return;
	// In third person the texture crosshair sits at the screen centre, which is no longer the aim point:
	// the third-person marker owns that role, so only one aim point is ever on screen.
	if (g_xhairSettings.thirdPersonEnabled && XhairThirdPersonActive()) return;
	if (!g_run.load(std::memory_order_relaxed)) return;
	if (!g_engine || !EngInGame()) return;
	if (g_xhairHideScene.load(std::memory_order_relaxed)) return;
	if (EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	if (!TexXhairEnsure()) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;

	if (g_xhairSettings.textureFullscreen) {
		SurfColor(255, 255, 255, 255);
		SurfDrawTextured(0, 0, sw, sh, g_texXhairId);
		return;
	}
	int box = g_xhairSettings.textureSize;
	if (box < kTexXhairSizeMin) box = kTexXhairSizeMin;
	if (box > kTexXhairSizeMax) box = kTexXhairSizeMax;
	const int cap = (sw < sh) ? sw : sh;
	if (box > cap) box = cap;
	const int x0 = sw / 2 - box / 2;
	const int y0 = sh / 2 - box / 2;
	SurfColor(255, 255, 255, 255);
	SurfDrawTextured(x0, y0, x0 + box, y0 + box, g_texXhairId);
}
