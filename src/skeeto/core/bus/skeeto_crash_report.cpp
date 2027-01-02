#include "bus/skeeto_crash_report.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/skeeto_runtime_log.h"
#include "shared/skeeto_runtime.h"

#include <Windows.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

static std::atomic<CrashSite> s_lastSite{CrashSite::Idle};

void CrashMark(CrashSite site) {
	s_lastSite.store(site, std::memory_order_relaxed);
}

static LPTOP_LEVEL_EXCEPTION_FILTER g_prevCrashFilter = nullptr;

static bool PtrInModule(void* addr, HMODULE mod) {
	if (!addr || !mod) return false;
	const auto base = (uintptr_t)mod;
	auto dos = (IMAGE_DOS_HEADER*)base;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
	auto nt = (IMAGE_NT_HEADERS*)(base + (DWORD)dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
	const auto p = (uintptr_t)addr;
	return p >= base && p < base + nt->OptionalHeader.SizeOfImage;
}

static bool CrashLooksLikeOurs(EXCEPTION_POINTERS* ep) {
	if (!ep || !ep->ExceptionRecord || !g_self) return false;
	if (PtrInModule(ep->ExceptionRecord->ExceptionAddress, g_self))
		return true;
	CONTEXT* ctx = ep->ContextRecord;
	if (!ctx) return false;
	if (PtrInModule((void*)(uintptr_t)ctx->Eip, g_self))
		return true;
	uintptr_t ebp = (uintptr_t)ctx->Ebp;
	for (int i = 0; i < 32; ++i) {
		if (ebp < 0x10000 || (ebp & 3)) break;
		// Never consume a stack guard while diagnosing a crash. Check both
		// words, then copy under SEH in case the mapping changes meanwhile.
		struct Frame { uintptr_t next, ret; } frame{};
		const void* address = reinterpret_cast<const void*>(ebp);
		if (!skmem::ReadableRange(address, sizeof(frame))
			|| !skmem::Copy(&frame, address, sizeof(frame))) break;
		if (PtrInModule(reinterpret_cast<void*>(frame.ret), g_self))
			return true;
		const uintptr_t next = frame.next;
		if (next <= ebp) break;
		ebp = next;
	}
	return false;
}

static const char* CrashSiteName(CrashSite site) {
	switch (site) {
	case CrashSite::Paint: return "HUD paint";
	case CrashSite::Event: return "game event";
	case CrashSite::LevelInit: return "map load";
	case CrashSite::Crosshair: return "crosshair";
	case CrashSite::Worker: return "worker tick";
	case CrashSite::Settings: return "settings";
	case CrashSite::Menu: return "menu";
	default: return "idle";
	}
}

static LONG WINAPI SkeetoCrashFilter(EXCEPTION_POINTERS* ep) {
	static volatile LONG s_in = 0;
	if (InterlockedCompareExchange(&s_in, 1, 0) != 0)
		return EXCEPTION_CONTINUE_SEARCH;
	const DWORD code = (ep && ep->ExceptionRecord) ? ep->ExceptionRecord->ExceptionCode : 0;
	const bool skip = (code == EXCEPTION_BREAKPOINT || code == EXCEPTION_SINGLE_STEP
		|| code == 0x40010006UL || code == 0x406D1388UL);
	const bool ours = !skip && CrashLooksLikeOurs(ep);
	// Limit reports for other modules, including when a previous handler
	// successfully resumes execution and another fault arrives later.
	static volatile LONG s_foreignLogged = 0;
	const bool foreign = !skip && !ours && DebugLogWanted() && code != 0xC00000FDu
		&& InterlockedIncrement(&s_foreignLogged) <= 3;
	if (ours || foreign) {
		void* at = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionAddress : nullptr;
		const uintptr_t base = (uintptr_t)g_self;
		const uintptr_t rva = (at && base && (uintptr_t)at >= base) ? ((uintptr_t)at - base) : 0;
		const DWORD tid = GetCurrentThreadId();
		const DWORD paintTid = g_paintTid.load(std::memory_order_relaxed);
		char tail[96];
		tail[0] = 0;
		if (foreign && at) {
			char mod[48] = "?";
			uintptr_t modOff = 0;
			HMODULE hm = nullptr;
			if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
					(LPCSTR)at, &hm) && hm) {
				char path[MAX_PATH];
				path[0] = 0;
				const DWORD n = GetModuleFileNameA(hm, path, MAX_PATH);
				path[MAX_PATH - 1] = 0;
				if (n) {
					const char* leaf = strrchr(path, '\\');
					strncpy_s(mod, leaf ? leaf + 1 : path, _TRUNCATE);
				}
				modOff = (uintptr_t)at - (uintptr_t)hm;
			}
			sprintf_s(tail, " foreign=%s+0x%X", mod, (unsigned)modOff);
		}
		Log("crash filter code=0x%08X tid=%lu paintTid=%lu gameThread=%d at=%p rva=+0x%X bc=%s%s",
			code, (unsigned long)tid, (unsigned long)paintTid,
			(paintTid && tid == paintTid) ? 1 : 0,
			at, (unsigned)rva, CrashSiteName(s_lastSite.load(std::memory_order_relaxed)),
			tail);
		LogFlushPending();
	}
	const LONG result = g_prevCrashFilter ? g_prevCrashFilter(ep) : EXCEPTION_CONTINUE_SEARCH;
	InterlockedExchange(&s_in, 0);
	return result;
}

void CrashInstallFilter() {
	static bool s_done = false;
	if (s_done) return;
	s_done = true;
	g_prevCrashFilter = SetUnhandledExceptionFilter(&SkeetoCrashFilter);
	Log("crash filter installed prev=%p", (void*)g_prevCrashFilter);
}
