#include "platform/skeeto_inline_edit.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/skeeto_paint_snapshot.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "macro/skeeto_macro.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_binding.h"
#include "bus/commands/skeeto_skcmd_register.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_input_bus_externs.h"
#include "bus/skeeto_game_window.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_shell_pages.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "settings/skeeto_nativeui_settings.h"
#include "nativeui/skeeto_nativeui_game_menu.h"
#include "ui_main/skeeto_mainui_paint_state.h"
#include "ui_main/skeeto_mainui_services.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "navigation/skeeto_navigation.h"
#include "view/skeeto_viewmodel_runtime.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/pages/skeeto_navigation_menu.h"
#include "menu/pages/skeeto_supply_radar_menu.h"
#include "menu/shell/skeeto_radar_input.h"
#include "menu/pages/skeeto_skeeto_script_menu.h"
#include "menu/pages/skeeto_plugins_menu_runtime.h"
#include <cstring>

bool g_menuVisible = false;
bool g_menuParked = false;
MenuBracketBinding g_menuBinding{};

void MenuBracketBinding::QueueDefault() {
	force = true;
	defaultDone = false;
	pending = true;
}

void MenuBracketBinding::ToggleForce() {
	if (force) {
		force = false;
		defaultDone = true;
		pending = false;
	} else {
		QueueDefault();
	}
	SaveSettings();
}

void MenuBracketBinding::ApplyDefault() {
	if (!TryIssueDefaultMenuBind()) return;
	defaultDone = true;
	pending = false;
	SaveSettings();
	Log("menu: first-run bind [ \"skeeto_menu\"");
}

static DWORD g_menuIgnoreOpenUntil = 0;
static DWORD g_menuCmdStamp = 0;

// When force-bind is disabled, a user may still bind `[` to skeeto_menu. The
// normal engine command path handles that binding; this timestamp is only a
// deferred fallback for builds where IN_KeyEvent reports the binding but the
// command callback is skipped by another input hook.
static std::atomic<DWORD> g_menuBracketPendingAt{ 0 };

static std::atomic_bool g_menuHoldReset{true};

void MenuCancelHudHold() {
	g_menuHoldReset.store(true, std::memory_order_release);
}

// The window can lose and regain focus between Paint calls. Latch that
// cancellation without accessing the menu, its return stack, or engine state.
void MenuWatchFocus(HWND game) {
	if (!g_menuHoldReset.load(std::memory_order_relaxed) && GetForegroundWindow() != game)
		MenuCancelHudHold();
}

static int g_menuChoiceDigit = 0;
void MenuClearChoice() { g_menuChoiceDigit = 0; }
static int g_menuChoicePage = 0, g_menuChoiceSub = 0;

int MenuChoiceDigit() {
	return g_menuChoicePage == g_menuPage && g_menuChoiceSub == g_menuSub ? g_menuChoiceDigit : 0;
}
bool MenuSelectChoice(int digit) {
	g_menuChoiceDigit = digit;
	g_menuChoicePage = g_menuPage;
	g_menuChoiceSub = g_menuSub;
	EngClientCmd("play buttons/button14");
	return true;
}

static bool MenuEatsButtonCode(int keynum) {
	// Only menu-relevant keys. Never WASD.
	if (g_menuPage == kMenuPagePluginPage && keynum == 28) return true; // R refresh owns this key only on the plugin page.
	if (keynum >= 1 && keynum <= 10) return true;   // KEY_0 .. KEY_9
	if (keynum >= 37 && keynum <= 46) return true;  // KEY_PAD_0 .. KEY_PAD_9
	if (keynum == 49 || keynum == 50) return true;  // pad minus / plus
	if (keynum == 62 || keynum == 63) return true;  // KEY_MINUS / KEY_EQUAL
	if (keynum == 70) return true;                  // KEY_ESCAPE
	if (keynum == 53 && g_menuBinding.force) return true; // KEY_LBRACKET `[`
	if (keynum >= 88 && keynum <= 91) return true;  // arrows (page / HUD nudge)
	return false;
}

bool MenuOwnsKeyEvent(int keynum, int eventcode) {
	// Source keys.cpp FilterKey routes releases to the owner. An engine
	// binding that handled down keeps its release (slot1, +commands, ...).
	// Classify each new down afresh and remember only menu-owned releases.
	static bool ownedPresses[92]{}; // KEY_RIGHT is 91.
	if ((unsigned)keynum >= _countof(ownedPresses)) return false;
	bool& owned = ownedPresses[keynum];
	if (eventcode == 0) {
		const bool wasOwned = owned;
		owned = false;
		return wasOwned;
	}
	if (eventcode != 1) return false;

	bool wants = false;
	if (g_menuVisible && !g_menuParked) {
		wants = MenuEatsButtonCode(keynum);
		if (g_menuPage == kMenuPageFeedbackPicker) {
			switch (keynum - 11 + 'A') { // KEY_A = 11
			case 'C': case 'F': case 'V': wants = true; break;
			}
		}
	}
	if (!wants && skeeto_nav::Editing())
		wants = (keynum >= 88 && keynum <= 91)
			|| (!skeeto_nav::WorldHudEditing() && (keynum == 12 || keynum == 29));
	if (!wants && skeeto_nav::RadarEditing())
		wants = (keynum >= 88 && keynum <= 91)
			|| keynum == 49 || keynum == 50 || keynum == 62 || keynum == 63
			|| keynum == 64 || keynum == 70 || keynum == 67 || keynum == 28;
	owned = wants;
	return wants;
}

void MenuNoteBoundBracket(const char* binding) {
	if (!g_menuBinding.force && binding && _stricmp(binding, "skeeto_menu") == 0)
		g_menuBracketPendingAt.store(GetTickCount(), std::memory_order_release);
}

static void MenuOnVk(DWORD vk) {
	if (!g_menuVisible || g_menuParked || skedit::Active()) return;
	if(vk=='R' && g_menuPage==kMenuPagePluginPage){PluginMenuRefresh();return;}
	if (vk == VK_ESCAPE) {
		MenuToggle();
		return;
	}
	if (vk == VK_OEM_4) {
		if (!g_menuBinding.force) return;
		if (GetTickCount() < g_menuIgnoreOpenUntil) return;
		MenuToggle();
		return;
	}
	if (vk == VK_OEM_MINUS || vk == VK_SUBTRACT) {
		MenuRouteAdjust(-1);
		return;
	}
	if (vk == VK_OEM_PLUS || vk == VK_ADD) {
		MenuRouteAdjust(1);
		return;
	}
	if (vk >= '0' && vk <= '9')
		MenuProcessKey((int)(vk - '0'));
	else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
		MenuProcessKey((int)(vk - VK_NUMPAD0));
}

void MenuForceClose() {
	MenuCancelHudHold();
	MenuDiscoveryCancelInput();
	MenuReturnReset();
	if (!g_menuVisible && !g_menuParked) return;
	g_menuVisible = false;
	g_menuParked = false;
	MenuNavigate(kMenuPageRoot);
	g_menuIgnoreOpenUntil = GetTickCount() + 300;
	Log("necola-dlc menu force-close (left game / main menu)");
}

static void MenuStartAtPage(int target) {
	MenuReturnReset();
	g_menuVisible = true;
	MenuNavigate(target);
}

void MenuOpenFromChat(int target) {
	MenuStartAtPage(target);
	EngClientCmd("play buttons/button14");
}

static void MenuRequestPage(int target, bool toggle) {
	g_menuChoiceDigit = 0;
	MenuDiscoveryCancelInput();
	g_menuCmdStamp = GetTickCount();
	if (g_menuVisible && (toggle || g_menuPage == target)) {
		MenuReturnReset();
		g_menuVisible = false;
		g_menuIgnoreOpenUntil = GetTickCount() + 300;
		Log("necola-dlc menu close page=%d", g_menuPage);
		if (g_engine && EngInGame())
			EngClientCmd("play buttons/button11");
		g_menuParked = false;
		return;
	}
	if (!g_engine || (!(EngConnected() && EngInGame())
		&& !g_mainUiInputReady.load(std::memory_order_acquire))) return;
	if (!SkeetoFeaturesOn()) return;
	if (GetTickCount() < g_menuIgnoreOpenUntil) return;
	MenuStartAtPage(target);
	g_menuIgnoreOpenUntil = GetTickCount() + 200;
	Log("necola-dlc menu open page=%d", target);
	EngClientCmd("play buttons/button14");
	g_menuParked = false;
}

void MenuToggle() {
	MenuRequestPage(kMenuPageRoot, true);
}

// A real binding consumes the fallback even if the menu is cooling down.
// Stamp before cancelling a live edit can re-enter window handling. The
// request timestamps again once the edit has actually been released.
void MenuToggleFromCommand() {
	g_menuBracketPendingAt.store(0, std::memory_order_release);
	if (GetTickCount() < g_menuIgnoreOpenUntil) return;
	g_menuCmdStamp = GetTickCount();
	MenuToggle();
}

// Direct commands switch pages, or close the menu when already on the target.
void MenuOpenPage(int target) {
	g_menuBracketPendingAt.store(0, std::memory_order_release);
	g_menuCmdStamp = GetTickCount();
	MenuRequestPage(target, false);
}

static void MenuProcessKeyImpl(int digit) {
	if (!g_menuVisible) return;
	// Paging arrows are handled in MenuPollPaintKeys; this path only carries number choices.
	MenuRouteKey(digit);
}
void MenuProcessKey(int digit) {
	MenuReturnApplyPending();
	if (!g_menuVisible) {
		MenuReturnReset();
		return;
	}
	if (g_menuParked) return;
	const bool deselect = digit != 0 && digit == MenuChoiceDigit();
	g_menuChoiceDigit = 0;
	if (deselect) {
		EngClientCmd("play buttons/button14");
		return;
	}
	const int parentPage = g_menuPage;
	const int parentSub = g_menuSub;
	const int parentNavSelection = g_navMenuSel;
	const int parentRadarSelection = RadarMenuSelectionForReturn();
	const int parentAnchor = MenuDiscoveryAnchor();
	if (digit == 0 && MenuReturnDepth() > 0 && !MenuPositionEditing()) {
		const MenuReturnFrame* peek = MenuReturnStackSlot(MenuReturnDepth() - 1);
		if (peek && peek->childPage == parentPage && peek->parentPage == kMenuPageSearch)
			MenuNavigate(peek->parentPage);
		else MenuProcessKeyImpl(digit);
	} else MenuProcessKeyImpl(digit);
	MenuReturnApplyPending();
	if (!g_menuVisible || g_menuParked) {
		MenuReturnReset();
		return;
	}
	const int childPage = g_menuPage;
	if (childPage == parentPage) return;
	// A picker can finish by navigating straight back to its caller. Consume
	// that exact frame once. Search links can intentionally start a new query.
	const auto* top = MenuReturnStackSlot(MenuReturnDepth() - 1);
	const bool selected = top && top->childPage == parentPage && top->parentPage == childPage
		&& parentPage != kMenuPageSearch && childPage != kMenuPageSearch;
	if (digit == 0 || selected) {
		if (MenuReturnDepth() == 0 && childPage == kMenuPageRoot) {
			const int sub = MenuShellRootSubForTargetPage(parentPage);
			if (sub >= 0) MenuNavigate(kMenuPageRoot, sub);
		}
		if (MenuReturnDepth() > 0) {
			const MenuReturnFrame* slot = MenuReturnStackSlot(MenuReturnDepth() - 1);
			if (slot && slot->childPage == parentPage) {
				const MenuReturnFrame frame = *slot;
				MenuReturnSetDepth(MenuReturnDepth() - 1);
				MenuDiscoveryRestore(frame);
			} else {
				MenuReturnReset();
			}
		}
		return;
	}
	if (MenuReturnDepth() < kMenuReturnStackCapacity) {
		MenuReturnFrame* frame = MenuReturnStackSlot(MenuReturnDepth());
		if (frame) {
			*frame = {parentPage, parentSub, parentNavSelection, parentRadarSelection, childPage, parentAnchor, {}};
			if (parentPage == kMenuPageSearch)
				MenuDiscoveryCopyQuery(frame->discoveryQuery, _countof(frame->discoveryQuery));
			MenuReturnSetDepth(MenuReturnDepth() + 1);
		}
	} else {
		MenuReturnReset();
	}
}

// A cancelled new search follows the same Back action as digit 0, even
// while a native dialog owns focus. Resume normal input only on focus gain.
void MenuReturnFromSearch() {
	const bool parked = g_menuParked;
	g_menuParked = false;
	MenuProcessKey(0);
	g_menuParked = parked;
}

// </> 翻页：仅多子页页生效（HUD 编辑页方向键留给挪 HUD，不会进这里）
static void MenuSubTurn(int delta) {
	const int n = MenuPageSubCount(g_menuPage);
	if (n <= 1) return;
	MenuNavigate(g_menuPage, (g_menuSub + delta + n) % n);
	EngClientCmd("play buttons/button14");
	Log("menu: page=%d sub=%d/%d", g_menuPage, g_menuSub, n);
}

static bool MenuKeyEdge(int vk, bool* prev) {
	const bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
	const bool fire = down && !*prev;
	*prev = down;
	return fire;
}

// Menu keys: Paint GetAsyncKeyState edges for UI (physical 0–9 / numpad / Esc / -/=).
// IN_KeyEvent suppresses the binding for each press the menu owns,
// including its release after menu exit. It does not replace this poll.
// Direction keys nudge HUD; do not touch WASD.
void MenuPollPaintKeys() {
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) {
		RadarCancelEditRequest(); return;
	}
	if (!g_paintInGame.load(std::memory_order_relaxed)) RadarCancelEditRequest();
	if (!g_paintInGame.load(std::memory_order_relaxed)
		&& !g_mainUiInputReady.load(std::memory_order_acquire)) return;
	const HWND game = ResolveGameWindow();
	HWND fg = GetForegroundWindow();
	if (!fg || fg != game) {
		RadarCancelEditRequest();
		MenuCancelHudHold();
		if (skeeto_nav::RadarEditing()) skeeto_nav::RadarEndEdit();
		if (skeeto_nav::Editing()) {
			skeeto_nav::EndEdit();
			RequestDeferredSettingsSave(GetTickCount() + 400u);
		}
		return;
	}

	RadarPumpEditRequest();
	static bool radarWasEditing = false;
	static bool confirm = false, cancel = false, chat = false, teamChat = false, console = false, bracket = false;
	if (skeeto_nav::RadarEditing()) {
		if (!radarWasEditing) {
			confirm = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;
			cancel = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
			chat = (GetAsyncKeyState('Y') & 0x8000) != 0;
			teamChat = (GetAsyncKeyState('U') & 0x8000) != 0;
			console = (GetAsyncKeyState(VK_OEM_3) & 0x8000) != 0;
			bracket = (GetAsyncKeyState(VK_OEM_4) & 0x8000) != 0;
			radarWasEditing = true;
		}
		if (g_menuVisible || g_paintGameUiVisible.load(std::memory_order_relaxed)
			|| HudCustomHidden() || !g_paintInGame.load(std::memory_order_relaxed)) {
			skeeto_nav::RadarEndEdit(); return;
		}
		static const unsigned editKeys[] = {VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_SHIFT,VK_OEM_MINUS,VK_OEM_PLUS,VK_SUBTRACT,VK_ADD,'R',VK_TAB};
		for (unsigned key : editKeys)
			skeeto_nav::RadarEditKey(key, (GetAsyncKeyState((int)key) & 0x8000) != 0);
		// Edits are saved as they happen; these keys only close the editor.
		const bool confirmEdge = MenuKeyEdge(VK_RETURN, &confirm);
		const bool cancelEdge = MenuKeyEdge(VK_ESCAPE, &cancel) || MenuKeyEdge('Y', &chat)
			|| MenuKeyEdge('U', &teamChat) || MenuKeyEdge(VK_OEM_3, &console)
			|| (g_menuBinding.force && MenuKeyEdge(VK_OEM_4, &bracket));
		if (confirmEdge || cancelEdge) skeeto_nav::RadarEndEdit();
		return;
	}
	radarWasEditing = false;
	if (skeeto_nav::Editing()) {
		static const unsigned editKeys[] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, 'B', 'S'};
		for (unsigned key : editKeys)
			skeeto_nav::EditKey(key, (GetAsyncKeyState((int)key) & 0x8000) != 0);
		static bool exitEnter = false, exitEsc = false, exitTwo = false;
		static bool exitY = false, exitU = false, exitConsole = false;
		if (MenuKeyEdge(VK_RETURN, &exitEnter) || MenuKeyEdge(VK_ESCAPE, &exitEsc)
			|| MenuKeyEdge('2', &exitTwo) || MenuKeyEdge('Y', &exitY)
			|| MenuKeyEdge('U', &exitU) || MenuKeyEdge(VK_OEM_3, &exitConsole)) {
			skeeto_nav::EndEdit();
			RequestDeferredSettingsSave(GetTickCount() + 400u);
		}
		return;
	}

	static bool pOem4 = false, pEsc = false;
	static bool pDigit[10]{}, pNum[10]{};
	static bool pMinus = false, pPlus = false, pSub = false, pAdd = false;
	static bool pLeft = false, pRight = false;

	// These keys are polled independently of window focus. Consume their
	// edges during input and on return, including the Esc that dismissed it.
	static bool wasTyping = false;
	const bool typing = skedit::Active() || skmacro::CapturesMenuKeys();
	if (typing || wasTyping) {
		wasTyping = typing;
		MenuKeyEdge(VK_OEM_4, &pOem4);
		MenuKeyEdge(VK_ESCAPE, &pEsc);
		MenuKeyEdge(VK_OEM_MINUS, &pMinus); MenuKeyEdge(VK_OEM_PLUS, &pPlus);
		MenuKeyEdge(VK_SUBTRACT, &pSub); MenuKeyEdge(VK_ADD, &pAdd);
		MenuKeyEdge(VK_LEFT, &pLeft); MenuKeyEdge(VK_RIGHT, &pRight);
		for (int d = 0; d < 10; ++d) {
			MenuKeyEdge('0' + d, &pDigit[d]);
			MenuKeyEdge(VK_NUMPAD0 + d, &pNum[d]);
		}
		g_menuBracketPendingAt.store(0, std::memory_order_release);
		return;
	}

	const bool bracketPressed = MenuKeyEdge(VK_OEM_4, &pOem4);
	if (g_menuBinding.force && bracketPressed && GetTickCount() >= g_menuIgnoreOpenUntil) {
		if (GetTickCount() - g_menuCmdStamp >= 120)
			MenuToggle();
	}
	if (!g_menuBinding.force) {
		const DWORD pendingAt = g_menuBracketPendingAt.load(std::memory_order_acquire);
		const DWORD now = GetTickCount();
		DWORD expected = pendingAt;
		if (pendingAt && now - pendingAt >= 80u
			&& g_menuBracketPendingAt.compare_exchange_strong(
				expected, 0u, std::memory_order_acq_rel)) {
			if (now - g_menuCmdStamp >= 120u)
				MenuToggle();
		}
	} else {
		g_menuBracketPendingAt.store(0, std::memory_order_release);
	}
	if (!g_menuVisible || g_menuParked)
		return;

	if (MenuKeyEdge(VK_ESCAPE, &pEsc)) MenuOnVk(VK_ESCAPE);
	static bool pluginRefreshKey=false;
	if(g_menuPage==kMenuPagePluginPage){if(MenuKeyEdge('R',&pluginRefreshKey))MenuOnVk('R');}
	else pluginRefreshKey=false;
	ViewModelHeldEditPump();
	const bool vmHeld = g_menuPage == kMenuPageViewModel;
	if (MenuKeyEdge(VK_OEM_MINUS, &pMinus) && !vmHeld) MenuOnVk(VK_OEM_MINUS);
	if (MenuKeyEdge(VK_OEM_PLUS, &pPlus) && !vmHeld) MenuOnVk(VK_OEM_PLUS);
	if (MenuKeyEdge(VK_SUBTRACT, &pSub) && !vmHeld) MenuOnVk(VK_SUBTRACT);
	if (MenuKeyEdge(VK_ADD, &pAdd) && !vmHeld) MenuOnVk(VK_ADD);
	// </> 翻页：仅多子页页生效。HUD 编辑页方向键留给挪 HUD。
	// 自由组合页方向键单独用于切换角色/翻素材页，不在此通用路径处理。
	if (g_menuPage != kMenuPageFeedbackPicker && MenuPageSubCount(g_menuPage) > 1 && !MenuPositionEditing()) {
		if (MenuKeyEdge(VK_LEFT, &pLeft))  MenuSubTurn(-1);
		if (MenuKeyEdge(VK_RIGHT, &pRight)) MenuSubTurn(+1);
	} else {
		MenuKeyEdge(VK_LEFT, &pLeft);
		MenuKeyEdge(VK_RIGHT, &pRight);
	}
	for (int d = 0; d < 10; ++d) {
		if (MenuKeyEdge('0' + d, &pDigit[d])) MenuOnVk((DWORD)('0' + d));
		if (MenuKeyEdge(VK_NUMPAD0 + d, &pNum[d])) MenuOnVk((DWORD)(VK_NUMPAD0 + d));
	}
	// A digit above may just have opened search. The next Paint can receive
	// and consume Esc before we have polled even one frame of editing.
	wasTyping = skedit::Active();
	// 自由组合页的非数字键：方向键/F/C/V。
	if (g_menuPage == kMenuPageFeedbackPicker) {
		static bool pPicker[7]{};
		const int pickerVk[7] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, 'F', 'C', 'V'};
		for (int k = 0; k < _countof(pickerVk); ++k)
			if (MenuKeyEdge(pickerVk[k], &pPicker[k])) {
				const MenuActionSave save;
				FeedbackPickerKey(pickerVk[k]);
			}
	}
}

// Holds move the current page's HUD: immediately, then every 40 ms after 220 ms.
// A hold belongs to the page it started on: after a page change, park, close or
// lost focus, arrows are ignored until every arrow has been released.
static void MenuTickHudMove() {
	static DWORD start = 0;
	static DWORD last = 0;
	static int heldPage = -1;
	static bool waitRelease = false;
	if (g_menuHoldReset.exchange(false, std::memory_order_acq_rel)) {
		start = 0;
		waitRelease = true;
	}
	if (!g_menuVisible || g_menuParked) {
		heldPage = -1;
		start = 0;
		waitRelease = true;
		return;
	}
	if (heldPage != g_menuPage) {
		heldPage = g_menuPage;
		start = 0;
		waitRelease = true;
	}
	const MenuMoveOp move = MenuRouteMove(g_menuPage);
	if (!move) return;
	const bool up = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
	const bool down = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
	const bool left = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
	const bool right = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
	const int dx = right - left, dy = down - up;
	if (!up && !down && !left && !right) {
		start = 0;
		waitRelease = false;
		return;
	}
	if (waitRelease || (!dx && !dy)) return;
	const bool fast = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
	const DWORD now = GetTickCount();
	if (!start) {
		start = now;
		last = now;
		move(dx, dy, fast);
		return;
	}
	if (now - start < 220) return;
	if (now - last < 40) return;
	last = now;
	move(dx, dy, fast);
}

void MenuParkInput() {
	g_menuParked = true;
	MenuCancelHudHold();
}

void MenuPollDialogFocus(unsigned request) {
	const auto window = reinterpret_cast<std::uintptr_t>(GetForegroundWindow());
	if (MainUiServicesTextOwnsWindow(request, window)) g_menuParked = false;
}

void MenuSuspendInput() {
	if (!g_menuVisible && !g_menuParked) return;
	if (!g_mainUiMenuContext.load(std::memory_order_acquire) || !SkeetoFeaturesOn()) {
		MenuForceClose();
		return;
	}
	if (!g_menuParked) Log("menu parked reason=main-input-paused");
	MenuParkInput();
}

void MenuTick() {
	if (GetCurrentThreadId() != g_paintTid) return;
	if (!g_run.load(std::memory_order_relaxed) || !g_engine || !SkeetoFeaturesOn()) {
		MenuForceClose();
		return;
	}
	if (!g_menuVisible) {
		MenuCancelHudHold();
		return;
	}
	const bool ingame = g_paintInGame.load(std::memory_order_relaxed);
	if (!ingame && (!g_mainUiMenuContext.load(std::memory_order_acquire)
			|| !g_mainUiInputReady.load(std::memory_order_acquire))) {
		MenuSuspendInput();
		return;
	}
	const HWND game = ResolveGameWindow();
	HWND fg = GetForegroundWindow();
	const bool otherApp = !fg || fg != game;
	if (otherApp) {
		const bool wasParked = g_menuParked;
		MenuParkInput();
		if (!wasParked) Log("menu parked (other app focused)");
	} else if (g_menuParked) {
		g_menuParked = false;
		Log("menu unparked reason=foreground ingame=%d",int(ingame));
	}
	MenuTickHudMove();
}
