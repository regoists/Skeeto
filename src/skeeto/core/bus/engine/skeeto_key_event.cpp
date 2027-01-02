#include "bus/engine/skeeto_key_event.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"
#include "bus/skeeto_paint_thread.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"
#include "macro/skeeto_macro.h"
#include "menu/shell/skeeto_menu_input_runtime.h"

// IN_KeyEvent suppresses bindings only. Paint polls the physical menu keys.
// The chain is installed once and left in place, including during shutdown.
using InKeyEventFn = int(__fastcall*)(void*, void*, int, int, const char*);
static InKeyEventFn g_origInKeyEvent = nullptr;
static constexpr int kVmtInKeyEvent = 19;

static int __fastcall Hooked_InKeyEvent(void* self, void* edx, int eventcode, int keynum,
	const char* binding) {
	if (MenuOwnsKeyEvent(keynum, eventcode)) return 0;
	if (skmacro::KeyEvent(keynum, eventcode)) return 0;
	if (eventcode == 1 && keynum == 53) MenuNoteBoundBracket(binding);

	// Pass unhandled keys through when no valid predecessor was installed.
	if (!g_origInKeyEvent) return 1;
	const int result = g_origInKeyEvent(self, edx, eventcode, keynum, binding);
	// Only a forwarded F press may request a boost. The predecessor can open
	// or close a menu. Sample the final state and preserve its exact result.
	if (result && keynum == 16 && eventcode == 1 && !g_menuVisible
		&& g_cfBoostArmed.load(std::memory_order_acquire))
		g_cfBoostRequest.store(true, std::memory_order_release);
	return result;
}

void InstallClientKeyEventOnce() {
	static bool installed = false;
	if (installed) return;
	const DWORD paintThread = g_paintTid.load(std::memory_order_acquire);
	if (!paintThread || GetCurrentThreadId() != paintThread) return;

	// A rejected write retries at 1 Hz. A late client interface can still
	// attach on its first available Paint.
	static DWORD retryAt = 0;
	if (retryAt && (LONG)(GetTickCount() - retryAt) < 0) return;
	void* client = g_baseClient.load(std::memory_order_acquire);
	if (!client) {
		// Early Paint can precede the bootstrap publication. Keep a local
		// fallback for a denied write without publishing back to the worker.
		static void* fallback = nullptr;
		if (!fallback) fallback = GetIface("client.dll", "VClient016");
		if (!fallback) return;
		client = fallback;
	}
	void** vt = *(void***)client;
	if (!vt) return;
	void* hook = (void*)&Hooked_InKeyEvent;
	if (vt[kVmtInKeyEvent] == hook) {
		installed = true;
		return;
	}
	void* prev = nullptr;
	if (!VtProtectWrite(&vt[kVmtInKeyEvent], hook, &prev)) {
		if (!retryAt) Log("IN_KeyEvent hook deferred: vtable protection failed");
		retryAt = GetTickCount() + 1000u;
		return;
	}
	installed = true;
	if (!prev || prev == hook || !IsExec(prev)) {
		Log("IN_KeyEvent skip orig=%p — unhandled keys return 1", prev);
		return;
	}
	g_origInKeyEvent = (InKeyEventFn)prev;
	Log("IN_KeyEvent chained once orig=%p", prev);
}
