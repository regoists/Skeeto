#include "bus/helpers/skeeto_surface_textures.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "platform/skeeto_game_files.h"
#include "shared/skeeto_runtime.h"
#include <cstdint>
#include <cstdio>
#include <cstring>

constexpr int kHudMatMax = 256;
struct HudMatCache {
	char name[kHudMatNameSize];
	int id;
	int tw;
	int th;
	uint8_t probeMisses;
	bool retry;
	// A chapter change keeps the ID but requires a fresh bind before use.
	bool rebind;
};

// Never wipe+recreate when full: that leaked CreateNewTextureID calls in Paint and
// matched "teamhud on > multiplayer play a while > crash" (solo sees fewer unique mats).
static HudMatCache g_hudMat[kHudMatMax]{};
static int g_hudMatN = 0;
static int g_hudMatCreatesThisPaint = 0;
static int g_hudMatCreateTotal = 0; // lifetime CreateNewTextureID (TeamHud / SurfHudMat)
static int g_hudMatInvalidations = 0;
static bool g_hudMatTouchedThisPaint = false;
unsigned int g_surfTextureDrawFaults = 0;
static unsigned int g_surfTextureQueryFaults = 0;
static unsigned int g_surfTextureCreateFaults = 0;
static DWORD g_hudMatHealthAt = 0;
static int g_hudMatHealthCursor = 0;
// SurfHudMat/SurfHudMatSize are called many times per rendered TeamHud frame.
// A plain linear lookup therefore became progressively more expensive as new
// weapon/mod materials accumulated across chapters. These direct-mapped hints
// keep the common path O(1); collisions safely fall back to the bounded table.
static int g_hudMatNameHot[kHudMatMax]{}; // cache index + 1
static int g_hudMatIdHot[kHudMatMax]{};   // cache index + 1

constexpr int kHudMatCreateBudgetPerPaint = 2;
constexpr int kHudMatCreateLifeMax = 128;
constexpr int kHudMatSoftInvalidationLifeMax = 64;

SurfTextureDiagnostics SurfTextureCounters() {
	return { g_hudMatN, g_hudMatCreateTotal, g_surfTextureDrawFaults,
		g_surfTextureQueryFaults, g_surfTextureCreateFaults, (unsigned)g_hudMatInvalidations };
}

SurfFileTextureFactory::SurfFileTextureFactory()
	: create((CreateId)VGet(g_surf, kVmtSurfCreateNewTextureID)),
	bind((SetFile)VGet(g_surf, kVmtSurfDrawSetTextureFile)) {}

bool SurfFileTextureFactory::Ready() const {
	return create && bind && IsExec((void*)create) && IsExec((void*)bind);
}

int SurfFileTextureFactory::CreateBound(const char* material, Budget budget) const {
	__try {
		const int id = create(g_surf, false);
		if (id >= 0) {
			// A failed bind still spends a real ID. Charge before entering the renderer.
			if (budget == Budget::HudCache) {
				++g_hudMatCreatesThisPaint;
				++g_hudMatCreateTotal;
			}
			bind(g_surf, id, material, 0, false);
		}
		return id;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		++g_surfTextureCreateFaults;
		return -1;
	}
}

bool SurfTryTextureSize(int id, int* tw, int* th) {
	if (tw) *tw = 0;
	if (th) *th = 0;
	if (id < 0 || !g_surf || !tw || !th) return false;
	using GetSizeFn = void(__thiscall*)(void*, int, int*, int*);
	auto getSize = (GetSizeFn)VGet(g_surf, kVmtSurfDrawGetTextureSize);
	if (!getSize || !IsExec((void*)getSize)) return false;
	int w = 0, h = 0;
	__try {
		getSize(g_surf, id, &w, &h);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		++g_surfTextureQueryFaults;
		return false;
	}
	if (w <= 0 || h <= 0) return false;
	*tw = w;
	*th = h;
	return true;
}
namespace {
// Both texture lifetimes use the same Surface entry points. Keep discovery
// outside the draw guard so only an actual engine draw fault retires an ID.
struct TextureDrawCalls {
	using SetTexFn = void(__thiscall*)(void*, int);
	using SubFn = void(__thiscall*)(void*, int, int, int, int, float, float, float, float);
	SetTexFn setTex = nullptr;
	SubFn sub = nullptr;
	bool initialized = false;

	void Resolve() {
		if (!g_surf) return;
		initialized = true;
		setTex = (SetTexFn)VGet(g_surf, kVmtSurfDrawSetTexture);
		sub = (SubFn)VGet(g_surf, kVmtSurfDrawTexturedSubRect);
		if (!setTex || !IsExec((void*)setTex)) setTex = nullptr;
		if (!sub || !IsExec((void*)sub)) {
			sub = nullptr;
			Log("surf: DrawTexturedSubRect missing — icons will not draw");
		}
	}

	__forceinline bool Ready(int id) {
		SurfFillFlush();
		if (id < 0 || !g_surf || !SurfDrawingTouch()) return false;
		if (!initialized) Resolve();
		return setTex && sub;
	}

	void Draw(int x0, int y0, int x1, int y1, int id, float s0, float t0, float s1, float t1) const {
		setTex(g_surf, id);
		sub(g_surf, x0, y0, x1, y1, s0, t0, s1, t1);
	}
};

TextureDrawCalls textureDraw;
} // namespace

static void HudMatRetireAfterDrawFault(int id);

bool SurfDrawTexturedUv(int x0, int y0, int x1, int y1, int id, float s0, float t0, float s1, float t1) {
	if (!textureDraw.Ready(id)) return false;
	__try {
		textureDraw.Draw(x0, y0, x1, y1, id, s0, t0, s1, t1);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		++g_surfTextureDrawFaults;
		HudMatRetireAfterDrawFault(id);
		return false;
	}
	return true;
}

SurfTextureDrawResult SurfDrawOwnedTexture(int x0, int y0, int x1, int y1, int id) {
	if (!textureDraw.Ready(id)) return SurfTextureDrawResult::Skipped;
	__try {
		textureDraw.Draw(x0, y0, x1, y1, id, 0.f, 0.f, 1.f, 1.f);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		++g_surfTextureDrawFaults;
		return SurfTextureDrawResult::Fault;
	}
	return SurfTextureDrawResult::Drawn;
}

void SurfDrawTextured(int x0, int y0, int x1, int y1, int id) {
	SurfDrawTexturedUv(x0, y0, x1, y1, id, 0.f, 0.f, 1.f, 1.f);
}

SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
	using Create = SurfRgbaTextureFactory::CreateId;
	auto createId = (Create)VGet(g_surf, kVmtSurfCreateNewTextureID);
	void* upload = VGet(g_surf, kVmtSurfDrawSetTextureRGBA);
	if (!createId || !IsExec((void*)createId) || !upload || !IsExec(upload)) return {};
	return { createId, g_surf };
}

// hardwareFilter: 0 = point (1:1 GDI+), 1 = bilinear (2x downsample).
// Restore ESP: L4D2 may pop 4 args even if the Necola header lists 6.
void __declspec(noinline) SurfSetTextureRGBA(int id, const unsigned char* rgba, int wide, int tall, int hwFilter) {
	void* surf = g_surf;
	void* fn = (surf && id >= 0 && rgba && wide > 0 && tall > 0)
		? VGet(surf, kVmtSurfDrawSetTextureRGBA) : nullptr;
	if (!fn || !IsExec(fn))
		return;
	__asm {
		mov eax, fn
		mov ecx, surf
		push ebx
		mov ebx, esp
		push 1
		push hwFilter
		push tall
		push wide
		push rgba
		push id
		call eax
		mov esp, ebx
		pop ebx
	}
}

bool SurfTryUploadRgba(int id, const unsigned char* data, int width, int height) {
	if (!MenuEnsureSurf() || !data || id <= 0 || width <= 0 || height <= 0) return false;
	void* fn = VGet(g_surf, kVmtSurfDrawSetTextureRGBA);
	if (!fn || !IsExec(fn)) return false;
	// Family A: DrawSetTextureRGBA can AV in materialsystem on a stale id.
	__try {
		SurfSetTextureRGBA(id, data, width, height, 1);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
}

bool SurfSetTextureBGRX(int id, const unsigned char* bgrx, int wide, int tall) {
	// Source ImageFormat enum: BGRX8888 = 15. Surface031 exposes the explicit
	// format upload at slot 116, so the video fallback does not channel-swap.
	// Source ImageFormat_t: 15 = DXT5, 16 = BGRX8888. Passing 15 makes raw
	// raster frames look like green compressed-texture garbage on Surface fallback.
	static constexpr int kImageFormatBgrx8888 = 16;
	using Fn = void(__thiscall*)(void*, int, const unsigned char*, int, int, int);
	void* raw = (g_surf && id >= 0 && bgrx && wide > 0 && tall > 0)
		? VGet(g_surf, kVmtSurfDrawSetTextureRGBAEx) : nullptr;
	if (!raw || !IsExec(raw)) return false;
	__try { ((Fn)raw)(g_surf, id, bgrx, wide, tall, kImageFormatBgrx8888); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	return true;
}

static unsigned HudMatNameHash(const char* s) {
	unsigned h = 2166136261u;
	for (; s && *s; ++s) {
		unsigned char c = (unsigned char)*s;
		if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
		h = (h ^ c) * 16777619u;
	}
	return h;
}

static void HudMatIndexOne(int i) {
	if (i < 0 || i >= g_hudMatN) return;
	g_hudMatNameHot[HudMatNameHash(g_hudMat[i].name) & (kHudMatMax - 1)] = i + 1;
	if (g_hudMat[i].id >= 0)
		g_hudMatIdHot[(unsigned)g_hudMat[i].id & (kHudMatMax - 1)] = i + 1;
}

static void HudMatRebuildHot() {
	memset(g_hudMatNameHot, 0, sizeof(g_hudMatNameHot));
	memset(g_hudMatIdHot, 0, sizeof(g_hudMatIdHot));
	for (int i = 0; i < g_hudMatN; ++i) HudMatIndexOne(i);
}

static void HudMatDropAt(int at) {
	if (at < 0 || at >= g_hudMatN) return;
	for (int i = at; i + 1 < g_hudMatN; ++i)
		g_hudMat[i] = g_hudMat[i + 1];
	--g_hudMatN;
	if (g_hudMatN >= 0)
		g_hudMat[g_hudMatN] = {};
	if (g_hudMatHealthCursor > g_hudMatN)
		g_hudMatHealthCursor = 0;
	HudMatRebuildHot();
}

static void HudMatInvalidateAt(int at, bool allowRetry) {
	if (at < 0 || at >= g_hudMatN || g_hudMat[at].id < 0) return;
	g_hudMat[at].id = -1;
	g_hudMat[at].tw = 0;
	g_hudMat[at].th = 0;
	g_hudMat[at].probeMisses = 0;
	g_hudMat[at].rebind = false;
	g_hudMat[at].retry = allowRetry
		&& g_hudMatCreateTotal < kHudMatCreateLifeMax
		&& g_hudMatInvalidations < kHudMatSoftInvalidationLifeMax;
	++g_hudMatInvalidations;
	HudMatRebuildHot();
}

static bool HudMatRebindAt(int at) {
	if (at < 0 || at >= g_hudMatN) return false;
	HudMatCache& c = g_hudMat[at];
	if (c.id < 0 || !c.name[0] || !g_surf) return false;
	using SetFileFn = void(__thiscall*)(void*, int, const char*, int, bool);
	auto setFile = (SetFileFn)VGet(g_surf, kVmtSurfDrawSetTextureFile);
	if (!setFile || !IsExec((void*)setFile)) return false;
	__try {
		setFile(g_surf, c.id, c.name, 0, false);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		++g_surfTextureCreateFaults;
		return false;
	}
	int tw = 0, th = 0;
	SurfTryTextureSize(c.id, &tw, &th);
	if (tw <= 0 || th <= 0) return false;
	c.tw = tw;
	c.th = th;
	c.probeMisses = 0;
	c.rebind = false;
	c.retry = false;
	HudMatIndexOne(at);
	return true;
}

static void HudMatRetireAfterDrawFault(int id) {
	// Draw faults must drop on first hit. Crashpad can terminate before a second miss.
	for (int i = 0; i < g_hudMatN; ++i) {
		if (g_hudMat[i].id != id) continue;
		HudMatInvalidateAt(i, true);
		return;
	}
}

static int HudMatRecord(const char* mat, int id, int tw, int th) {
	HudMatCache& c = g_hudMat[g_hudMatN++];
	strncpy(c.name, mat, sizeof(c.name) - 1);
	c.name[sizeof(c.name) - 1] = 0;
	c.id = id;
	c.tw = tw;
	c.th = th;
	c.probeMisses = 0;
	c.retry = false;
	c.rebind = false;
	HudMatIndexOne(g_hudMatN - 1);
	return id;
}

int SurfHudMat(const char* mat) {
	if (!mat || !mat[0] || !g_surf) return -1;
	g_hudMatTouchedThisPaint = true;
	const unsigned nameHash = HudMatNameHash(mat);
	const int hot = g_hudMatNameHot[nameHash & (kHudMatMax - 1)] - 1;
	int found = -1;
	if (hot >= 0 && hot < g_hudMatN && !_stricmp(g_hudMat[hot].name, mat))
		found = hot;
	if (found < 0) {
		for (int i = 0; i < g_hudMatN; ++i) {
			if (!_stricmp(g_hudMat[i].name, mat)) {
				found = i;
				break;
			}
		}
	}
	if (found >= 0) {
		g_hudMatNameHot[nameHash & (kHudMatMax - 1)] = found + 1;
		if (g_hudMat[found].id >= 0 && g_hudMat[found].rebind) {
			if (HudMatRebindAt(found))
				return g_hudMat[found].id;
			// Rebind failed (surface/material not ready): drop id, allow bounded recreate.
			HudMatInvalidateAt(found, true);
			return -1;
		}
		if (!(g_hudMat[found].id < 0 && g_hudMat[found].retry))
			return g_hudMat[found].id;
		// A previously valid engine texture failed two independent probes. Remove
		// only that cache record so the existing bounded creation path can lazily
		// bind it again; never wipe the whole process-lifetime cache.
		HudMatDropAt(found);
	}
	if (g_hudMatN >= kHudMatMax) {
		int w = 0;
		for (int r = 0; r < g_hudMatN; ++r) {
			if (g_hudMat[r].id >= 0) {
				if (w != r) g_hudMat[w] = g_hudMat[r];
				++w;
			}
		}
		g_hudMatN = w;
		HudMatRebuildHot();
	}
	if (g_hudMatN >= kHudMatMax) {
		static int s_fullLog = 3;
		if (s_fullLog > 0) {
			--s_fullLog;
			Log("teamhud mat cache full, skip %s", mat);
		}
		return -1;
	}
	// Spread CreateNewTextureID across frames — do NOT permanently miss (breaks mod icons).
	if (g_hudMatCreatesThisPaint >= kHudMatCreateBudgetPerPaint)
		return -1;

	if (g_hudMatCreateTotal >= kHudMatCreateLifeMax) {
		static int s_capLog = 8;
		if (s_capLog > 0) {
			--s_capLog;
			Log("teamhud mat create life-cap, keep existing IDs and skip %s", mat);
		}
		// Never repoint a live texture ID at another material. Cache this fallback
		// until the next soft flush so Paint does not retry filesystem work every frame.
		return HudMatRecord(mat, -1, 0, 0);
	}

	char vmt[96]{};
	snprintf(vmt, sizeof(vmt), "materials/%s.vmt", mat);
	if (!DlcGameFileExists(vmt)) {
		static int s_missLog = 8;
		if (s_missLog > 0) {
			--s_missLog;
			Log("teamhud mat miss %s", mat);
		}
		return HudMatRecord(mat, -1, 0, 0);
	}

	int id = -1;
	int tw = 0, th = 0;
	const SurfFileTextureFactory factory;
	if (factory.Ready()) {
		const int created = factory.CreateBound(mat, SurfFileTextureFactory::Budget::HudCache);
		if (created >= 0) id = created;
	}
	if (id >= 0)
		SurfTryTextureSize(id, &tw, &th);
	return HudMatRecord(mat, id, tw, th);
}

bool SurfHudMatSize(int id, int* tw, int* th) {
	if (id < 0 || !tw || !th) return false;
	const int hot = g_hudMatIdHot[(unsigned)id & (kHudMatMax - 1)] - 1;
	if (hot >= 0 && hot < g_hudMatN && g_hudMat[hot].id == id
		&& g_hudMat[hot].tw > 0 && g_hudMat[hot].th > 0) {
		*tw = g_hudMat[hot].tw;
		*th = g_hudMat[hot].th;
		return true;
	}
	for (int i = 0; i < g_hudMatN; ++i) {
		if (g_hudMat[i].id == id && g_hudMat[i].tw > 0 && g_hudMat[i].th > 0) {
			g_hudMatIdHot[(unsigned)id & (kHudMatMax - 1)] = i + 1;
			*tw = g_hudMat[i].tw;
			*th = g_hudMat[i].th;
			return true;
		}
	}
	return SurfTryTextureSize(id, tw, th);
}

// The reload command rebinds live IDs immediately, without reallocating or
// probing sizes. Chapter changes instead mark entries for lazy validation.
void HudMatOnUiReload() {
	if (!g_surf || g_hudMatN <= 0) return;
	using SetFileFn = void(__thiscall*)(void*, int, const char*, int, bool);
	auto setFile = (SetFileFn)VGet(g_surf, kVmtSurfDrawSetTextureFile);
	if (!setFile || !IsExec((void*)setFile)) return;
	for (int i = 0; i < g_hudMatN; ++i) {
		HudMatCache& c = g_hudMat[i];
		if (c.id < 0 || !c.name[0]) continue;
		__try {
			setFile(g_surf, c.id, c.name, 0, false);
			c.rebind = false;
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			c.probeMisses = 0;
			c.retry = true;
			c.rebind = false;
			c.id = -1;
			c.tw = 0;
			c.th = 0;
		}
	}
	HudMatRebuildHot();
}

void HudMatOnLevelInit() {
	// Renew soft-invalidation budget each map. Stale IDs after materialsystem rebuild
	// must re-DrawSetTextureFile; never keep a known-suspect handle for Paint.
	g_hudMatInvalidations = 0;
	int w = 0;
	for (int r = 0; r < g_hudMatN; ++r) {
		HudMatCache& e = g_hudMat[r];
		if (e.id < 0) {
			if (!e.retry) continue; // permanent miss — drop
		} else {
			e.rebind = true;
			e.tw = 0;
			e.th = 0;
			e.probeMisses = 0;
		}
		if (w != r) g_hudMat[w] = e;
		++w;
	}
	g_hudMatN = w;
	HudMatRebuildHot();
}

HudMatPaintScope::HudMatPaintScope() {
	g_hudMatCreatesThisPaint = 0;
	g_hudMatTouchedThisPaint = false;
}

HudMatPaintScope::~HudMatPaintScope() {
	if (!g_hudMatTouchedThisPaint || !g_surf || g_hudMatN <= 0) return;
	const DWORD now = GetTickCount();
	if (g_hudMatHealthAt && (LONG)(now - g_hudMatHealthAt) < 0)
		return;
	g_hudMatHealthAt = now + 250u;
	for (int checked = 0; checked < g_hudMatN; ++checked) {
		if (g_hudMatHealthCursor >= g_hudMatN)
			g_hudMatHealthCursor = 0;
		const int at = g_hudMatHealthCursor++;
		HudMatCache& c = g_hudMat[at];
		if (c.id < 0 || c.tw <= 0 || c.th <= 0 || c.probeMisses == 0xFFu) continue;
		int tw = 0, th = 0;
		if (SurfTryTextureSize(c.id, &tw, &th) && tw == c.tw && th == c.th) {
			c.probeMisses = 0;
			return;
		}
		if (++c.probeMisses < 2)
			return;
		if (g_hudMatCreateTotal >= kHudMatCreateLifeMax
			|| g_hudMatInvalidations >= kHudMatSoftInvalidationLifeMax) {
			// Fail closed: never keep a known-suspect id for Paint. Crashpad may kill
			// on first-chance AV before SurfDrawTexturedUv's __try can retire it.
			const int staleId = c.id;
			char staleName[kHudMatNameSize]{};
			strncpy(staleName, c.name, sizeof(staleName) - 1);
			c.id = -1;
			c.tw = 0;
			c.th = 0;
			c.probeMisses = 0xFFu;
			c.retry = false;
			c.rebind = false;
			HudMatRebuildHot();
			Log("hud texture retired id=%d mat=%s (soft-cap)", staleId, staleName);
			return;
		}
		const int staleId = c.id;
		char staleName[kHudMatNameSize]{};
		strncpy(staleName, c.name, sizeof(staleName) - 1);
		HudMatInvalidateAt(at, true);
		Log("hud texture soft-invalidated id=%d mat=%s", staleId, staleName);
		return;
	}
}
