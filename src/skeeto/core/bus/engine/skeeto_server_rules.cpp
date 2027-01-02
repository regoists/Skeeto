#include "bus/engine/skeeto_server_rules.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"
#include <Windows.h>
#include <cstdint>
#include <cstring>

static uint8_t** s_pureClientState = nullptr;
static uint32_t s_pureWlOff = 0;
static bool s_pureResolved = false;
static bool s_pureResolveOk = false;

// engine.dll GetClientState: A1 [cl] / add eax,8 / ret. Whitelist at body+imm from
static char* FindModCString(const char* module, const char* needle) {
	HMODULE h = GetModuleHandleA(module);
	if (!h || !needle || !needle[0]) return nullptr;
	auto dos = (PIMAGE_DOS_HEADER)h;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)h + dos->e_lfanew);
	auto base = (uint8_t*)h;
	const size_t size = (size_t)nt->OptionalHeader.SizeOfImage;
	const size_t nlen = strlen(needle);
	if (nlen == 0 || nlen >= size) return nullptr;
	for (size_t i = 0; i + nlen < size; ++i) {
		if (base[i] != (uint8_t)needle[0]) continue;
		if (memcmp(base + i, needle, nlen) == 0)
			return (char*)(base + i);
	}
	return nullptr;
}

// the "The server is using sv_pure = 0 (no whitelist)" printer. Not FindVar.
static void ResolveEngineSvPure() {
	if (s_pureResolved) return;
	s_pureResolved = true;
	HMODULE h = GetModuleHandleA("engine.dll");
	if (!h) {
		Log("sv_pure policy: engine.dll not loaded");
		return;
	}
	char* str = FindModCString("engine.dll", "The server is using sv_pure = 0 (no whitelist)");
	if (!str) {
		Log("sv_pure policy: printer string missing — fail-open");
		return;
	}
	auto dos = (PIMAGE_DOS_HEADER)h;
	if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE) return;
	auto nt = (PIMAGE_NT_HEADERS)((uint8_t*)h + dos->e_lfanew);
	if (!nt || nt->Signature != IMAGE_NT_SIGNATURE) return;
	uint8_t* code = (uint8_t*)h + nt->OptionalHeader.BaseOfCode;
	const size_t codeSize = (size_t)nt->OptionalHeader.SizeOfCode;
	if (!codeSize || codeSize > 16u * 1024u * 1024u) return;
	const uint32_t imm = (uint32_t)(uintptr_t)str;
	uint8_t* push = nullptr;
	for (size_t i = 0; i + 5 <= codeSize; ++i) {
		if (code[i] == 0x68 && *(uint32_t*)(code + i + 1) == imm) {
			push = code + i;
			break;
		}
	}
	if (!push) {
		Log("sv_pure policy: printer xref missing — fail-open");
		return;
	}
	for (int back = 12; back <= 96; ++back) {
		if (push < code + (size_t)back) break;
		uint8_t* p = push - back;
		if (p[0] != 0xE8 || p[5] != 0x83 || p[6] != 0xB8 || p[11] != 0x00)
			continue;
		const uint32_t off = *(uint32_t*)(p + 7);
		if (off < 0x1000 || off > 0x80000)
			continue;
		const int32_t rel = *(int32_t*)(p + 1);
		uint8_t* getCl = p + 5 + rel;
		if (!IsExec(getCl) || getCl[0] != 0xA1 || getCl[5] != 0x83
			|| getCl[6] != 0xC0 || getCl[7] != 0x08 || getCl[8] != 0xC3)
			continue;
		uint8_t** slot = *(uint8_t***)(getCl + 1);
		if (!slot || !PtrCommitted(slot))
			continue;
		s_pureClientState = slot;
		s_pureWlOff = off;
		s_pureResolveOk = true;
		Log("sv_pure policy: CClientState+0x%x via engine printer", off);
		return;
	}
	Log("sv_pure policy: printer decode failed — fail-open");
}

// -2 unread (fail-open), 0 no whitelist, 1 partial, 2 full. L4D2 NULL == sv_pure 0.
int ReadClientSvPureMode() {
	ResolveEngineSvPure();
	if (!s_pureResolveOk || !s_pureClientState)
		return -2;
	if (!PtrCommitted(s_pureClientState))
		return -2;
	uint8_t* raw = *s_pureClientState;
	if (!raw || !PtrCommitted(raw + 8))
		return -2;
	uint8_t* cl = raw + 8;
	if (!PtrCommitted(cl + s_pureWlOff + sizeof(void*) - 1))
		return -2;
	void* wl = *(void**)(cl + s_pureWlOff);
	if (!wl)
		return 0;
	if (!PtrCommitted(wl))
		return -2;
	uint8_t* entire = (uint8_t*)wl + 0x88;
	if (PtrCommitted(entire) && *entire)
		return 2;
	return 1;
}
