#include "hud/ammo/skeeto_overlay_ui.h"
#include "bus/skeeto_ui_worker.h"
#include "shared/skeeto_runtime.h"

#include "hud/ammo/skeeto_overlay_frame.h"
#include "hud/ammo/skeeto_overlay_render.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "platform/skeeto_gdiplus_session.h"
#include "view/skeeto_xhair_window.h"

#include <mutex>
#include <optional>

static constexpr UINT WM_OVERLAY_SYNC = WM_APP + 21;
// Start and join own the handle. Only the queue owner publishes a usable ID.
static std::mutex g_overlayUiLifecycle;
static HANDLE g_overlayUiThread = nullptr;
static std::atomic<DWORD> g_overlayUiTid{0};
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
	// Before this point there is no queue to wake. The initial apply below reads
	// the latest visibility and HUD snapshot, including changes made during startup.
	g_overlayUiTid.store(GetCurrentThreadId(), std::memory_order_release);
	OverlayUiDisableIme();
	GdiPlusInit();
	g_hudLayerCanDraw.store(GdiPlusReady(), std::memory_order_release);
	Log("xhair ui thread start tid=%lu", GetCurrentThreadId());
	OverlayUiApplyHostState();
	MSG msg{};
	while (ClientUiNextMessage(&msg, g_overlayUiRun)) {
		if (msg.message == WM_OVERLAY_SYNC) {
			InterlockedExchange(&g_hudLayerSyncPending, 0);
			OverlayUiApplyHostState();
			continue;
		}
		if (HudLayerConsumeRenderRetry(msg)) {
			if (GdiPlusReady()) {
				g_hudLayerCanDraw.store(true, std::memory_order_release);
				OverlayUiApplyHostState();
			}
			continue;
		}
		if (XhairWindowConsumeRetry(msg)) {
			OverlayUiApplyHostState();
			continue;
		}
		DispatchMessageW(&msg);
	}
	g_overlayUiTid.store(0, std::memory_order_release);
	HudLayerCancelRenderRetry();
	XhairUiDestroyWindow("ui thread exit");
	OverlayUiDestroyHud();
	HudLayerReleaseFont();
	g_hudLayerCanDraw.store(false, std::memory_order_release);
	GdiPlusShutdown();
	Log("xhair ui thread exit");
	g_overlayUiRun.store(false, std::memory_order_release);
	return 0;
}

void OverlayUiPostSync() {
	const DWORD tid = g_overlayUiTid.load(std::memory_order_acquire);
	if (tid)
		PostThreadMessageW(tid, WM_OVERLAY_SYNC, 0, 0);
}

void OverlayUiPostHudSync() {
	const DWORD tid = g_overlayUiTid.load(std::memory_order_acquire);
	if (!tid || InterlockedCompareExchange(&g_hudLayerSyncPending, 1, 0) != 0) return;
	if (!PostThreadMessageW(tid, WM_OVERLAY_SYNC, 0, 0))
		InterlockedExchange(&g_hudLayerSyncPending, 0);
}

static void OverlayUiReleaseJoinedThread() {
	CloseHandle(g_overlayUiThread);
	g_overlayUiThread = nullptr;
	InterlockedExchange(&g_hudLayerSyncPending, 0);
}

void OverlayUiTryStart(DWORD now) {
	if (g_overlayUiRun.load(std::memory_order_acquire)) return;
	// Paint must not wait for queue/GDI initialization or a worker's shutdown join.
	const std::unique_lock<std::mutex> lock(g_overlayUiLifecycle, std::try_to_lock);
	if (!lock || g_overlayUiRun.load(std::memory_order_acquire)) return;

	// A tick of zero is valid. Count elapsed time across wrap, even after a long pause.
	static std::optional<DWORD> failedAt;
	if (failedAt && now - *failedAt < 5000u) return;
	const bool retrying = failedAt.has_value();
	failedAt = now;
	if (!ClientUiCanStart()) return;
	if (g_overlayUiThread) {
		// A failed loop may have withdrawn its queue just before the thread exits.
		// Pay the cooldown once, even if we can only reap it on the retry.
		if (WaitForSingleObject(g_overlayUiThread, 0) != WAIT_OBJECT_0) return;
		OverlayUiReleaseJoinedThread();
		if (!retrying) return;
	}
	g_overlayUiRun.store(true, std::memory_order_release);
	g_overlayUiThread = CreateThread(nullptr, 0, OverlayUiThread, nullptr, 0, nullptr);
	if (!g_overlayUiThread) {
		g_overlayUiRun.store(false, std::memory_order_release);
		Log("xhair ERROR: ui thread create failed err=%lu", GetLastError());
		return;
	}
	failedAt.reset();
}

bool OverlayUiHasThread() {
	return g_overlayUiTid.load(std::memory_order_acquire) != 0;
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

void OverlayUiPresentHud(const HudLayerSnapshot& frame, const std::atomic_bool& wantShown) {
	HudLayerPresent(frame, wantShown, g_hudLayerCanDraw);
}

void OverlayUiShutdown() {
	const std::lock_guard<std::mutex> lock(g_overlayUiLifecycle);
	g_overlayUiRun.store(false, std::memory_order_relaxed);
	const DWORD tid = g_overlayUiTid.load(std::memory_order_relaxed);
	if (tid)
		PostThreadMessageW(tid, WM_QUIT, 0, 0);
	if (g_overlayUiThread) {
		g_overlayUiShutdownWait = WaitForSingleObject(g_overlayUiThread, 1000);
		if (g_overlayUiShutdownWait != WAIT_OBJECT_0) {
			Log("xhair shutdown: UI owner not finished wait=%lu", g_overlayUiShutdownWait.load());
			return; // The owner still owns its HWND/fonts/GDI+, including on timeout.
		}
		OverlayUiReleaseJoinedThread();
	}
	XhairWindowResetAfterJoin();
	GdiPlusShutdown(); // Also covers Surface-only crosshairs with no UI thread.
	// Windows and drawing resources were released by the UI owner thread.
}
