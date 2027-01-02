// Main-menu background bridge: decoder lifecycle, VGUI Surface/BIK presentation
// and the GameUI PaintBackground hook. Paint dispatch and the early EngineVGui
// bridge stay in the host.
#ifdef _MSC_VER
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "ui_main/skeeto_mainui_background.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_owned_cvar.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "platform/skeeto_background_externs.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/ui_ids/main.generated.h"
#include "ui_main/skeeto_mainui_paint.h"
#include "ui_main/skeeto_mainui_shell_state.h"

extern char g_gameL4d2Dir[];

// background_* persisted keys -> skeeto_background_settings.*
void* g_backgroundVolumeVar = nullptr;
std::atomic_bool g_backgroundCoreInitialized{false};
std::atomic_bool g_backgroundShutdownPending{false};
std::atomic_int g_backgroundPauseRequest{-1}; // console -> Paint: 0 resume, 1 pause, 2 toggle
static bool g_backgroundScanAttempted = false;

static void BackgroundRestoreOriginal();
static void BackgroundClearHoldPlaceholder();

static bool BackgroundCoreWanted() {
	return g_optBackgroundEngine;
}

static bool BackgroundEnsureInitialized() {
	// Pending means the lifecycle pump still owns teardown; do not touch the old engine.
	if (g_backgroundShutdownPending.load(std::memory_order_acquire)) return false;
	if (g_backgroundCoreInitialized.load(std::memory_order_acquire)) return true;
	if (!BackgroundCoreWanted()) return false;
	SkeetoBackgroundInitialize(g_gameL4d2Dir, &Log);
	g_backgroundCoreInitialized.store(true, std::memory_order_release);
	return true;
}

static void BackgroundUseAssets() {
	if (!BackgroundEnsureInitialized()) return;
	if (!SkeetoBackgroundEnabled()) {
		SkeetoBackgroundSetRandomStart(g_optBackgroundRandomStart);
		SkeetoBackgroundSetMp4Advance(g_optBackgroundMp4Advance);
		SkeetoBackgroundSelect(g_backgroundId);
		SkeetoBackgroundSetFit(g_backgroundFit);
		SkeetoBackgroundSetVolume(g_backgroundVolume);
		SkeetoBackgroundSetEnabled(true);
	} else {
		SkeetoBackgroundSetMp4Advance(g_optBackgroundMp4Advance);
	}
}

void BackgroundApplyConfig() {
	BackgroundSyncVolumeFromConVar();
	if (!BackgroundCoreWanted()) {
		if (g_backgroundCoreInitialized.load(std::memory_order_acquire)
			&& !g_backgroundShutdownPending.load(std::memory_order_acquire)) {
			SkeetoBackgroundSetMenuActive(false);
			SkeetoBackgroundSetEnabled(false);
			SkeetoBackgroundSignalStop();
			g_backgroundShutdownPending.store(true, std::memory_order_release);
		}
		g_backgroundScanAttempted = false;
		BackgroundRestoreOriginal();
		return;
	}
	if (!BackgroundEnsureInitialized()) return;
	BackgroundUseAssets();
}

void BackgroundSyncVolumeFromConVar() {
	if (!g_backgroundVolumeVar) return;
	int volume = ConVarReadIntBounded(g_backgroundVolumeVar, 0, 100);
	if (volume < 0 || volume > 100 || volume == g_backgroundVolume) return;
	g_backgroundVolume = volume;
	SkeetoBackgroundSetVolume(volume);
	// Persist the native ConVar change into the existing Skeeto settings too,
	// but coalesce disk I/O through the established deferred-save path.
	RequestDeferredSettingsSave(GetTickCount() + 800);
}

// Decoder teardown may wait for Media Foundation. Keep that wait off EngineVGui::Paint.
// Re-enable during the short handoff window is honored after the old worker has exited.
void BackgroundLifecyclePump() {
	if (!g_backgroundShutdownPending.load(std::memory_order_acquire)) return;
	if (g_backgroundCoreInitialized.exchange(false, std::memory_order_acq_rel)) {
		SkeetoBackgroundShutdown();
	}
	g_backgroundScanAttempted = false;
	// Release only after teardown; the Wanted() read below sees any newer off request.
	g_backgroundShutdownPending.store(false, std::memory_order_release);
	if (!BackgroundCoreWanted()) return;
	BackgroundApplyConfig();
	if (g_backgroundCoreInitialized.load(std::memory_order_acquire)) {
		if (g_optBackgroundEngine) SkeetoBackgroundPreloadLoose();
	}
}

// -----------------------------------------------------------------------------
// Skeeto Background Engine render bridge
// Source filesystem/decode live in skeeto_background.cpp. This bridge is the
// only code touching VGUI/Surface and therefore stays on EngineVGui::Paint.
// -----------------------------------------------------------------------------
bool g_backgroundWasMenuActive = false;
static int g_backgroundTextureId = -1;
static int g_backgroundTextureW = 0;
static int g_backgroundTextureH = 0;
static unsigned int g_backgroundTextureSerial = 0;
using BackgroundGameUiPaintFn = void(__thiscall*)(void*);
static BackgroundGameUiPaintFn g_backgroundOrigGameUiPaint = nullptr;
static void** g_backgroundGameUiPaintSlot = nullptr;
static HMODULE g_backgroundGameUiModule = nullptr;
bool g_backgroundGameUiHooked = false;
static DWORD g_backgroundGameUiRetryAt = 0;
static bool g_backgroundReplaceArmed = false;
static bool g_backgroundReplacedThisPaint = false;
static bool g_backgroundReplaceLogged = false;
static bool g_backgroundMissLogged = false;
static int g_backgroundScreenW = 0, g_backgroundScreenH = 0;
static int g_backgroundScreenX = 0, g_backgroundScreenY = 0;
static int g_backgroundDrawX0 = 0, g_backgroundDrawY0 = 0;
static int g_backgroundDrawX1 = 0, g_backgroundDrawY1 = 0;
static float g_backgroundDrawU0 = 0.f, g_backgroundDrawV0 = 0.f;
static float g_backgroundDrawU1 = 1.f, g_backgroundDrawV1 = 1.f;
static bool g_backgroundDrawBlack = false;
// L4D2's shipped VBik001 uses CUtlLinkedList's 16-bit material handle.  Keep
// this exact ABI: a failed CreateMaterial returns 0xFFFF, not 0xFFFFFFFF.
using BackgroundBikHandle = uint16_t;
static constexpr BackgroundBikHandle kBackgroundBikInvalid = UINT16_MAX;
static constexpr int kBackgroundBikLoop = 0x1;
// VBik flags: bit 0 loops, bit 1 disables the embedded audio track.
static void* g_backgroundBik = nullptr;
static BackgroundBikHandle g_backgroundBikHandle = kBackgroundBikInvalid;
static void* g_backgroundBikMaterial = nullptr;
static unsigned int g_backgroundBikGeneration = 0;
static int g_backgroundBikTextureId = -1;
static int g_backgroundBikW = 0, g_backgroundBikH = 0;
static float g_backgroundBikU = 1.f, g_backgroundBikV = 1.f;
static float g_backgroundContentU = 1.f, g_backgroundContentV = 1.f;
static bool g_backgroundHoldBlack = false;
// HoldStock paints a full-screen black while media is not ready. Bound it so a
// slow/failed decode after disconnect→menu cannot cover the stock UI forever.
static DWORD g_backgroundHoldBlackSince = 0;
static bool g_backgroundHoldBlackExhausted = false;
static constexpr DWORD kBackgroundHoldBlackMaxMs = 750u;
bool g_backgroundUsingBik = false;
static bool g_backgroundBikLogged = false;
static unsigned int g_backgroundBikFailedGeneration = 0;
static DWORD g_backgroundBikRetryAt = 0;
// Last backend that actually replaced the stock background. Keep this across
// the intentional in-map teardown. 0=none, 1=Source Surface, 3=native BIK.
int g_backgroundLastBackend = 0;
static unsigned char* g_backgroundSurfaceRgba = nullptr;
static size_t g_backgroundSurfaceRgbaBytes = 0;

static bool BackgroundModuleSpan(HMODULE mod, uintptr_t* begin, uintptr_t* end) {
	if (!mod || !begin || !end) return false;
	auto dos = (PIMAGE_DOS_HEADER)mod;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)mod + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE || !nt->OptionalHeader.SizeOfImage) return false;
	*begin = (uintptr_t)mod;
	*end = *begin + nt->OptionalHeader.SizeOfImage;
	return *end > *begin;
}

bool BackgroundPtrInModule(const void* p, HMODULE mod) {
	uintptr_t begin = 0, end = 0;
	return p && BackgroundModuleSpan(mod, &begin, &end)
		&& (uintptr_t)p >= begin && (uintptr_t)p < end;
}

static bool BackgroundSurfaceBindMaterial(int textureId, void* material) {
	SurfFillFlush();
	if (!g_surf || textureId < 0) return false;
	using Fn = void(__thiscall*)(void*, int, void*);
	void* raw = VGet(g_surf, kVmtSurfDrawSetTextureMaterial);
	if (!raw || !IsExec(raw)) return false;
	__try { ((Fn)raw)(g_surf, textureId, material); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	return true;
}

static void BackgroundBikRelease() {
	g_backgroundUsingBik = false;
	if (g_backgroundBikTextureId >= 0 && g_backgroundBikMaterial && g_surf && IfaceAlive(g_surf))
		BackgroundSurfaceBindMaterial(g_backgroundBikTextureId, nullptr);
	if (g_backgroundBik && g_backgroundBikHandle != kBackgroundBikInvalid
		&& IfaceAlive(g_backgroundBik)) {
		using DestroyFn = void(__thiscall*)(void*, BackgroundBikHandle);
		void* raw = VGet(g_backgroundBik, 6);
		if (raw && IsExec(raw)) {
			__try { ((DestroyFn)raw)(g_backgroundBik, g_backgroundBikHandle); }
			__except (EXCEPTION_EXECUTE_HANDLER) {}
		}
	}
	g_backgroundBikHandle = kBackgroundBikInvalid;
	g_backgroundBikMaterial = nullptr;
	g_backgroundBikGeneration = 0;
	g_backgroundBikW = g_backgroundBikH = 0;
	g_backgroundBikU = g_backgroundBikV = 1.f;
	// VBik001 is owned by valve_avi.dll; never Release or unload the interface.
	g_backgroundBik = nullptr;
}

static bool BackgroundEnsureBik(const SkeetoBackgroundNativeVideo& native) {
	if (!native.path[0]) return false;
	if (g_backgroundBikGeneration != native.generation
		|| g_backgroundBikHandle == kBackgroundBikInvalid) {
		const DWORD now = GetTickCount();
		if (g_backgroundBikFailedGeneration == native.generation
			&& (LONG)(now - g_backgroundBikRetryAt) < 0)
			return false;
		g_backgroundBikFailedGeneration = native.generation;
		g_backgroundBikRetryAt = now + 2000u;
		BackgroundBikRelease();
		if (!MenuEnsureSurf()) return false;
		g_backgroundBik = GetIface("valve_avi.dll", "VBik001");
		if (!g_backgroundBik || !IfaceAlive(g_backgroundBik)) return false;
		for (int slot = 5; slot <= 12; ++slot)
			if (!IsExec(VGet(g_backgroundBik, slot))) {
				g_backgroundBik = nullptr;
				return false;
			}
		using CreateFn = BackgroundBikHandle(__thiscall*)(void*, const char*, const char*, const char*, int);
		char materialName[64]{};
		snprintf(materialName, sizeof(materialName), "skeeto_background_%08X", native.generation);
		// This L4D2 build has the later four-argument CreateMaterial overload and
		// ReadyForSwap slot, while retaining 16-bit handles.  The flags match the
		// shipped Valve implementation verified in valve_avi.dll.
		// Preserve the BIK's embedded audio. VBik001 exposes no verified
		// per-handle volume control, so the MP4 volume slider does not apply.
		const int flags = kBackgroundBikLoop;
		BackgroundBikHandle handle = kBackgroundBikInvalid;
		__try {
			handle = ((CreateFn)VGet(g_backgroundBik, 5))(g_backgroundBik,
				materialName, native.path, nullptr, flags);
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			handle = kBackgroundBikInvalid;
		}
		if (handle == kBackgroundBikInvalid) {
			Log("background: VBik001 rejected %s; stock BIK kept", native.path);
			BackgroundBikRelease();
			return false;
		}
		g_backgroundBikHandle = handle;
		g_backgroundBikGeneration = native.generation;
		using GetMaterialFn = void*(__thiscall*)(void*, BackgroundBikHandle);
		using GetTexCoordFn = void(__thiscall*)(void*, BackgroundBikHandle, float*, float*);
		using GetFrameSizeFn = void(__thiscall*)(void*, BackgroundBikHandle, int*, int*);
		__try {
			g_backgroundBikMaterial = ((GetMaterialFn)VGet(g_backgroundBik, 9))(
				g_backgroundBik, g_backgroundBikHandle);
			((GetTexCoordFn)VGet(g_backgroundBik, 10))(g_backgroundBik,
				g_backgroundBikHandle, &g_backgroundBikU, &g_backgroundBikV);
			((GetFrameSizeFn)VGet(g_backgroundBik, 11))(g_backgroundBik,
				g_backgroundBikHandle, &g_backgroundBikW, &g_backgroundBikH);
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			BackgroundBikRelease();
			return false;
		}
		if (!g_backgroundBikMaterial || g_backgroundBikW <= 0 || g_backgroundBikH <= 0
			|| g_backgroundBikU <= 0.f || g_backgroundBikV <= 0.f) {
			BackgroundBikRelease();
			return false;
		}
		if (g_backgroundBikTextureId < 0) {
			using CreateIdFn = int(__thiscall*)(void*, bool);
			void* raw = VGet(g_surf, kVmtSurfCreateNewTextureID);
			if (!raw || !IsExec(raw)) { BackgroundBikRelease(); return false; }
			g_backgroundBikTextureId = ((CreateIdFn)raw)(g_surf, false);
		}
		if (g_backgroundBikTextureId < 0
			|| !BackgroundSurfaceBindMaterial(g_backgroundBikTextureId, g_backgroundBikMaterial)) {
			BackgroundBikRelease();
			return false;
		}
		Log("background: native BIK opened %dx%d texcoord=%.4f,%.4f path=%s",
			g_backgroundBikW, g_backgroundBikH, g_backgroundBikU, g_backgroundBikV, native.path);
		g_backgroundBikFailedGeneration = 0;
		g_backgroundBikRetryAt = 0;
	}
	using ReadyFn = bool(__thiscall*)(void*, BackgroundBikHandle);
	using UpdateFn = bool(__thiscall*)(void*, BackgroundBikHandle);
	bool ready = false;
	__try {
		ready = ((ReadyFn)VGet(g_backgroundBik, 8))(g_backgroundBik, g_backgroundBikHandle);
		if (ready) ((UpdateFn)VGet(g_backgroundBik, 7))(g_backgroundBik, g_backgroundBikHandle);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		BackgroundBikRelease();
		return false;
	}
	g_backgroundUsingBik = true;
	return true;
}

bool BackgroundConsoleOpen() {
	if (!g_engine || !IfaceAlive(g_engine)) return false;
	using ConVisFn = bool(__thiscall*)(void*);
	auto conVis = (ConVisFn)VGet(g_engine, 11); // IVEngineClient::Con_IsVisible
	return conVis && IsExec((void*)conVis) && conVis(g_engine);
}

static bool BackgroundInstallGameUiHook();
static int BackgroundPow2Ceil(int n) {
	if (n <= 1) return 1;
	int p = 1;
	while (p < n) {
		if (p >= 8192) return n;
		p <<= 1;
	}
	return p;
}

// VGUI procedural textures often pad to power-of-two. Sampling U/V=1 then pulls in
// empty padding and looks like a wrong aspect. GetTextureSize can also fail or
// briefly return the previous upload's size after a resize — never snap to 1,1 on
// those frames, and reject obviously stale oversized results.
static void BackgroundNoteContentUv(int frameW, int frameH) {
	if (frameW <= 0 || frameH <= 0) return;
	const int expectW = BackgroundPow2Ceil(frameW);
	const int expectH = BackgroundPow2Ceil(frameH);
	int potW = 0, potH = 0;
	const bool sized = SurfTryTextureSize(g_backgroundTextureId, &potW, &potH);
	if (!sized || potW < frameW || potH < frameH || potW > expectW || potH > expectH) {
		potW = expectW;
		potH = expectH;
	}
	g_backgroundContentU = potW > frameW ? (float)frameW / (float)potW : 1.f;
	g_backgroundContentV = potH > frameH ? (float)frameH / (float)potH : 1.f;
}

static void BackgroundClearHoldPlaceholder() {
	g_backgroundHoldBlack = false;
	g_backgroundHoldBlackSince = 0;
}

void BackgroundResetHoldBudget() {
	BackgroundClearHoldPlaceholder();
	g_backgroundHoldBlackExhausted = false;
}

static bool BackgroundHoldStock() {
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw <= 0 || sh <= 0) return false;
	if (g_backgroundHoldBlackExhausted) return false;
	const DWORD now = GetTickCount();
	if (!g_backgroundHoldBlackSince) g_backgroundHoldBlackSince = now;
	if ((LONG)(now - g_backgroundHoldBlackSince) >= (LONG)kBackgroundHoldBlackMaxMs) {
		g_backgroundHoldBlackExhausted = true;
		BackgroundClearHoldPlaceholder();
		return false;
	}
	if (!BackgroundInstallGameUiHook()) return false;
	g_backgroundScreenX = 0;
	g_backgroundScreenY = 0;
	g_backgroundScreenW = sw;
	g_backgroundScreenH = sh;
	g_backgroundHoldBlack = true;
	g_backgroundReplaceArmed = true;
	return true;
}

static bool BackgroundDrawReplacement() {
	if (g_backgroundScreenW <= 0 || g_backgroundScreenH <= 0)
		return false;
	if (g_backgroundHoldBlack) {
		SurfColor(0, 0, 0, 255);
		SurfFill(0, 0, g_backgroundScreenW, g_backgroundScreenH);
		g_backgroundReplaceArmed = false;
		g_backgroundReplacedThisPaint = true;
		return true;
	}
	if (g_backgroundUsingBik) {
		if (g_backgroundBikTextureId < 0) return false;
		if (g_backgroundDrawBlack) {
			SurfColor(0, 0, 0, 255);
			SurfFill(g_backgroundScreenX, g_backgroundScreenY,
				g_backgroundScreenX + g_backgroundScreenW,
				g_backgroundScreenY + g_backgroundScreenH);
		}
		SurfColor(255, 255, 255, 255);
		if (!SurfDrawTexturedUv(g_backgroundDrawX0, g_backgroundDrawY0,
			g_backgroundDrawX1, g_backgroundDrawY1, g_backgroundBikTextureId,
			g_backgroundDrawU0, g_backgroundDrawV0, g_backgroundDrawU1, g_backgroundDrawV1))
			return false;
		g_backgroundReplaceArmed = false;
		g_backgroundReplacedThisPaint = true;
		g_backgroundLastBackend = 3;
		if (!g_backgroundBikLogged) {
			g_backgroundBikLogged = true;
			Log("background: replaced stock BIK via independent VBik001 material");
		}
		return true;
	}

	if (g_backgroundTextureId < 0) return false;
	if (g_backgroundDrawBlack) {
		SurfColor(0, 0, 0, 255);
		SurfFill(0, 0, g_backgroundScreenW, g_backgroundScreenH);
	}
	SurfColor(255, 255, 255, 255);
	if (!SurfDrawTexturedUv(g_backgroundDrawX0, g_backgroundDrawY0,
		g_backgroundDrawX1, g_backgroundDrawY1, g_backgroundTextureId,
		g_backgroundDrawU0, g_backgroundDrawV0, g_backgroundDrawU1, g_backgroundDrawV1))
		return false;
	g_backgroundReplaceArmed = false;
	g_backgroundReplacedThisPaint = true;
	g_backgroundLastBackend = 1;
	if (!g_backgroundReplaceLogged) {
		g_backgroundReplaceLogged = true;
		Log("background: replaced stock BIK in CL4DBasePanel::PaintBackground custom=%d",
			g_backgroundTextureId);
	}
	return true;
}

static void __fastcall Hooked_BackgroundGameUiPaint(void* ecx, void*);

bool BackgroundIsGameUiPaintHook(const void* address) {
    return address == (void*)&Hooked_BackgroundGameUiPaint;
}

static void __fastcall Hooked_BackgroundGameUiPaint(void* ecx, void*) {
	// This is CL4DBasePanel::PaintBackground itself.  Drawing here keeps the
	// custom frame below all original menu children and avoids a global D3D hook.
	const bool replaced = g_backgroundReplaceArmed && BackgroundDrawReplacement();
	if (!replaced && g_backgroundOrigGameUiPaint)
		g_backgroundOrigGameUiPaint(ecx);
	MainUiPaintUnderlay(); // Still below native children/popups; never poll homepage input here.
}

bool BackgroundLocateGameUiPaint(HMODULE mod,void*** outSlot,uintptr_t* outPaint) {
    static HMODULE cachedModule=nullptr;static DWORD cachedStamp=0,cachedSize=0;
    static void** cachedSlot=nullptr;static uintptr_t cachedPaint=0;
    if(!mod||!outSlot||!outPaint)return false;
    const auto imageDos=(PIMAGE_DOS_HEADER)mod;
    const auto imageNt=(PIMAGE_NT_HEADERS)((uint8_t*)mod+imageDos->e_lfanew);
    if(cachedModule==mod&&cachedStamp==imageNt->FileHeader.TimeDateStamp&&cachedSize==imageNt->OptionalHeader.SizeOfImage&&cachedSlot) {
        // Fast reacquisition after our own removal; preserve another owner's slot.
        if(!PtrCommitted(cachedSlot)||*cachedSlot!=(void*)cachedPaint||!IsExec((void*)cachedPaint))return false;
        *outSlot=cachedSlot;*outPaint=cachedPaint;return true;
    }
	// L4D2 CL4DBasePanel::PaintBackground.  Resolve by code shape, then locate
	// its unique vtable entry; a game update that changes either simply disables
	// replacement and leaves the stock BIK untouched.
	const uintptr_t paint = FindPat("gameui.dll",
		"55 8B EC 83 EC 14 56 8B F1 80 BE 78 02 00 00 00 0F 85 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B C8");
	if (!paint) {
		Log("background: CL4DBasePanel::PaintBackground pattern missing; stock BIK kept");
		return false;
	}
	auto dos = (PIMAGE_DOS_HEADER)mod;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)mod + dos->e_lfanew);
	const uintptr_t base = (uintptr_t)mod;
	void** found = nullptr;
	int hits = 0;
	auto sec = IMAGE_FIRST_SECTION(nt);
	for (WORD si = 0; si < nt->FileHeader.NumberOfSections; ++si) {
		if (!(sec[si].Characteristics & IMAGE_SCN_MEM_READ)
			|| (sec[si].Characteristics & IMAGE_SCN_MEM_EXECUTE))
			continue;
		DWORD span = sec[si].Misc.VirtualSize;
		if (sec[si].SizeOfRawData > span) span = sec[si].SizeOfRawData;
		const uintptr_t begin = base + sec[si].VirtualAddress;
		const uintptr_t end = begin + span;
		for (uintptr_t p = begin + 128 * sizeof(void*); p + sizeof(void*) <= end; p += sizeof(void*)) {
			void** slot = (void**)p;
			if ((uintptr_t)*slot != paint) continue;
			// PaintBackground is vtable slot 127 in this branch.  Validate the vtable
			// boundary and neighbours before touching read-only gameui memory.
			if (!IsExec(slot[-127]) || IsExec(slot[-128]) || !IsExec(slot[-1]) || !IsExec(slot[1]))
				continue;
			found = slot;
			++hits;
		}
	}
	if (hits != 1 || !found) {
		Log("background: CL4DBasePanel paint vtable candidates=%d; stock BIK kept", hits);
		return false;
	}
    cachedModule=mod;cachedStamp=imageNt->FileHeader.TimeDateStamp;cachedSize=imageNt->OptionalHeader.SizeOfImage;
    cachedSlot=found;cachedPaint=paint;*outSlot=found;*outPaint=paint;return true;
}

static bool BackgroundInstallGameUiHook() {
	if (g_backgroundGameUiHooked) return true;
	const DWORD now = GetTickCount();
	if (g_backgroundGameUiRetryAt && (LONG)(now - g_backgroundGameUiRetryAt) < 0)
		return false;
	g_backgroundGameUiRetryAt = now + 2000u;
	HMODULE mod = GetModuleHandleA("gameui.dll");
	if (!mod) return false;
	uintptr_t paint=0;void** found=nullptr;
	if(!BackgroundLocateGameUiPaint(mod,&found,&paint))return false;
	void* prev = nullptr;
	if (!VtProtectWrite(found, (void*)&Hooked_BackgroundGameUiPaint, &prev)
		|| prev != (void*)paint) {
		if (prev && *found == (void*)&Hooked_BackgroundGameUiPaint)
			VtProtectWrite(found, prev, nullptr);
		Log("background: CL4DBasePanel paint hook install failed; stock BIK kept");
		return false;
	}
	g_backgroundOrigGameUiPaint = (BackgroundGameUiPaintFn)prev;
	g_backgroundGameUiPaintSlot = found;
	g_backgroundGameUiModule = mod;
	g_backgroundGameUiHooked = true;
	g_backgroundGameUiRetryAt = 0;
	Log("background: CL4DBasePanel paint hook installed slot=%p orig=%p", found, prev);
	return true;
}

static void BackgroundRemoveGameUiHook() {
	g_backgroundReplaceArmed = false;
	if (!g_backgroundGameUiHooked) return;
	if (g_backgroundGameUiModule && GetModuleHandleA("gameui.dll") == g_backgroundGameUiModule
		&& g_backgroundGameUiPaintSlot && PtrCommitted(g_backgroundGameUiPaintSlot)
		&& *g_backgroundGameUiPaintSlot == (void*)&Hooked_BackgroundGameUiPaint) {
		VtProtectWrite(g_backgroundGameUiPaintSlot, (void*)g_backgroundOrigGameUiPaint, nullptr);
	}
	g_backgroundGameUiHooked = false;
	g_backgroundGameUiPaintSlot = nullptr;
	g_backgroundGameUiModule = nullptr;
	Log("background: CL4DBasePanel paint hook removed");
}

static void BackgroundRestoreOriginal() {
	BackgroundResetHoldBudget();
	g_backgroundReplaceArmed = false;
	if (!g_mainUiUnderlay.load(std::memory_order_acquire)) BackgroundRemoveGameUiHook();
	BackgroundBikRelease();
	g_backgroundTextureSerial = 0;
	if (g_backgroundSurfaceRgba) {
		free(g_backgroundSurfaceRgba);
		g_backgroundSurfaceRgba = nullptr;
		g_backgroundSurfaceRgbaBytes = 0;
	}
}

using BackgroundSurfaceDelete = bool(__thiscall*)(void*, int);

static BackgroundSurfaceDelete BackgroundFindTextureDelete() {
	// Retail Surface031 slot 33 forwards the ID to TextureDictionary::DestroyTexture.
	// Its return byte is always zero; it is not a success flag.
	const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(L"vguimatsurface.dll"));
	void* fn = VGet(g_surf, 33);
	if (!base || reinterpret_cast<uintptr_t>(fn) != base + 0x8490) return nullptr;
	static constexpr unsigned char expected[] = {
		0x55,0x8b,0xec,0xe8,0x28,0xec,0x00,0x00,0x8b,0x4d,0x08,0x8b,0x10,0x8b,
		0x52,0x04,0x51,0x8b,0xc8,0xff,0xd2,0x32,0xc0,0x5d,0xc2,0x04,0x00
	};
	unsigned char code[sizeof(expected)]{};
	return skmem::Copy(code, fn, sizeof(code)) && !memcmp(code, expected, sizeof(code))
		? reinterpret_cast<BackgroundSurfaceDelete>(fn) : nullptr;
}

static bool BackgroundUploadFrame(int id, const SkeetoBackgroundFrame& frame) {
	if (SurfSetTextureBGRX(id, frame.bgra, frame.width, frame.height)) return true;
	const size_t need = (size_t)frame.width * frame.height * 4u;
	if (need > g_backgroundSurfaceRgbaBytes) {
		void* next = realloc(g_backgroundSurfaceRgba, need);
		if (!next) return false;
		g_backgroundSurfaceRgba = (unsigned char*)next;
		g_backgroundSurfaceRgbaBytes = need;
	}
	for (size_t i = 0; i < need; i += 4) {
		g_backgroundSurfaceRgba[i + 0] = frame.bgra[i + 2];
		g_backgroundSurfaceRgba[i + 1] = frame.bgra[i + 1];
		g_backgroundSurfaceRgba[i + 2] = frame.bgra[i + 0];
		g_backgroundSurfaceRgba[i + 3] = 255;
	}
	SurfSetTextureRGBA(id, g_backgroundSurfaceRgba, frame.width, frame.height, 1);
	return true;
}

static bool BackgroundEnsureTexture(const SkeetoBackgroundFrame& frame) {
	if (!MenuEnsureSurf() || !frame.bgra || frame.width <= 0 || frame.height <= 0) return false;
	const int previousId = g_backgroundTextureId;
	const bool needsNewTexture = previousId < 0
		|| g_backgroundTextureW != frame.width || g_backgroundTextureH != frame.height;
	if (!needsNewTexture && g_backgroundTextureSerial == frame.serial) return true;

	int id = previousId;
	BackgroundSurfaceDelete release = nullptr;
	if (needsNewTexture) {
		// Surface binds procedural dimensions when the ID is first uploaded.
		// A later upload to the same ID replaces backing pixels, not the allocation.
		// Never send a different rectangle to that ID.
		release = BackgroundFindTextureDelete();
		if (!release) return false;
		using CreateIdFn = int(__thiscall*)(void*, bool);
		auto create = (CreateIdFn)VGet(g_surf, kVmtSurfCreateNewTextureID);
		if (!create || !IsExec((void*)create)) return false;
		id = create(g_surf, true);
		if (id < 0 || id == previousId) return false;
	}
	if (!BackgroundUploadFrame(id, frame)) {
		if (needsNewTexture) release(g_surf, id);
		return false;
	}
	if (needsNewTexture) {
		int width = 0, height = 0;
		if (!SurfTryTextureSize(id, &width, &height)
			|| width < frame.width || height < frame.height) {
			release(g_surf, id);
			return false;
		}
		if (previousId >= 0) {
			release(g_surf, previousId);
			Log("background: resized video texture %dx%d -> %dx%d",
				g_backgroundTextureW, g_backgroundTextureH, frame.width, frame.height);
		}
		g_backgroundTextureId = id;
		g_backgroundTextureW = frame.width;
		g_backgroundTextureH = frame.height;
	}
	g_backgroundTextureSerial = frame.serial;
	BackgroundNoteContentUv(frame.width, frame.height);
	return true;
}

static bool BackgroundPrepareDrawDimensions(int width, int height, int fit,
	float texU, float texV) {
	if (width <= 0 || height <= 0 || texU <= 0.f || texV <= 0.f) return false;
	int sx = 0, sy = 0, sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh))
		return false;
	if (sw <= 0 || sh <= 0) return false;
	int x0 = sx, y0 = sy, x1 = sx + sw, y1 = sy + sh;
	float u0 = 0.f, v0 = 0.f, u1 = 1.f, v1 = 1.f;
	bool black = false;
	if (fit == SKEETO_BG_CONTAIN) {
		const double src = (double)width / (double)height;
		const double dst = (double)sw / (double)sh;
		if (src > dst) {
			const int h = (int)(sw / src + 0.5);
			y0 = sy + (sh - h) / 2; y1 = y0 + h;
		} else {
			const int w = (int)(sh * src + 0.5);
			x0 = sx + (sw - w) / 2; x1 = x0 + w;
		}
		black = true;
	} else if (fit == SKEETO_BG_COVER) {
		const double src = (double)width / (double)height;
		const double dst = (double)sw / (double)sh;
		if (src > dst) {
			const float visible = (float)(dst / src);
			u0 = (1.f - visible) * 0.5f * texU;
			u1 = texU - u0;
		} else if (src < dst) {
			const float visible = (float)(src / dst);
			v0 = (1.f - visible) * 0.5f * texV;
			v1 = texV - v0;
		}
	}
	if (fit != SKEETO_BG_COVER || (u0 == 0.f && u1 == 1.f)) u1 = texU;
	if (fit != SKEETO_BG_COVER || (v0 == 0.f && v1 == 1.f)) v1 = texV;
	g_backgroundScreenX = sx;
	g_backgroundScreenY = sy;
	g_backgroundScreenW = sw;
	g_backgroundScreenH = sh;
	g_backgroundDrawX0 = x0;
	g_backgroundDrawY0 = y0;
	g_backgroundDrawX1 = x1;
	g_backgroundDrawY1 = y1;
	g_backgroundDrawU0 = u0;
	g_backgroundDrawV0 = v0;
	g_backgroundDrawU1 = u1;
	g_backgroundDrawV1 = v1;
	g_backgroundDrawBlack = black;
	return true;
}

static bool BackgroundPrepareDraw(const SkeetoBackgroundFrame& frame) {
	if (g_backgroundTextureId >= 0)
		BackgroundNoteContentUv(frame.width, frame.height);
	return BackgroundPrepareDrawDimensions(frame.width, frame.height, frame.fit,
		g_backgroundContentU, g_backgroundContentV);
}

void BackgroundPaintBeforeOriginal(int mode) {
	const int pauseRequest=g_backgroundPauseRequest.exchange(-1,std::memory_order_acq_rel);
	BackgroundSyncVolumeFromConVar();
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn() || !g_optBackgroundEngine
		|| !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire)) {
		if (g_backgroundWasMenuActive) {
			SkeetoBackgroundSetMenuActive(false);
			BackgroundRestoreOriginal();
			g_backgroundWasMenuActive = false;
		}
		return;
	}
	const bool mainMenu = g_engine && !EngConnected() && !EngInGame() && !EngDrawingLoading()
		&& (mode & kPaintUiPanels) != 0;
	SkeetoBackgroundSetMenuActive(mainMenu);
	if(pauseRequest>=0&&mainMenu){const auto state=SkeetoBackgroundGetPlayback();SkeetoBackgroundSetPaused(pauseRequest==2?!state.paused:pauseRequest==1);}
	if (!mainMenu) {
		if (g_backgroundWasMenuActive) BackgroundRestoreOriginal();
		else BackgroundResetHoldBudget();
		g_backgroundWasMenuActive = false;
		return;
	}
	g_backgroundWasMenuActive = true;
	if (SkeetoBackgroundPumpMp4Advance()) {
		const char* id = SkeetoBackgroundCurrentId();
		if (id && id[0]) {
			strncpy(g_backgroundId, id, sizeof(g_backgroundId) - 1);
			g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
			RequestDeferredSettingsSave(GetTickCount() + 800);
		}
	}
	if (!g_backgroundScanAttempted) {
		g_backgroundScanAttempted = true;
		SkeetoBackgroundScan();
		const char* id = SkeetoBackgroundCurrentId();
		if (id && id[0]) {
			strncpy(g_backgroundId, id, sizeof(g_backgroundId) - 1);
			g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
		}
	}
	if (SkeetoBackgroundCurrentType() == SKEETO_BG_VIDEO_BIK) {
		SkeetoBackgroundNativeVideo native{};
		if (!SkeetoBackgroundAcquireNativeVideo(&native)) {
			if (SkeetoBackgroundLoadFailed()) {
				BackgroundRestoreOriginal();
				return;
			}
			if (g_backgroundUsingBik && g_backgroundBikTextureId >= 0) {
				BackgroundResetHoldBudget();
				if (BackgroundInstallGameUiHook()) g_backgroundReplaceArmed = true;
				return;
			}
			// Budget exhausted → leave stock PaintBackground visible (no black cover).
			if (!BackgroundHoldStock()) g_backgroundReplaceArmed = false;
			return;
		}
		if (!g_backgroundUsingBik) {
			if (g_backgroundSurfaceRgba) {
				free(g_backgroundSurfaceRgba);
				g_backgroundSurfaceRgba = nullptr;
				g_backgroundSurfaceRgbaBytes = 0;
			}
		}
		if (!BackgroundEnsureBik(native)
			|| !BackgroundPrepareDrawDimensions(g_backgroundBikW, g_backgroundBikH,
				native.fit, g_backgroundBikU, g_backgroundBikV)) {
			if (SkeetoBackgroundLoadFailed() || !BackgroundHoldStock())
				BackgroundRestoreOriginal();
			return;
		}
		// Hook discovery may be temporarily unavailable while gameui is still
		// settling. Keep the valid native material alive and let the stock panel
		// draw this Paint instead of recreating the BIK decoder every frame.
		if (!BackgroundInstallGameUiHook()) return;
		BackgroundResetHoldBudget();
		g_backgroundReplacedThisPaint = false;
		g_backgroundReplaceArmed = true;
		return;
	}
	if (g_backgroundUsingBik || g_backgroundBikHandle != kBackgroundBikInvalid)
		BackgroundBikRelease();
	SkeetoBackgroundFrame frame{};
	if (!SkeetoBackgroundAcquireFrame(&frame) || !BackgroundEnsureTexture(frame)) {
		if (SkeetoBackgroundLoadFailed()) {
			BackgroundRestoreOriginal();
			return;
		}
		if (g_backgroundTextureId >= 0 && g_backgroundTextureW > 0 && g_backgroundTextureH > 0
			&& BackgroundPrepareDrawDimensions(g_backgroundTextureW, g_backgroundTextureH,
				SkeetoBackgroundFitMode(), g_backgroundContentU, g_backgroundContentV)
			&& BackgroundInstallGameUiHook()) {
			BackgroundResetHoldBudget();
			g_backgroundReplaceArmed = true;
			return;
		}
		if (!BackgroundHoldStock()) g_backgroundReplaceArmed = false;
		return;
	}
	BackgroundResetHoldBudget();
	// Arm only after a valid custom frame and texture exist.  The gameui hook
	// replaces CL4DBasePanel's stock BIK at its exact background layer.
	if (!BackgroundPrepareDraw(frame) || !BackgroundInstallGameUiHook()) return;
	g_backgroundReplacedThisPaint = false;
	g_backgroundReplaceArmed = true;
}

void BackgroundPaintAfterOriginal() {
	if (!g_backgroundReplaceArmed) return;
	g_backgroundReplaceArmed = false;
	if (!g_backgroundReplacedThisPaint && !g_backgroundMissLogged) {
		g_backgroundMissLogged = true;
		Log("background: CL4DBasePanel background draw not observed in EngineVGui::Paint");
	}
}

void RegisterSkeetoBackgroundVolumeConVar() {
	if (g_backgroundVolumeVar) return;
	g_backgroundVolumeVar = RegisterSkeetoOwnedIntConVar("skeeto_background_volume",
		"Global Skeeto MP4 background volume (0-100)", g_backgroundVolume, "100", 0, 100);
}

const wchar_t* BackgroundFitNameW(int fit) {
	switch (fit) {
	case -1: return UiText(UiId::Text_bb6be715, L"资源默认");
	case SKEETO_BG_CONTAIN: return UiText(UiId::Text_12ccf86c, L"Contain（完整显示）");
	case SKEETO_BG_STRETCH: return UiText(UiId::Text_d3515d48, L"Stretch（拉伸）");
	default: return UiText(UiId::Text_75d26a4f, L"Cover（填满裁剪）");
	}
}

void BackgroundCurrentNameW(wchar_t* out, int cap) {
	if (!out || cap <= 0) return;
	out[0] = 0;
	const char* name = SkeetoBackgroundCurrentName();
	if (!name || !name[0] || SkeetoBackgroundCount() == 0) {
		wcsncpy_s(out, cap, UiText(UiId::NoBackground, L"未发现背景"), _TRUNCATE);
		return;
	}
	int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, out, cap);
	if (n <= 0) MultiByteToWideChar(CP_ACP, 0, name, -1, out, cap);
	out[cap - 1] = 0;
}
void MainUiBackgroundCurrentNameW(wchar_t* out, int cap) { BackgroundCurrentNameW(out, cap); }
const wchar_t* MainUiBackgroundFitNameW(int fit) { return BackgroundFitNameW(fit); }

bool MainUiBackgroundInstallGameUiHook() { return BackgroundInstallGameUiHook(); }
void MainUiBackgroundRemoveGameUiHook() { BackgroundRemoveGameUiHook(); }
bool MainUiBackgroundLocateGameUiPaint(HMODULE mod, void*** outSlot, uintptr_t* outPaint) {
	return BackgroundLocateGameUiPaint(mod, outSlot, outPaint);
}
