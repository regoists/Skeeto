#include "skeeto_overlay_ui.h"

#include "skeeto_engine_helpers.h"
#include "skeeto_overlay_frame.h"
#include "skeeto_overlay_render.h"
#include "skeeto_overlay_window.h"
#include "skeeto_xhair_window.h"

static constexpr UINT WM_OVERLAY_SYNC = WM_APP + 21;
static HANDLE g_overlayUiThread = nullptr;
static DWORD g_overlayUiTid = 0;
static HANDLE g_overlayUiReady = nullptr;
static std::atomic_bool g_overlayUiRun{ false };
static std::atomic_bool g_hudLayerCanDraw{ false };
static volatile LONG g_hudLayerSyncPending = 0;
static std::atomic<DWORD> g_overlayUiShutdownWait{WAIT_OBJECT_0};

static void OverlayUiDisableIme() {
	HMODULE imm = GetModuleHandleW(L"imm32.dll");
	if (!imm)
		imm = LoadLibraryW(L"imm32.dll");
	if (!imm)
		return;
	using Fn = BOOL(WINAPI*)(DWORD);
	auto fn = (Fn)GetProcAddress(imm, "ImmDisableIME");
	if (fn)
		fn(0);
}

void OverlayUiDestroyHud() {
	HudLayerDestroyPresentation();
	HudLayerMarkUiInactive();
}

static DWORD WINAPI OverlayUiThread(void*) {
	MSG boot{};
	PeekMessageW(&boot, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
	OverlayUiDisableIme();
	XhairGdiplusInit();
	g_hudLayerCanDraw.store(XhairGdiplusReady(), std::memory_order_release);
	if (g_overlayUiReady)
		SetEvent(g_overlayUiReady);
	Log("xhair ui thread start tid=%lu", GetCurrentThreadId());
	OverlayUiApplyHostState();
	MSG msg{};
	while (ClientUiNextMessage(&msg, g_overlayUiRun)) {
		if (HudLayerConsumeRenderRetry(msg)) {
			if (XhairGdiplusReady()) {
				g_hudLayerCanDraw.store(true, std::memory_order_release);
				OverlayUiApplyHostState();
			}
			continue;
		}
		if (msg.message == WM_OVERLAY_SYNC) {
			InterlockedExchange(&g_hudLayerSyncPending, 0);
			OverlayUiApplyHostState();
			continue;
		}
		DispatchMessageW(&msg);
	}
	HudLayerCancelRenderRetry();
	XhairWindowFinish();
	OverlayUiDestroyHud();
	HudLayerReleaseFont();
	g_hudLayerCanDraw.store(false, std::memory_order_release);
	XhairGdiplusShutdown();
	Log("xhair ui thread exit");
	return 0;
}

void OverlayUiPostSync() {
	if (g_overlayUiTid)
		PostThreadMessageW(g_overlayUiTid, WM_OVERLAY_SYNC, 0, 0);
}

void OverlayUiPostHudSync() {
	if (!g_overlayUiTid || InterlockedCompareExchange(&g_hudLayerSyncPending, 1, 0) != 0) return;
	if (!PostThreadMessageW(g_overlayUiTid, WM_OVERLAY_SYNC, 0, 0))
		InterlockedExchange(&g_hudLayerSyncPending, 0);
}

bool OverlayUiStart() {
	if (!g_run.load(std::memory_order_acquire) || !g_clientUiStopEvent) return false;
	if (g_overlayUiThread && g_overlayUiRun.load(std::memory_order_relaxed))
		return true;
	g_overlayUiRun.store(true, std::memory_order_relaxed);
	if (!g_overlayUiReady)
		g_overlayUiReady = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	if (g_overlayUiReady)
		ResetEvent(g_overlayUiReady);
	g_overlayUiThread = CreateThread(nullptr, 0, OverlayUiThread, nullptr, 0, &g_overlayUiTid);
	if (!g_overlayUiThread) {
		g_overlayUiRun.store(false, std::memory_order_relaxed);
		g_overlayUiTid = 0;
		Log("xhair ERROR: ui thread create failed err=%lu", GetLastError());
		return false;
	}
	return true;
}

bool OverlayUiStartAndWait() {
	if (!OverlayUiStart()) return false;
	if (g_overlayUiReady)
		WaitForSingleObject(g_overlayUiReady, 2000);
	return true;
}

bool OverlayUiHasThread() {
	return g_overlayUiTid != 0;
}

bool OverlayUiRunning() {
	return g_overlayUiRun.load(std::memory_order_relaxed);
}

bool OverlayUiCanDraw() {
	return g_hudLayerCanDraw.load(std::memory_order_acquire);
}

DWORD OverlayUiLastShutdownWait() {
	return g_overlayUiShutdownWait.load();
}

void OverlayUiPresentHud(const HudLayerSnapshot& frame, HWND& gameWindow, HWND (*findGameWindow)(),
	const std::atomic_bool& wantShown) {
	HudLayerPresent(frame, gameWindow, findGameWindow, wantShown, g_hudLayerCanDraw);
}

void OverlayUiShutdown() {
	g_overlayUiRun.store(false, std::memory_order_relaxed);
	if (g_overlayUiTid)
		PostThreadMessageW(g_overlayUiTid, WM_QUIT, 0, 0);
	if (g_overlayUiThread) {
		g_overlayUiShutdownWait = WaitForSingleObject(g_overlayUiThread, 1000);
		if (g_overlayUiShutdownWait != WAIT_OBJECT_0) {
			Log("xhair shutdown: UI owner not finished wait=%lu", g_overlayUiShutdownWait.load());
			return; // The owner still owns its HWND/fonts/GDI+, including on timeout.
		}
		CloseHandle(g_overlayUiThread);
		g_overlayUiThread = nullptr;
	}
	g_overlayUiTid = 0;
	XhairWindowResetAfterJoin();
	XhairGdiplusShutdown(); // Also covers Surface-only crosshairs with no UI thread.
	// Windows and drawing resources were released by the UI owner thread.
}
