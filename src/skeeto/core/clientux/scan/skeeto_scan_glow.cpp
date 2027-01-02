#include "clientux/scan/skeeto_scan_glow.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"
#include "bus/skeeto_paint_thread.h"
#include "clientux/scan/skeeto_clientux_scan.h"
#include "clientux/scan/skeeto_clientux_scan_externs.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/helpers/skeeto_memread.h"

namespace scan_glow {
namespace {
// The client invalidates GetRefEHandle before OnRemoveEntity, but passes the
// departing handle (including its serial) and address to the callback. Waiting
// for the next Paint is too late: the glow list can be rendered in between.
struct Registration {
	int handle;
	uintptr_t address; // equality only, never converted back to a live entity
};
Registration owners[2048]{};
int count;
unsigned epoch;
using RemoveEntity = void(__thiscall*)(void*, void*, int);
using RemoveGlow = void(__thiscall*)(void*, void*);
struct Native {
	void* list;
	void** removeSlot;
	RemoveEntity original;
	void** manager;
	RemoveGlow unlink;
};
Native api{};

// Cold binding for the x86 client. Follow SetGlowType(0)'s two calls, rather
// than invoking the setter (which writes through the dying object's vtable).
template<size_t N>
bool Matches(uintptr_t at, const char (&expected)[N]) {
	unsigned char bytes[N - 1];
	return skmem::Copy(bytes, reinterpret_cast<void*>(at), sizeof(bytes))
		&& !memcmp(bytes, expected, sizeof(bytes));
}

uintptr_t CallTarget(uintptr_t at) {
	int32_t offset;
	return Matches(at, "\xE8") && skmem::Copy(&offset, reinterpret_cast<void*>(at + 1), 4)
		? at + 5 + offset : 0;
}

bool Resolve(uintptr_t setter) {
	// VClientEntityList003 is the second base. Check the primary vtable
	// installation and both vtables against the actual interface instance.
	uintptr_t hits[2]{};
	if (CountPat("client.dll", "C7 06 ?? ?? ?? ?? C7 86 14 00 01 00 ?? ?? ?? ?? 33 C0 89 86 18 00 01 00", hits, 2) != 1)
		return false;
	void **primary = nullptr, **secondary = nullptr, **actual = nullptr;
	void* list = reinterpret_cast<void*>(uintptr_t(g_entlist) - 0x10014);
	void* original = nullptr;
	if (!skmem::Copy(&primary, (void*)(hits[0] + 2), 4)
		|| !skmem::Copy(&secondary, (void*)(hits[0] + 12), 4)
		|| !primary || !secondary || !skmem::Copy(&actual, g_entlist, 4) || actual != secondary
		|| !skmem::Copy(&actual, list, 4) || actual != primary
		|| !skmem::Copy(&original, primary + 1, 4)) return false;
	// Verify the caller that passes (entity, serial << 12 | index) to
	// primary[1]. Left4Neko can already be in the slot. Keep its callback
	// as the next link instead of requiring or restoring the stock entry.
	if (!original || !IsExec(original) || CountPat("client.dll",
		"8B 11 8B 52 04 8D 45 08 50 FF D2 51 8B 4E 04 C1 E1 0C 8B C4 0B CB 89 08 8B 17 8B 06 8B 52 04 50 8B CF FF D2 8B 46 04 40 25 FF 7F 00 00", hits, 2) != 1)
		return false;
	const uintptr_t zero = setter + 0x40;
	if (!Matches(zero, "\x57\xE8") || !Matches(zero + 6, "\x8B\xC8\xE8")
		|| !Matches(zero + 13, "\xC6\x47\x28\x00")) return false;
	const auto get = CallTarget(zero + 1), remove = CallTarget(zero + 8);
	void** manager = nullptr;
	if (!get || !remove || !Matches(get, "\xA1") || !Matches(get + 5, "\xC3")
		|| !skmem::Copy(&manager, (void*)(get + 1), 4) || !manager
		|| !Matches(remove, "\x55\x8B\xEC\x83\x7D\x08\x00\x74\x0C\x8D\x45\x08\x50\x83\xC1\x0C\xE8")
		|| !Matches(remove + 21, "\x5D\xC2\x04\x00")) return false;
	// FindAndFastRemove compares pointer values only. The argument is the
	// address of the stack copy of the key; the property is never read.
	const auto erase = CallTarget(remove + 16);
	if (!erase || !Matches(erase, "\x55\x8B\xEC\x53\x56\x8B\x71\x0C\x33\xC0\x57\x85\xF6\x7E\x15"
		"\x8B\x55\x08\x8B\x39\x8B\x1A\x8B\xD7\x39\x1A\x74\x11\x40\x83\xC2\x04\x3B\xC6\x7C\xF4")
		|| !Matches(erase + 61, "\x8B\x54\xB7\xFC\x89\x14\x87\xFF\x49\x0C")) return false;
	api = {list, primary + 1, (RemoveEntity)original, manager, (RemoveGlow)remove};
	return true;
}

void Unlink(void* entity) {
	void* manager = nullptr;
	if (skmem::Copy(&manager, api.manager, sizeof(manager)) && manager)
		api.unlink(manager, (uint8_t*)entity + CampaignOutlineGlowOffset());
}

void __fastcall Removing(void* list, void*, void* entity, int handle) {
	const unsigned index = unsigned(handle) & 0xfff;
	if (index < 2048 && list == api.list && GetCurrentThreadId() == g_paintTid
		&& g_run.load(std::memory_order_relaxed) && epoch == g_campaignMapEpoch.load(std::memory_order_relaxed)) {
		auto& owner = owners[index];
		if (owner.handle == handle && owner.address && owner.address == uintptr_t(entity)) {
			owner.address = 0;
			Unlink(entity);
		}
	}
	api.original(list, entity, handle);
}

// Modify only our own link. A later plugin may have extended the chain
// between discovery and installation, or while an outline was active.
bool ChangeRoute(void* expected, void* replacement) {
	DWORD old = 0, ignored = 0;
	if (!VirtualProtect(api.removeSlot, sizeof(void*), PAGE_READWRITE, &old)) return false;
	const bool changed = InterlockedCompareExchangePointer(api.removeSlot, replacement, expected) == expected;
	VirtualProtect(api.removeSlot, sizeof(void*), old, &ignored);
	return changed;
}

void DetachIfIdle() {
	if (!count && *api.removeSlot == (void*)&Removing)
		ChangeRoute((void*)&Removing, (void*)api.original);
}

bool SameEntity(void* entity) {
	// The manager uses CGlowProperty::m_pOuter to compute the distance.
	void* outer = nullptr;
	return entity && EntRead(entity, CampaignOutlineGlowOffset() + 0x2c, &outer) && outer == entity;
}

bool StillOurs(const CampaignOutlineSlot& slot, const int* current) {
	// A network reset to the original state may be renewed. Never take
	// another nonzero type or a new override color back from the server.
	return (current[0] == slot.written[0] || current[0] == slot.before[0])
		&& (current[3] == slot.written[3] || current[3] == slot.before[3]);
}
} // namespace

bool Prepare(uintptr_t setter) {
	static const bool ready = [setter] {
		const bool ok = Resolve(setter);
		Log("scan glow: entity removal and native unlink verified=%d", ok ? 1 : 0);
		return ok;
	}();
	return ready && uintptr_t(g_entlist) == uintptr_t(api.list) + 0x10014;
}

bool Acquire(CampaignOutlineSlot& slot, void* entity, int handle, int kind, int color, int range) {
	const unsigned index = unsigned(handle) & 0xfff;
	if (!index || index >= 2048 || owners[index].handle || !SameEntity(entity)) return false;
	if (!count) {
		// Avoid changing the callback for candidates already lit by the server.
		int type;
		if (!EntRead(entity, CampaignOutlineGlowTypeOffset(), &type) || type) return false;
		epoch = g_campaignMapEpoch.load(std::memory_order_relaxed);
		if (*api.removeSlot != (void*)&Removing && (*api.removeSlot != (void*)api.original
			|| !ChangeRoute((void*)api.original, (void*)&Removing))) return false;
	}
	if (*api.removeSlot != (void*)&Removing) return false;
	auto& owner = owners[index];
	owner = {handle, uintptr_t(entity)};
	++count;
	if (CampaignOutlineAcquire(slot, entity, handle, kind, color, range)) return true;
	owner = {};
	--count;
	DetachIfIdle();
	return false;
}

bool Refresh(CampaignOutlineSlot& slot, void* entity, int color, int range) {
	const auto& owner = owners[slot.handle & 0xfff];
	const int off = CampaignOutlineGlowTypeOffset();
	int current[4]{};
	if (!entity || owner.handle != slot.handle || owner.address != uintptr_t(entity)
		|| !SameEntity(entity) || !EntReadBlock(entity, off, current, sizeof(current))
		|| !StillOurs(slot, current)) return false;
	if (current[1] != range && !EntWrite(entity, off + 4, range)) return false;
	slot.written[1] = range;
	if (current[2] && !EntWrite(entity, off + 8, 0)) return false;
	if (current[3] != color) CampaignOutlineWriteColor(entity, color);
	slot.written[3] = color;
	if (current[0] != slot.written[0])
		CampaignOutlineInvokeSetGlowType((uint8_t*)entity + CampaignOutlineGlowOffset(), slot.written[0]);
	return true;
}

void Release(CampaignOutlineSlot& slot, bool restore) {
	if (!slot.handle) return;
	auto& owner = owners[slot.handle & 0xfff];
	if (owner.handle != slot.handle) { CampaignOutlineForgetSlot(slot); return; }
	void* entity = restore && owner.address ? EntFromHandleStrict(slot.handle) : nullptr;
	int current[4]{};
	if (entity && owner.address == uintptr_t(entity) && SameEntity(entity)
		&& EntReadBlock(entity, CampaignOutlineGlowTypeOffset(), current, sizeof(current))) {
		// A network reset can clear the type independently of the color.
		if (!current[0]) Unlink(entity);
		if (StillOurs(slot, current)) CampaignOutlineRestore(slot);
	}
	if (slot.handle) CampaignOutlineForgetSlot(slot);
	owner = {};
	--count;
	DetachIfIdle();
}
} // namespace scan_glow
