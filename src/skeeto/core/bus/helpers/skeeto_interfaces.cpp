#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_memread.h"

#include <cstdio>
#include <cstdlib>

using CreateInterfaceFn = void* (*)(const char*, int*);

void* GetIface(const char* mod, const char* name) {
	HMODULE h = GetModuleHandleA(mod);
	if (!h) return nullptr;
	auto fn = (CreateInterfaceFn)GetProcAddress(h, "CreateInterface");
	return fn ? fn(name, nullptr) : nullptr;
}

void* VGet(void* inst, int idx) { return (*(void***)inst)[idx]; }

// Execute rights cannot be proven by reading: page query with a short per-page cache
// of positive answers (skmem::ExecutableAt), so repeated vtable-slot checks are free.
__declspec(noinline) bool IsExec(void* p) {
	return skmem::ExecutableAt(p, (uintptr_t)_ReturnAddress());
}

// Guarded one-byte read instead of VirtualQuery: same answer for the first byte
// (guard pages now fail), but cost no longer depends on the heap region size.
__declspec(noinline) bool PtrCommitted(const void* p) {
	return skmem::ProbeAt(p, (uintptr_t)_ReturnAddress());
}

__declspec(noinline) bool IfaceAlive(void* inst) {
	const uintptr_t site = (uintptr_t)_ReturnAddress();
	void** vt = nullptr;
	if (!skmem::CopyAt<sizeof(vt)>(&vt, inst, site)) return false;
	void* fn0 = nullptr;
	if (!skmem::CopyAt<sizeof(fn0)>(&fn0, vt, site)) return false;
	return skmem::ExecutableAt(fn0, site);
}

bool VtProtectWrite(void** slot, void* neu, void** prevOut) {
	if (!slot) return false;
	DWORD old = 0;
	if (!VirtualProtect(slot, sizeof(void*), PAGE_EXECUTE_READWRITE, &old))
		return false;
	if (prevOut) *prevOut = *slot;
	*slot = neu;
	DWORD tmp = 0;
	VirtualProtect(slot, sizeof(void*), old, &tmp);
	return true;
}

uintptr_t FindPat(const char* module, const char* pattern) {
	HMODULE h = GetModuleHandleA(module);
	if (!h) return 0;
	auto dos = (PIMAGE_DOS_HEADER)h;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)h + dos->e_lfanew);
	auto base = (uintptr_t)h + nt->OptionalHeader.BaseOfCode;
	auto size = nt->OptionalHeader.SizeOfCode;

	uint8_t bytes[128]; bool wild[128]; int n = 0;
	for (const char* p = pattern; *p && n < 128; ) {
		while (*p == ' ') ++p;
		if (!*p) break;
		if (*p == '?') { bytes[n] = 0; wild[n] = true; p += (p[1] == '?' ? 2 : 1); }
		else { unsigned v = 0; sscanf(p, "%02x", &v); bytes[n] = (uint8_t)v; wild[n] = false; p += 2; }
		++n;
	}
	for (size_t i = 0; i + (size_t)n <= size; ++i) {
		bool ok = true;
		for (int j = 0; j < n; ++j)
			if (!wild[j] && *(uint8_t*)(base + i + j) != bytes[j]) { ok = false; break; }
		if (ok) return base + i;
	}
	return 0;
}

int CountPat(const char* module, const char* pattern, uintptr_t* out, int maxOut) {
	HMODULE h = GetModuleHandleA(module);
	if (!h) return 0;
	auto dos = (PIMAGE_DOS_HEADER)h;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)h + dos->e_lfanew);
	auto base = (uintptr_t)h + nt->OptionalHeader.BaseOfCode;
	auto size = nt->OptionalHeader.SizeOfCode;
	uint8_t bytes[128]; bool wild[128]; int n = 0;
	for (const char* p = pattern; *p && n < 128; ) {
		while (*p == ' ') ++p;
		if (!*p) break;
		if (*p == '?') { bytes[n] = 0; wild[n] = true; p += (p[1] == '?' ? 2 : 1); }
		else { unsigned v = 0; sscanf(p, "%02x", &v); bytes[n] = (uint8_t)v; wild[n] = false; p += 2; }
		++n;
	}
	int hits = 0;
	for (size_t i = 0; i + (size_t)n <= size; ++i) {
		bool ok = true;
		for (int j = 0; j < n; ++j)
			if (!wild[j] && *(uint8_t*)(base + i + j) != bytes[j]) { ok = false; break; }
		if (!ok) continue;
		if (hits < maxOut) out[hits] = base + i;
		++hits;
	}
	return hits;
}
