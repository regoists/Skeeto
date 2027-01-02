#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>

// Exercise the installed callback directly. No exception handler is installed
// in the process and the predecessor never handles a real OS exception.
static LPTOP_LEVEL_EXCEPTION_FILTER callback = nullptr;
static int installs, forwards, flushes;
static bool reenter = false, verbose = false;
static char line[512]{};
static LONG WINAPI Previous(EXCEPTION_POINTERS* ep) {
	++forwards;
	if (reenter) {
		reenter = false;
		assert(callback(ep) == EXCEPTION_CONTINUE_SEARCH);
	}
	return EXCEPTION_CONTINUE_EXECUTION;
}
static LPTOP_LEVEL_EXCEPTION_FILTER WINAPI Capture(LPTOP_LEVEL_EXCEPTION_FILTER filter) {
	++installs;
	callback = filter;
	return Previous;
}

HMODULE g_self = GetModuleHandleW(nullptr);
std::atomic<DWORD> g_paintTid{GetCurrentThreadId()};
bool DebugLogWanted() { return verbose; }
void Log(const char* fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(line, sizeof(line), fmt, ap);
	va_end(ap);
}
void LogFlushPending() { ++flushes; }

#define SetUnhandledExceptionFilter Capture
#include "bus/skeeto_crash_report.cpp"
#undef SetUnhandledExceptionFilter

static int CheckFrame(EXCEPTION_POINTERS* ep) {
	__try { return CrashLooksLikeOurs(ep) ? 1 : 0; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}

int main() {
	EXCEPTION_RECORD record{};
	CONTEXT context{};
	EXCEPTION_POINTERS ep{&record, &context};
	record.ExceptionCode = EXCEPTION_ACCESS_VIOLATION;
	record.ExceptionAddress = &record;
	assert(CheckFrame(&ep) == 0);
	record.ExceptionAddress = &main;
	assert(CheckFrame(&ep) == 1);
	record.ExceptionAddress = &record;
	context.Eip = (DWORD)&main;
	assert(CheckFrame(&ep) == 1);
	context.Eip = 0;

	SYSTEM_INFO system{};
	GetSystemInfo(&system);
	const size_t page = system.dwPageSize;
	auto* pages = static_cast<unsigned char*>(VirtualAlloc(nullptr, 2 * page,
		MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	assert(pages);
	DWORD old = 0;
	assert(VirtualProtect(pages + page, page, PAGE_NOACCESS, &old));
	context.Ebp = (DWORD)(pages + page - sizeof(uintptr_t));
	const int split = CheckFrame(&ep);
	context.Ebp = (DWORD)(pages + page);
	const int inaccessible = CheckFrame(&ep);
	assert(VirtualProtect(pages + page, page, PAGE_READWRITE | PAGE_GUARD, &old));
	const int guard = CheckFrame(&ep);
	MEMORY_BASIC_INFORMATION info{};
	assert(VirtualQuery(pages + page, &info, sizeof(info)));
	const bool kept = (info.Protect & PAGE_GUARD) != 0;
	assert(VirtualFree(pages, 0, MEM_RELEASE));

	uintptr_t frames[33][2]{};
	for (int i = 0; i < 32; ++i) frames[i][0] = (uintptr_t)&frames[i+1];
	context.Ebp = (DWORD)frames;
	frames[32][1] = (uintptr_t)&main;
	assert(CheckFrame(&ep) == 0);
	frames[31][1] = (uintptr_t)&main;
	assert(CheckFrame(&ep) == 1);
	frames[0][0] = (uintptr_t)frames;
	assert(CheckFrame(&ep) == 0);
	context.Ebp = 0;

	CrashInstallFilter();
	CrashInstallFilter();
	assert(installs == 1 && callback);
	reenter = true;
	record.ExceptionCode = EXCEPTION_BREAKPOINT;
	const LONG first = callback(&ep);
	assert(forwards == 1 && flushes == 0);
	record.ExceptionCode = EXCEPTION_ACCESS_VIOLATION;
	record.ExceptionAddress = &main;
	CrashMark(CrashSite::Crosshair);
	const LONG second = callback(&ep);
	printf("frames split=%d inaccessible=%d guarded=%d guard_kept=%d chained=%d logs=%d\n",
		split, inaccessible, guard, kept, forwards, flushes);
	if (split || inaccessible || guard || !kept || forwards != 2 || flushes != 1) return 10;
	assert(first == EXCEPTION_CONTINUE_EXECUTION && second == EXCEPTION_CONTINUE_EXECUTION);
	assert(std::strstr(line, "bc=crosshair") && std::strstr(line, "gameThread=1"));
	record.ExceptionAddress = &record;
	assert(callback(&ep) == EXCEPTION_CONTINUE_EXECUTION && flushes == 1);
	verbose = true;
	record.ExceptionCode = EXCEPTION_STACK_OVERFLOW;
	assert(callback(&ep) == EXCEPTION_CONTINUE_EXECUTION && flushes == 1);
	record.ExceptionCode = EXCEPTION_ACCESS_VIOLATION;
	for (int i = 0; i < 5; ++i) assert(callback(&ep) == EXCEPTION_CONTINUE_EXECUTION);
	assert(flushes == 4 && forwards == 9);
	CrashMark(CrashSite::Menu);
	record.ExceptionAddress = &main;
	assert(callback(&ep) == EXCEPTION_CONTINUE_EXECUTION && flushes == 5);
	assert(std::strstr(line, "bc=menu"));
	puts("PASS bounded crash reports, recursive entry, predecessor chain and log limit");
}
