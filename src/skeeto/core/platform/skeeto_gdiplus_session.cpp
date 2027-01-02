#include "platform/skeeto_gdiplus_session.h"
#include "shared/skeeto_runtime.h"

#include <atomic>
#include <gdiplus.h>

static ULONG_PTR g_gdiplusToken = 0;
static std::atomic_bool g_gdiplusOk{false};
static SRWLOCK g_gdiplusLock = SRWLOCK_INIT;

void GdiPlusInit() {
	if (g_gdiplusOk) return;
	AcquireSRWLockExclusive(&g_gdiplusLock);
	if (!g_gdiplusOk && g_run.load(std::memory_order_acquire)) {
		Gdiplus::GdiplusStartupInput in;
		g_gdiplusOk = (Gdiplus::GdiplusStartup(&g_gdiplusToken, &in, nullptr) == Gdiplus::Ok);
		Log("xhair gdiplus=%d", g_gdiplusOk ? 1 : 0);
	}
	ReleaseSRWLockExclusive(&g_gdiplusLock);
}

GdiPlusBorrow::GdiPlusBorrow() {
	AcquireSRWLockShared(&g_gdiplusLock);
	live = g_run.load(std::memory_order_acquire) && g_gdiplusOk.load();
}

GdiPlusBorrow::~GdiPlusBorrow() {
	ReleaseSRWLockShared(&g_gdiplusLock);
}

bool GdiPlusReady() {
	return g_gdiplusOk.load();
}

void GdiPlusShutdown() {
	AcquireSRWLockExclusive(&g_gdiplusLock);
	if (g_gdiplusOk) {
		Gdiplus::GdiplusShutdown(g_gdiplusToken);
		g_gdiplusOk = false;
		g_gdiplusToken = 0;
	}
	ReleaseSRWLockExclusive(&g_gdiplusLock);
}
