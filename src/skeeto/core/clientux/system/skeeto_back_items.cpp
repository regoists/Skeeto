#include "clientux/system/skeeto_back_items.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/engine/skeeto_netvars.h"
#include "shared/skeeto_runtime.h"

#include <Windows.h>
#include <atomic>
#include <cstring>

bool g_optClientHideBackItems = false;
bool g_optClientBackItemHidden[(int)ClientBackItemCategory::Count]{};

static constexpr int kClientAddonBitsOffset = 0x1880;
static constexpr int kClientAddonWeaponsOffset = 0x1884;
using ClientAddonUpdateFn = void(__thiscall*)(void*);
static ClientAddonUpdateFn g_origClientAddonUpdate = nullptr;
static uint8_t* g_clientAddonTarget = nullptr;
static uint8_t g_clientAddonPatch[6]{};
static bool g_clientAddonHooked = false;
static bool g_clientAddonFailed = false;
static uint32_t g_clientAddonCalls = 0, g_clientAddonFiltered = 0;
static std::atomic_uint32_t g_clientAddonWrongThread{0};

// Retail x86 client.dll C0A8E1E8...EEB4AF1F:
// UpdateAddonModels RVA 0x2266D0 (__thiscall, no stack arguments), called from
// ClientThink and teardown; CreateAddonModel RVA 0x226300 handles eight slots.
// Weapon ID/name table RVA 0x6E3968 confirms the consumable IDs below. Slots
// 5/6/7 are tongue / defib without paddles / carried dieselcan respectively.
static int ClientUxBackItemCategory(int weaponId) {
	using Category = ClientBackItemCategory;
	switch (weaponId) {
	case 15: case 23: return (int)Category::Medicine;
	case 12: case 24: return (int)Category::Medical;
	case 13: case 14: case 25: return (int)Category::Throwables;
	default: return -1; // Unknown items keep the original display.
	}
}

static unsigned ClientUxFilterAddonBits(unsigned bits, const int* weaponIds) {
	if (g_optClientBackItemHidden[(int)ClientBackItemCategory::Tongue]) bits &= ~(1u << 5);
	if (g_optClientBackItemHidden[(int)ClientBackItemCategory::Medical]) bits &= ~(1u << 6);
	for (int slot = 0; slot < 5; ++slot) {
		if (!(bits & (1u << slot))) continue;
		const int category = ClientUxBackItemCategory(weaponIds[slot]);
		if (category >= 0 && g_optClientBackItemHidden[category]) bits &= ~(1u << slot);
	}
	return bits;
}

static void __fastcall Hooked_ClientUxUpdateAddons(void* self, void*) {
	// The engine owns self for this call. Never retain it across frames/maps.
	// Other threads bypass before reading game-thread-owned options or counters.
	if (GetCurrentThreadId() != g_paintTid) {
		g_clientAddonWrongThread.fetch_add(1, std::memory_order_relaxed);
		g_origClientAddonUpdate(self);
		return;
	}
	++g_clientAddonCalls;
	if (!g_run.load(std::memory_order_relaxed) || !g_optClientHideBackItems
		|| g_clientAddonFailed || !SkeetoFeaturesOn()) {
		g_origClientAddonUpdate(self);
		return;
	}
	int team;
	struct AddonInput { unsigned bits; int weapons[5]; } input;
	// One team read and one 24-byte input read; guarded faults go to memprobe.
	if (!EntRead(self, g_offTeam, &team) || (team != 2 && team != 3)
		|| !EntReadBlock(self, kClientAddonBitsOffset, &input, sizeof(input))) {
		g_origClientAddonUpdate(self);
		return;
	}
	const unsigned filtered = team == 2 ? ClientUxFilterAddonBits(input.bits, input.weapons)
		: (g_optClientBackItemHidden[(int)ClientBackItemCategory::Tongue] ? input.bits & ~(1u << 5) : input.bits);
	if (filtered == input.bits || !EntWrite(self, kClientAddonBitsOffset, filtered)) {
		g_origClientAddonUpdate(self);
		return;
	}
	++g_clientAddonFiltered;
	// Native update deletes unwanted addons and creates only wanted ones. Restore
	// the received mask even if upstream raises; do not swallow its exception.
	__try {
		g_origClientAddonUpdate(self);
	} __finally {
		if (!EntWrite(self, kClientAddonBitsOffset, input.bits)) g_clientAddonFailed = true;
	}
}

void ClientUxBackItemsPump() {
	// Paint/game thread only. One scan on first enable; never scan entities.
	// One reusable 16-byte trampoline lives until process exit (DLL pinned).
	if (g_clientAddonFailed) return;
	const bool wanted = g_optClientHideBackItems && g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn();
	if (wanted == g_clientAddonHooked) return;
	if (!g_paintTid || GetCurrentThreadId() != g_paintTid) return;
	if (g_offTeam < 0 || g_offClientAddonBits < 0 || g_offClientAddonWeapons < 0) return;
	if (!g_clientAddonTarget) {
		uintptr_t hits[2]{};
		const int count = CountPat("client.dll", "55 8B EC 83 EC 10 53 56 57 8B F9 8B 0D ? ? ? ? 8B 01 8B 50 68", hits, 2);
		uint8_t code[0x187]{};
		static const uint8_t maskRead[] = {0x8B, 0x97, 0x80, 0x18, 0, 0};
		static const uint8_t idsRead[] = {0x8B, 0x94, 0x8F, 0x84, 0x18, 0, 0};
		if (count != 1 || g_offClientAddonBits != kClientAddonBitsOffset
			|| g_offClientAddonWeapons != kClientAddonWeaponsOffset
			|| !skmem::Copy(code, (void*)hits[0], sizeof(code))
			|| memcmp(code + 0xFB, maskRead, sizeof(maskRead))
			|| memcmp(code + 0x180, idsRead, sizeof(idsRead))) {
			g_clientAddonFailed = true;
			Log("back items: incompatible addon update interface (signature matches=%d)", count);
			return;
		}
		auto* target = (uint8_t*)hits[0];
		auto* tramp = (uint8_t*)VirtualAlloc(nullptr, 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
		if (!tramp) {
			g_clientAddonFailed = true;
			Log("back items: trampoline allocation failed");
			return;
		}
		// Six complete instructions bytes: push ebp; mov ebp,esp; sub esp,0x10.
		memcpy(tramp, code, 6);
		tramp[6] = 0xE9;
		const uint32_t back = (uint32_t)((uintptr_t)(target + 6) - (uintptr_t)(tramp + 11));
		memcpy(tramp + 7, &back, sizeof(back));
		FlushInstructionCache(GetCurrentProcess(), tramp, 11);
		HMODULE pinned = nullptr;
		if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
			(LPCSTR)&Hooked_ClientUxUpdateAddons, &pinned)) {
			VirtualFree(tramp, 0, MEM_RELEASE);
			g_clientAddonFailed = true;
			Log("back items: unable to keep detour code resident");
			return;
		}
		g_origClientAddonUpdate = (ClientAddonUpdateFn)tramp;
		g_clientAddonTarget = target;
		g_clientAddonPatch[0] = 0xE9;
		const uint32_t jump = (uint32_t)((uintptr_t)&Hooked_ClientUxUpdateAddons - (uintptr_t)(target + 5));
		memcpy(g_clientAddonPatch + 1, &jump, sizeof(jump));
		g_clientAddonPatch[5] = 0x90;
	}
	const auto* orig = (const uint8_t*)g_origClientAddonUpdate;
	// Preserve any later third-party detour; never overwrite an unknown entry.
	if (memcmp(g_clientAddonTarget, g_clientAddonHooked ? g_clientAddonPatch : orig, 6)) {
		g_clientAddonFailed = true;
		Log("back items: addon update entry changed by another hook");
		return;
	}
	DWORD old = 0, tmp = 0;
	if (!VirtualProtect(g_clientAddonTarget, 6, PAGE_EXECUTE_READWRITE, &old)) {
		g_clientAddonFailed = true;
		Log("back items: addon update entry protection failed");
		return;
	}
	memcpy(g_clientAddonTarget, wanted ? g_clientAddonPatch : orig, 6);
	FlushInstructionCache(GetCurrentProcess(), g_clientAddonTarget, 6);
	VirtualProtect(g_clientAddonTarget, 6, old, &tmp);
	g_clientAddonHooked = wanted;
}

BackItemsStatus ClientUxBackItemsStatus() {
	return { g_clientAddonHooked, g_clientAddonFailed, g_optClientHideBackItems, g_clientAddonCalls, g_clientAddonFiltered,
		g_clientAddonWrongThread.load(std::memory_order_relaxed) };
}
