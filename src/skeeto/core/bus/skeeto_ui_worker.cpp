#include "bus/skeeto_ui_worker.h"
#include "shared/skeeto_runtime.h"

// One process-lifetime event, published once before installing any client hooks.
// Detach can signal it without waiting or invalidating either owner's handle.
static std::atomic<HANDLE> s_stopEvent{nullptr};
static_assert(std::atomic<HANDLE>::is_always_lock_free);
std::atomic<unsigned> g_clientUiWaitFaults{0};

void ClientUiPrepareStopEvent() {
	HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	if (!stop) ++g_clientUiWaitFaults;
	s_stopEvent.store(stop, std::memory_order_release);
}

void ClientUiSignalStop() {
	if (HANDLE stop = s_stopEvent.load(std::memory_order_acquire)) SetEvent(stop);
}

bool ClientUiCanStart() {
	return g_run.load(std::memory_order_acquire) && s_stopEvent.load(std::memory_order_acquire);
}

bool ClientUiNextMessage(MSG* msg, const std::atomic_bool& running) {
	const HANDLE stop = s_stopEvent.load(std::memory_order_acquire);
	while (g_run.load(std::memory_order_acquire) && running.load(std::memory_order_acquire)) {
		if (PeekMessageW(msg, nullptr, 0, 0, PM_REMOVE)) return msg->message != WM_QUIT;
		const DWORD wait = MsgWaitForMultipleObjects(1, &stop, FALSE, INFINITE, QS_ALLINPUT);
		if (wait == WAIT_OBJECT_0) return false;
		if (wait != WAIT_OBJECT_0 + 1) { ++g_clientUiWaitFaults; return false; }
	}
	return false;
}
