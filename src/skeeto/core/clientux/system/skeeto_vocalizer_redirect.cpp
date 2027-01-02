#include "clientux/system/skeeto_vocalizer_redirect.h"
#include <Windows.h>
#include <atomic>
#include <cstring>

namespace voc {
namespace {
constexpr int kOpenSlot = 2; // IBaseFileSystem: Read, Write, Open
using OpenFn = void* (__thiscall*)(void*, const char*, const char*, const char*);

OpenFn g_native = nullptr;
void** g_slot = nullptr; // set while our hook is in the slot
std::atomic<bool> g_on{ false };
std::atomic<DWORD> g_bypass{ 0 }; // thread that reads the game's own file
char g_name[64]{}, g_target[MAX_PATH]{};

// Runs on any thread that opens a file.
void* __fastcall OpenHook(void* self, void*, const char* name, const char* options, const char* pathID) {
	if (g_on.load(std::memory_order_acquire) && name && options && options[0] == 'r' && !_stricmp(name, g_name)
		&& g_bypass.load(std::memory_order_relaxed) != GetCurrentThreadId())
		if (void* file = g_native(self, g_target, options, pathID)) return file;
	return g_native(self, name, options, pathID);
}

bool Swap(void** slot, void* expected, void* replacement) {
	DWORD old = 0, ignored = 0;
	if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
	const bool swapped = InterlockedCompareExchangePointer(slot, replacement, expected) == expected;
	VirtualProtect(slot, sizeof(void*), old, &ignored);
	return swapped;
}
}

RedirectBypass::RedirectBypass() { g_bypass.store(GetCurrentThreadId(), std::memory_order_relaxed); }
RedirectBypass::~RedirectBypass() { g_bypass.store(0, std::memory_order_relaxed); }

bool StartRedirect(void* baseFileSystem, const char* name, const char* target) {
	if (!g_slot) {
		void** slot = *static_cast<void***>(baseFileSystem) + kOpenSlot;
		strcpy_s(g_name, name);
		strcpy_s(g_target, target);
		g_native = reinterpret_cast<OpenFn>(*slot);
		if (!Swap(slot, reinterpret_cast<void*>(g_native), reinterpret_cast<void*>(&OpenHook))) return false;
		g_slot = slot;
	}
	g_on.store(true, std::memory_order_release);
	return true;
}

void StopRedirect() {
	g_on.store(false, std::memory_order_release);
	if (g_slot && Swap(g_slot, reinterpret_cast<void*>(&OpenHook), reinterpret_cast<void*>(g_native))) g_slot = nullptr;
}
}
