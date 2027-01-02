#include "platform/skeeto_inline_edit.h"
#include "macro/skeeto_macro.h"
#include "ui_main/skeeto_mainui_paint.h"
#include "ui_main/skeeto_mainui_dispatch.h"
#include "ui_main/skeeto_mainui_native.h"
#include "ui_main/skeeto_mainui_preferences.h"
#include "ui_main/skeeto_mainui_config.h"
#include "ui_main/skeeto_mainui_widgets_pump.h"
#include "clientux/system/skeeto_catalog_precache.h"
#include "ui_main/skeeto_mainui_slot_paint.h"

#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_runtime_log.h"
#include "settings/skeeto_background_settings.h"
#include "ui_main/skeeto_mainui_background.h"
#include "bus/skeeto_game_window.h"
#include "ui_main/skeeto_mainui_editor_host.h"
#include "ui_main/skeeto_mainui_paint_state.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "platform/skeeto_vgui_panel.h"
#include "shared/skeeto_runtime.h"
#include "ui_main/skeeto_mainui_editor.h"
#include "ui_main/skeeto_mainui_home_paint.h"
#include "ui_main/skeeto_mainui_home_view.h"
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_paint_engine.h"

#include <cstring>
#include <cstdio>
#include "shared/skeeto_ui_text.h"

// MainUi — opt-in disconnected homepage, on the existing game/Paint thread.
// No new hook/window/worker. Discovery is capped and throttled; input is an
// explicit user-edge path, like MenuPollPaintKeys, never a repeating action.
unsigned int g_mainUiHome = 0;
static unsigned int g_mainUiParent = 0;
static uint32_t g_mainUiIdentity = 0;
bool g_mainUiOwned = false;
bool g_mainUiDraw = false;
bool g_mainUiNative = false;
bool g_mainUiFault = false;
bool g_mainUiModal = false;
static DWORD g_mainUiSearchAt = 0;
static DWORD g_mainUiPopupAt = 0;
static bool g_mainUiServerHandoff = false;
char g_mainUiModalName[64]{};
char g_mainUiModalClass[64]{};
bool g_mainUiModalKeyboard = false;
bool g_mainUiModalMouse = false;
int g_mainUiModalChildren = 0;
int g_mainUiPopupTotal = 0;
int g_mainUiPopupChecked = 0;
const char* g_mainUiGate = "not-painted";
const char* g_mainUiLastGate = "not-painted";
unsigned g_mainUiPaintCount = 0;
unsigned g_mainUiHideCount = 0;
unsigned g_mainUiDrawCount = 0;
int g_mainUiPaintMode = 0;
int g_mainUiSearchVisited = 0;
int g_mainUiSearchHits = 0;
bool g_mainUiConnected = false;
bool g_mainUiInGame = false;
bool g_mainUiLoading = false;
unsigned int g_mainUiSearchRoot = 0;
unsigned long g_mainUiFonts[4]{};
int g_mainUiFontPx[4]{};
static int g_mainUiFontEpoch = 0;
int g_mainUiSw = 0;
int g_mainUiSh = 0;

// Paint publishes these gates for input, background and menu readers.
std::atomic_bool g_mainUiMenuContext{false};
std::atomic_bool g_mainUiInputReady{false};
std::atomic_bool g_mainUiUnderlay{false};

// One slot orders command, shortcut and menu requests. Waiting for usable input
// and showing the background are stable states, so a later request replaces
// either one without leaving an independent flag behind.
namespace {
enum class HomeTransition : unsigned char {
	Idle, Home, Native, Edit, EditorBack, Background, WaitingForInput, ShowingBackground
};

std::atomic<HomeTransition> homeTransition{HomeTransition::Idle};
bool g_mainUiQuitting = false;
DWORD g_mainUiQuitAt = 0;
bool g_mainUiBackgroundEsc = false;
DWORD g_mainUiShortcutStamp = 0;

bool BackgroundMode(HomeTransition transition) {
	return transition == HomeTransition::Background || transition == HomeTransition::ShowingBackground;
}

bool BackgroundOnly() {
	return BackgroundMode(homeTransition.load(std::memory_order_acquire));
}

void SaveHomePreference(HomeTransition destination) {
	MainUiRememberHomePreference(destination != HomeTransition::Native);
	homeTransition.store(destination, std::memory_order_release);
	MainUiSettingsChanged();
}
} // namespace

bool MainUiPaintWanted() {
	return g_optMainMenuUi || BackgroundOnly();
}

void MainUiSetEnabled(bool enabled) {
	SaveHomePreference(enabled ? HomeTransition::Home : HomeTransition::Native);
}

void MainUiRequestEditor() {
	SaveHomePreference(HomeTransition::Edit);
}

void MainUiShowHome() {
	homeTransition.store(HomeTransition::Home, std::memory_order_release);
}

void MainUiUseNative() {
	homeTransition.store(HomeTransition::Native, std::memory_order_release);
}

void MainUiShowBackground() {
	homeTransition.store(HomeTransition::Background, std::memory_order_release);
}

void MainUiShortcutRequest(int which) {
	if (!g_engine || !SkeetoFeaturesOn() || EngConnected() || EngInGame() || EngDrawingLoading()
		|| g_mainUiShortcuts.capture >= 0 || MainUiEditorTextActive()) return;
	const DWORD now = GetTickCount();
	if (g_mainUiShortcutStamp && now - g_mainUiShortcutStamp < 80u) return;
	g_mainUiShortcutStamp = now;
	RuntimeEvent("MainUI", which == 0 ? "shortcut=native" : which == 1 ? "shortcut=home" : "shortcut=editor");
	if (which == 0) {
		MainUiUseNative();
		return;
	}
	const auto destination = which != 2 ? HomeTransition::Home
		: MainUiEditorActive() ? HomeTransition::EditorBack : HomeTransition::Edit;
	if (!g_optMainMenuUi) SaveHomePreference(destination);
	else homeTransition.store(destination, std::memory_order_release);
}

void MainUiRequestQuit() {
	homeTransition.store(HomeTransition::Idle, std::memory_order_release);
	g_mainUiQuitting = true;
	g_mainUiQuitAt = GetTickCount();
	g_mainUiInputReady.store(false, std::memory_order_release);
	MainUiInterruptInput(MainUiInputPause::QuitPending);
	MainUiConfigRequestImmediateSave();
	RuntimeEvent("MainUI", "quit requested");
	EngClientCmdUnrestricted("quit");
}

static void ApplyHomeTransition(bool overlayChord) {
	auto request = homeTransition.load(std::memory_order_acquire);
	if (request == HomeTransition::Idle || request == HomeTransition::ShowingBackground
		|| request == HomeTransition::WaitingForInput) return;

	const auto next = request == HomeTransition::Edit ? HomeTransition::WaitingForInput
		: request == HomeTransition::Background ? HomeTransition::ShowingBackground : HomeTransition::Idle;
	// A newer request wins. Never spin or retry panel operations in this Paint.
	if (!homeTransition.compare_exchange_strong(request, next, std::memory_order_acq_rel)) return;
	const bool native = request == HomeTransition::Native;
	if (g_mainUiNative != native)
		RuntimeEvent("MainUI", native && overlayChord ? "mode=native shift-tab-held" :
			native ? "mode=native request" : "mode=custom request");
	g_mainUiNative = native;
	MainUiInterruptInput(MainUiInputPause::ModeChange);
	if (native || request == HomeTransition::Background) {
		if (MainUiEditorActive()) MainUiEditorAbort();
		MenuForceClose();
		if (!native) g_mainUiBackgroundEsc = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
	} else if (request == HomeTransition::EditorBack) {
		if (MainUiEditorActive()) MainUiEditorBack();
	} else {
		g_mainUiFault = false;
		g_mainUiSearchAt = 0;
		g_mainUiPopupAt = 0;
	}
}

int g_mainUiAddonsState = -1;
static DWORD g_mainUiAddonsReadAt = 0;
static void MainUiAddonsStop() {
	g_mainUiAddonsState = -1;
	g_mainUiAddonsReadAt = 0;
}

// Retail gameui 6A440E8A / 263000: MainMenu::OnThink sets IconAddons
// visible iff BasePanel+0x2D0 is false (call site RVA 67DE9). BasePanel's
// BasePanel queues update_addon_paths/mission_reload before setting that byte.
// Read the same native flag; hiding MainMenu must not freeze this indicator.
// Never infer completion from a timer, the VPK directory, or Steam downloads.
int MainUiAddonsRead() {
	if (!g_optMainMenuUi || !g_mainUiDraw || !g_mainUiOwned || MainUiEditorActive()
		|| g_mainUiConnected || g_mainUiInGame || g_mainUiLoading) {
		MainUiAddonsStop();
		return -1;
	}
	const DWORD now = GetTickCount();
	if (g_mainUiAddonsReadAt && (LONG)(now - g_mainUiAddonsReadAt) < 0) return g_mainUiAddonsState;
	g_mainUiAddonsReadAt = now + 100u;
	g_mainUiAddonsState = -1;
	g_mainUiAddonsState = NativeAddonsLoadState();
	return g_mainUiAddonsState;
}

void MainUiRestore() {
	MainUiFriendsStop();
	MainUiAddonsStop();
	if (!g_mainUiQuitting && g_mainUiOwned && MainUiHomeMatches()) {
		if (!HudVguiIsVisible(g_mainUiHome) && !g_hvPanelFaulted)
			HudVguiSetVisible(g_mainUiHome, true);
	}
	g_mainUiOwned = false;
	g_mainUiDraw = false;
	const bool inMenu = g_mainUiMenuContext.load(std::memory_order_relaxed);
	MainUiCancelKeyCapture(!inMenu);
	g_mainUiUnderlay.store(false, std::memory_order_release);
	g_mainUiInputReady.store(false, std::memory_order_release);
	if (g_menuVisible && inMenu) {
		if (!g_menuParked && DebugLogWanted()) RuntimeEvent("MainUI","menu parked reason=home-restore");
		MenuParkInput();
	}
	MainUiInterruptInput(inMenu ? MainUiInputPause::WithEditor : MainUiInputPause::LeaveMenu);
}

bool MainUiAcceptAction(int action) {
	if (!g_mainUiDraw || !g_mainUiInputReady.load(std::memory_order_relaxed)) {
		MainUiTraceAction("dispatch-blocked",action);
		return false;
	}
	MainUiTraceAction("dispatch",action);
	if (g_mainUiServerHandoff) RuntimeEvent("MainUI","server-browser next-action");
	g_mainUiServerHandoff = false;
	return true;
}

// These synchronous Paint handoffs are distinct from commands queued for the
// next panel pass. Only a browser refocus keeps the stock home hidden.
void MainUiHandOff(MainUiDestination target) {
	const bool server = target == MainUiDestination::ServerBrowser;
	if (server && g_mainUiOwned && g_mainUiServerHandoff && g_mainUiModal) return;
	MainUiRestore();
	g_mainUiNative = target == MainUiDestination::StockHome;
	MainUiInterruptInput(MainUiInputPause::ModeChange);
	g_mainUiServerHandoff = server;
}

void MainUiExpectPopup(MainUiPopupSource source) {
	if (source == MainUiPopupSource::Controller) {
		// Steam's binding overlay is invisible to the VGUI input gate.
		g_mainUiNative = true;
		RuntimeEvent("MainUI","mode=native controller-dialog");
	}
	g_mainUiPopupAt = 0;
	MainUiInterruptInput(source == MainUiPopupSource::CustomCommand
		? MainUiInputPause::HomeOnly : MainUiInputPause::ReseedKeys);
}

void MainUiPanelFault(const char* gate, const char* failure) {
	if (failure) g_mainUiServerHandoff = false;
	g_mainUiFault = true;
	if (failure) MainUiNativeFailure(failure);
	if (gate) MainUiGate(gate);
	MainUiRestore();
}

// Paint-owned, full logs only. No queries into VGUI or other overlays.
struct UiTraceBudget {
	DWORD start = 0;
	unsigned used = 0;
	bool take(unsigned maxEvents) {
		const DWORD now = GetTickCount();
		if (now - start >= 1000u) { start = now; used = 0; }
		if (used >= maxEvents) return false;
		++used;
		return true;
	}
};

void MainUiTraceAction(const char* stage, int action, int hit, int mouse) {
	static UiTraceBudget budget;
	if (!DebugLogWanted() || !budget.take(24)) return;
	char text[112];
	snprintf(text,sizeof(text),"%s action=%d hit=%d mouse=%d panel=%d flyout=%d",
		stage,action,hit,mouse,g_mainUiPanel,g_mainUiFlyout);
	RuntimeEvent("MainUI",text);
}

static void TraceDraw(const char* route) {
	static UiTraceBudget budget;
	static const char* last = "";
	static int flags = -1;
	if (!DebugLogWanted()) { last = ""; return; }
	const int state = int(g_menuVisible) | (int(g_menuParked)<<1) |
		(int(g_mainUiInputReady.load(std::memory_order_relaxed))<<2);
	if (state == flags && !strcmp(route,last)) return;
	if (!budget.take(6)) return;
	flags = state;
	last = route;
	char text[112];
	snprintf(text,sizeof(text),"draw=%s menu=%d parked=%d input=%d buttons=%d",
		route,state&1,(state>>1)&1,(state>>2)&1,g_mainUiButtonCount);
	RuntimeEvent("MainUI",text);
}

static void TracePopupScan(bool browser) {
	static UiTraceBudget budget;
	static int last = -1;
	if (!DebugLogWanted()) { last = -1; return; }
	const int state = int(g_mainUiModal) | (int(browser)<<1) |
		(int(g_mainUiModalKeyboard)<<2) | (int(g_mainUiModalMouse)<<3) |
		(int(g_mainUiServerHandoff)<<4);
	if (state == last || !budget.take(6)) return;
	last = state;
	char text[112];
	snprintf(text,sizeof(text),"scan modal=%d browser=%d keys=%d mouse=%d handoff=%d checked=%d",
		state&1,(state>>1)&1,(state>>2)&1,(state>>3)&1,(state>>4)&1,g_mainUiPopupChecked);
	RuntimeEvent("MainUI",text);
}

static void TraceBrowserGate(const char* reason) {
	static const char* last = "";
	static DWORD changed, reported;
	static int lastCount = -1;
	static bool lastMouse, lastKeys;
	if (!g_mainUiServerHandoff || RuntimeLogState() != LogState::Active) { last = ""; return; }
	if (!strcmp(reason,"paint-mode")) return;
	const DWORD now = GetTickCount();
	const bool change = strcmp(last,reason) || lastCount != g_mainUiModalChildren ||
		lastMouse != g_mainUiModalMouse || lastKeys != g_mainUiModalKeyboard;
	if (!change && (!strcmp(reason,"ready") || now-reported < 5000u)) return;
	if (change) changed=now;
	last = reason;
	reported = now;
	lastCount = g_mainUiModalChildren;
	lastMouse = g_mainUiModalMouse;
	lastKeys = g_mainUiModalKeyboard;
	const bool server = !_stricmp(g_mainUiModalName,"CServerBrowserDialog") ||
		!_stricmp(g_mainUiModalClass,"CServerBrowserDialog");
	char text[160];
	snprintf(text,sizeof(text),"browser gate=%s ms=%lu owned=%d draw=%d input=%d server=%d keys=%d mouse=%d children=%d",
		reason,now-changed,g_mainUiOwned,g_mainUiDraw,g_mainUiInputReady.load(std::memory_order_relaxed),
		server,lastKeys,lastMouse,lastCount);
	RuntimeEvent("MainUI",text);
}

// Only fixed gate labels and existing Paint observations. No extra VGUI queries.
static void TraceHomeGate(const char* reason) {
	static const char* last = "";
	static DWORD start;
	static unsigned count;
	if (RuntimeLogState() != LogState::Active) { last = ""; return; }
	if (!strcmp(reason,"paint-mode") || !strcmp(last,reason)) return;
	const DWORD now = GetTickCount();
	if (now-start >= 1000u) { start = now; count = 0; }
	if (count >= 6) return;
	++count;
	last = reason;
	char text[116];
	snprintf(text,sizeof(text),"gate=%s root=%d visited=%d hits=%d owned=%d fault=%d panelFault=%d",
		reason, g_mainUiSearchRoot != 0, g_mainUiSearchVisited, g_mainUiSearchHits,
		int(g_mainUiOwned), int(g_mainUiFault), int(g_hvPanelFaulted));
	RuntimeEvent("MainUI",text);
}

void MainUiGate(const char* reason) {
	TraceHomeGate(reason);
	TraceBrowserGate(reason);
	g_mainUiGate = reason;
	// Console/focus transitions must not erase the actual last display blocker.
	if (strcmp(reason,"console") && strcmp(reason,"focus")) g_mainUiLastGate = reason;
}
bool MainUiHomeMatches() {
	return g_mainUiHome && !g_hvPanelFaulted
		&& HudVguiPanelIdentity(g_mainUiHome) == g_mainUiIdentity
		&& HudVguiParent(g_mainUiHome) == g_mainUiParent && !g_hvPanelFaulted;
}
static void MainUiFindHome(unsigned int p, int depth, int* budget, unsigned int* found, int* hits) {
	if (!p || !budget || *budget <= 0 || g_hvPanelFaulted) return;
	if (depth > 6) return; // A deep unrelated branch does not invalidate a found homepage.
	--*budget;
	if (!HudVguiIsVisible(p) || g_hvPanelFaulted) return;
	// L4D360UI::MainMenu resource fieldName and retail RTTI verified. Never
	// match InGameMainMenu / BasePanel or hide the whole GameUI root.
	if (!_stricmp(HudVguiName(p), "MainMenu")) {
		*found = p;
		++*hits;
		return;
	}
	const int n = HudVguiChildCount(p);
	if (n < 0 || n > 256) { *budget = 0; return; }
	if (depth == 6) return; // Search scope is the top six visible levels, not widget internals.
	for (int i = 0; i < n && *budget > 0 && !g_hvPanelFaulted; ++i)
		MainUiFindHome(HudVguiChild(p, i), depth + 1, budget, found, hits);
}
static bool MainUiEffectiveVisible(unsigned int p) {
	for (int i = 0; i < 12 && p; ++i) {
		if (!HudVguiIsVisible(p) || g_hvPanelFaulted) return false;
		p = HudVguiParent(p);
	}
	return !g_hvPanelFaulted; // Remaining ancestors exceeded budget: treat as visible.
}
static bool MainUiIsHomeAncestor(unsigned int p) {
	unsigned int cur = g_mainUiHome;
	for (int i = 0; i < 12 && cur && !g_hvPanelFaulted; ++i) {
		if (cur == p) return true;
		cur = HudVguiParent(cur);
	}
	return false;
}
static bool MainUiIsHomeDescendant(unsigned int p) {
	// Popup children of the owned homepage disappear with their parent. They
	// are not independent dialogs that should block replacement of that home.
	for (int i = 0; i < 12 && p && !g_hvPanelFaulted; ++i) {
		if (p == g_mainUiHome) return true;
		p = HudVguiParent(p);
	}
	return false;
}
// A disabled container can outlive its dialog. Only release it when all
// direct children are hidden. Unknown or oversized trees stay blocking.
static bool MainUiPopupOwnsInput(unsigned int panel, bool keyboard, bool mouse, int children) {
	if (keyboard || mouse || children > 32) return true;
	for (int i=0; i<children; ++i) {
		const unsigned int child = HudVguiChild(panel, i);
		if (!child || g_hvPanelFaulted || HudVguiIsVisible(child) || g_hvPanelFaulted) return true;
	}
	return false;
}

// Observe only complete outside clicks. Never replay a click into the home.
struct BrowserClick {
	unsigned panel = 0, frame = 0;
	bool down = false, armed = false;
	bool edge(unsigned tick, unsigned id, bool held, bool outside) {
		const bool same = id && panel == id && tick == frame + 1;
		const bool fire = same && armed && down && !held && outside;
		armed = same && held && (down ? armed : outside);
		down = held;
		panel = id;
		frame = tick;
		return fire;
	}
};
static unsigned s_browserPanel;
static bool MainUiScanPopups() {
	using CountFn = int(__thiscall*)(void*);
	using GetFn = unsigned int(__thiscall*)(void*, int);
	using VisibleFn = bool(__thiscall*)(void*, unsigned int);
	using ChildrenFn = int(__thiscall*)(void*, unsigned int);
	auto count = (CountFn)VGet(g_surf, 76); // Retail VGUI_Surface031 popup vector count.
	auto get = (GetFn)VGet(g_surf, 77);
	auto visible = (VisibleFn)VGet(g_ipanel, kIPanelIsVisible);
	// Retail VGUI_Panel009: getters 33/34 read keyboard/mouse flag bits
	// 0x10/0x08. Engine's FocusOverlayPanel constructor disables both.
	auto keyboard = (VisibleFn)VGet(g_ipanel, kIPanelIsKeyboardInputEnabled);
	auto mouse = (VisibleFn)VGet(g_ipanel, kIPanelIsMouseInputEnabled);
	auto children = (ChildrenFn)VGet(g_ipanel, kIPanelGetChildCount);
	if (!count || !get || !visible || !keyboard || !mouse || !children
		|| !IsExec((void*)count) || !IsExec((void*)get) || !IsExec((void*)visible)
		|| !IsExec((void*)keyboard) || !IsExec((void*)mouse) || !IsExec((void*)children)) return false;
	g_mainUiModal = false;
	g_mainUiModalName[0] = g_mainUiModalClass[0] = 0;
	g_mainUiModalKeyboard = g_mainUiModalMouse = false;
	g_mainUiModalChildren = 0;
	g_mainUiPopupChecked = 0;
	s_browserPanel = 0;
	__try {
		const int total = count(g_surf);
		g_mainUiPopupTotal = total;
		// The list includes dormant dialogs; its size is not evidence of a modal.
		// Same sanity ceiling as the existing background probe. Every registered
		// entry gets a cheap visibility test; only visible ones need parent/name
		// checks. Cache validated methods once, not VirtualQuery per hidden entry.
		if (total < 0 || total > 4096) {
			strcpy_s(g_mainUiModalName, "invalid popup count");
			return false;
		}
		for (int i = total - 1; i >= 0 && !g_hvPanelFaulted; --i) {
			const unsigned int p = get(g_surf, i);
			++g_mainUiPopupChecked;
			if (!p || !visible(g_ipanel,p)) continue;
			if (MainUiIsHomeAncestor(p) || MainUiIsHomeDescendant(p)) continue;
			if (!MainUiEffectiveVisible(p)) continue;
			const bool hasKeyboard = keyboard(g_ipanel,p), hasMouse = mouse(g_ipanel,p);
			const int childCount = children(g_ipanel,p);
			if (childCount < 0 || childCount > 1024) return false;
			if (!MainUiPopupOwnsInput(p, hasKeyboard, hasMouse, childCount)) continue;
			if (g_hvPanelFaulted) return false;
			const char* name = HudVguiName(p);
			const char* cls = HudVguiClass(p);
			if (g_hvPanelFaulted) return false;
			if (strstr(name, "Tooltip") || strstr(name, "ToolTip")
				|| strstr(cls, "Tooltip") || strstr(cls, "ToolTip")) continue;
			g_mainUiModal = true;
			if (!_stricmp(name,"CServerBrowserDialog") || !_stricmp(cls,"CServerBrowserDialog"))
				s_browserPanel = p;
			strncpy_s(g_mainUiModalName, name[0] ? name : cls, _TRUNCATE);
			strncpy_s(g_mainUiModalClass, cls, _TRUNCATE);
			g_mainUiModalKeyboard = hasKeyboard; g_mainUiModalMouse = hasMouse;
			g_mainUiModalChildren = childCount;
			break;
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	if (!g_hvPanelFaulted) TracePopupScan(s_browserPanel != 0);
	return !g_hvPanelFaulted;
}
// Paint-owned four HFonts, re-glyphed in place on size/epoch changes. This
// avoids the shared in-game font pool's 44px / nearest-size ceiling without
// allocating a font for every resolution or changing other HUDs' budgets.
static bool g_mainUiFontValid[4]{},g_mainUiFontTried[4]{};
static bool MainUiResizeFont(int i,int tall) {
 const int weight=i==2?500:700, flags=kFontFlagAntiAlias|kFontFlagDropShadow;
 if(!g_mainUiFontTried[i]){g_mainUiFontTried[i]=true;g_mainUiFonts[i]=SurfMakeGameFontRaw(tall,weight,flags);return g_mainUiFonts[i]!=0;}
 if(!g_mainUiFonts[i])return false;
 using GlyphFn=bool(__thiscall*)(void*,unsigned long,const char*,int,int,int,int,int,int,int);
 auto glyph=(GlyphFn)VGet(g_surf,kVmtSurfSetFontGlyphSet);
 if(!glyph||!IsExec((void*)glyph))return false;
 __try{return SurfApplyGlyphFace(g_surf,glyph,g_mainUiFonts[i],tall,weight,flags);}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool MainUiEnsureFonts() {
 if(!g_surf||g_sktUiFontsHold)return false;
 const bool epochChanged=g_mainUiFontEpoch!=g_sktFontEpoch;
 const float a=(g_mainUiSw-48.f)/1040.f,b=(g_mainUiSh-48.f)/600.f;
 const float scale=g_mainUiTextAutoScale?(a<b?a:b):1.f;
 static const int px[]={44,22,14,30};bool ok=true,changed=false;
 for(int i=0;i<4;++i){int tall=(int)(px[i]*scale+.5f);tall=tall<12?12:tall>192?192:tall;tall=(tall+1)&~1;
  if(epochChanged||g_mainUiFontPx[i]!=tall){g_mainUiFontValid[i]=MainUiResizeFont(i,tall);g_mainUiFontPx[i]=tall;changed=true;}
  ok=ok&&g_mainUiFontValid[i];
 }
 g_mainUiFontEpoch=g_sktFontEpoch;if(changed)MainUiInvalidateTextFits();
 return ok;
}
void MainUiBeforePaint(int mode, bool startup) {
	MenuDiscoveryPump();
	g_mainUiDraw = false;
	const bool wasContext = g_mainUiMenuContext.load(std::memory_order_relaxed);
	const bool wanted = MainUiPaintWanted();
	if (!wanted && !wasContext && !g_mainUiOwned) return;
	g_mainUiUnderlay.store(false, std::memory_order_release);
	++g_mainUiPaintCount; g_mainUiPaintMode = mode;
	g_mainUiConnected = g_engine && EngConnected();
	g_mainUiInGame = g_engine && EngInGame();
	g_mainUiLoading = g_engine && EngDrawingLoading();
	const bool context = wanted && g_run.load(std::memory_order_relaxed) && SkeetoFeaturesOn()
		&& g_engine && !g_mainUiConnected && !g_mainUiInGame && !g_mainUiLoading;
	g_mainUiMenuContext.store(context, std::memory_order_release);
	if (!context) {
		g_mainUiServerHandoff = false;
		g_mainUiQuitting = false;
		// Do not discard a startup request before the first real homepage.
		auto pending = homeTransition.load(std::memory_order_acquire);
		if (pending != HomeTransition::Idle && (wasContext || g_mainUiOwned || BackgroundMode(pending)))
			homeTransition.compare_exchange_strong(pending, HomeTransition::Idle, std::memory_order_acq_rel);
		if(MainUiEditorActive()) MainUiEditorAbort();
		MainUiRestore();
		g_mainUiHome = 0; g_mainUiIdentity = 0; g_mainUiParent = 0;
		g_mainUiSearchAt = 0; g_mainUiPopupAt = 0;
		if (wasContext) { g_mainUiNative = false; g_mainUiFault = false; MenuForceClose(); }
		MainUiGate(!g_optMainMenuUi ? "disabled" : !SkeetoFeaturesOn() ? "policy" : !g_engine ? "engine" : g_mainUiLoading ? "loading" : "connected-or-in-game");
		return;
	}
	if (!(mode & kPaintUiPanels)) {
		// World-only frames normally preserve the last UI decision. A background
		// request takes effect immediately, even before its first panel pass.
		if (startup || BackgroundOnly()) g_mainUiInputReady.store(false, std::memory_order_release);
		MainUiGate("paint-mode");
		return;
	}
	g_mainUiInputReady.store(false, std::memory_order_release);
	if (g_mainUiQuitting) {
		if (GetTickCount()-g_mainUiQuitAt < 3000u) { g_mainUiDraw=g_mainUiOwned; MainUiGate("quitting"); return; }
		// A rejected command must not latch the input gate for the session.
		g_mainUiQuitting=false;
		MainUiInterruptInput(MainUiInputPause::ReseedKeys);
		g_mainUiPopupAt=0;
		RuntimeEvent("MainUI","quit still on homepage after 3s");
	}
	const HWND game = ResolveGameWindow();
	const bool foreground = game && GetForegroundWindow() == game;
	if (!foreground) MainUiInterruptInput(MainUiInputPause::WithEditor);
	const bool typing = skedit::Active();
	if (foreground && !typing && MainUiRefreshBindings())
		MainUiInterruptInput(MainUiInputPause::ReseedKeys);
	const bool listen = foreground && g_mainUiShortcuts.capture < 0 && !MainUiEditorTextActive() && !skmacro::EditorWanted();
	const auto keyHeld = [listen](int key) { return listen && key && (GetAsyncKeyState(key) & 0x8000) != 0; };
	const MainUiShortcutKeys down{
		keyHeld(g_mainUiShortcuts.nativeKey), keyHeld(g_mainUiShortcuts.homeKey), keyHeld(g_mainUiShortcuts.editorKey)
	};
	const bool console = BackgroundConsoleOpen();
	if (foreground && !console && homeTransition.load(std::memory_order_acquire) == HomeTransition::ShowingBackground) {
		const bool esc = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
		auto active = HomeTransition::ShowingBackground;
		if (esc && !g_mainUiBackgroundEsc &&
			homeTransition.compare_exchange_strong(active, HomeTransition::Home, std::memory_order_acq_rel))
			EngClientCmdUnrestricted("gameui_activate");
		g_mainUiBackgroundEsc = esc;
	}

	// Sample held keys even when a console blocks dispatch so closing it does not replay a press.
	const auto pressed = MainUiShortcutPresses(down, !foreground || typing);
	if (!console) {
		if (pressed.native) MainUiShortcutRequest(0);
		if (pressed.home) MainUiShortcutRequest(1);
		if (pressed.editor) MainUiShortcutRequest(2);
	}
	// Suspend before the standard Steam overlay chord can produce click-through
	// user actions. Remain suspended until explicitly resumed by a configured key or command.
	const bool overlayChord = foreground && !typing && !MainUiEditorActive() && !MainUiEditorTextActive() && (GetAsyncKeyState(VK_SHIFT) & 0x8000) && (GetAsyncKeyState(VK_TAB) & 0x8000);
	if (overlayChord) {
		skmacro::SuspendEditorInput(true);
		MainUiUseNative();
	}
	if (foreground) ApplyHomeTransition(overlayChord);
	if (!MainUiPaintWanted()) { MainUiRestore(); return; }
	if ((!BackgroundOnly() && g_mainUiNative) || (!EngGameUiVisible() && (foreground || !g_mainUiOwned))) {
		MainUiGate(g_mainUiNative ? "native" : "gameui-hidden"); MainUiRestore(); return;
	}
	if (g_mainUiFault || g_hvPanelFaulted) { MainUiGate("panel-fault"); MainUiRestore(); return; }
	if (!MenuEnsureSurf()) { MainUiGate("surface"); MainUiRestore(); return; }
	if (!HudVguiReady()) { MainUiGate("ipanel"); MainUiRestore(); return; }
	if (!SurfEnsureDrawingFns()) { MainUiGate("drawing-api"); MainUiRestore(); return; }
	const DWORD now = GetTickCount();
	if (g_mainUiHome && !MainUiHomeMatches()) {
		g_mainUiOwned = false; g_mainUiHome = 0; g_mainUiSearchAt = 0;
	}
	if (!g_mainUiHome) {
		if (g_mainUiSearchAt && (LONG)(now - g_mainUiSearchAt) < 0) return;
		static DWORD firstDiscoveryAt=0;if(!firstDiscoveryAt)firstDiscoveryAt=now;g_mainUiSearchAt=now+((DWORD)(now-firstDiscoveryAt)<2000u?100u:500u);
		int budget = 192, hits = 0;
		unsigned int found = 0;
		g_mainUiSearchRoot = HudVguiEnginePanel(1);
		MainUiFindHome(g_mainUiSearchRoot, 0, &budget, &found, &hits);
		g_mainUiSearchVisited = 192 - budget; g_mainUiSearchHits = hits;
		if (hits != 1 || !found || !budget || g_hvPanelFaulted) {
			MainUiGate(g_hvPanelFaulted ? "panel-fault" : !g_mainUiSearchRoot ? "no-gameui-root" : !budget ? "search-budget" : hits > 1 ? "ambiguous-home" : "home-not-found"); return;
		}
		g_mainUiHome = found;
		g_mainUiIdentity = HudVguiPanelIdentity(found);
		g_mainUiParent = HudVguiParent(found);
		if (!g_mainUiIdentity || g_hvPanelFaulted) { g_mainUiHome = 0; MainUiGate("home-identity"); return; }
		void** layerSlot=nullptr;uintptr_t layerPaint=0;
		BackgroundLocateGameUiPaint(GetModuleHandleA("gameui.dll"),&layerSlot,&layerPaint);
	}
	static BrowserClick click;
	const bool watch = g_mainUiServerHandoff && s_browserPanel && foreground && !console && !typing &&
		g_mainUiOwned && !g_menuVisible && !MainUiEditorActive();
	const bool held = watch && (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
	const bool edge = watch && held != click.down;
	if (edge || !g_mainUiPopupAt || (LONG)(now - g_mainUiPopupAt) >= 0) {
		g_mainUiPopupAt = now + 100u;
		if (!MainUiScanPopups()) { MainUiPanelFault("popup-api"); return; }
	}
	// Only use a panel handle from this edge's fresh scan. Popup coordinates
	// are in the same surface space as MainUiMouse. Exclude resize borders.
	bool outside = false;
	if (edge && s_browserPanel) {
		int x=0,y=0,w=0,h=0,mx=0,my=0;
		HudVguiGetPos(s_browserPanel,&x,&y);
		HudVguiGetSize(s_browserPanel,&w,&h);
		if (g_hvPanelFaulted) { MainUiPanelFault(); return; }
		if (w>0 && h>0 && MainUiMouse(&mx,&my)) {
			const long long dx=(long long)mx-x, dy=(long long)my-y;
			outside = dx < -8 || dy < -8 || dx >= (long long)w+8 || dy >= (long long)h+8;
		}
	}
	if (click.edge(g_mainUiPaintCount,watch ? s_browserPanel : 0,held,outside)) {
		RuntimeEvent("MainUI","browser outside-release refocus");
		if (!MainUiOpenNative("OpenServerBrowser")) {
			RuntimeEvent("MainUI","browser refocus failed");
			if (g_mainUiFault) return;
		}
	}
	const bool blocked = console || g_mainUiModal || !foreground;
	// Native dialogs own input. Keep the custom home underneath them.
	// Restoring the stock home here can create another blocking popup.
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 640 || sh < 360) { MainUiGate("screen-size"); MainUiRestore(); return; }
	if (sw != g_mainUiSw || sh != g_mainUiSh) {
		MainUiInterruptInput(MainUiInputPause::HomeOnly);
		g_mainUiSw = sw; g_mainUiSh = sh;
	}
	if (!MainUiEnsureFonts()) { MainUiGate("fonts"); MainUiRestore(); return; }
	const bool visible = HudVguiIsVisible(g_mainUiHome);
	if (g_hvPanelFaulted) { MainUiPanelFault(); return; }
	if (!visible && !g_mainUiOwned) { MainUiGate("home-hidden"); return; } // Native manager has not opened home yet.
	if (visible) {
		HudVguiSetVisible(g_mainUiHome, false);
		const bool stillVisible = HudVguiIsVisible(g_mainUiHome);
		if (g_hvPanelFaulted) { MainUiPanelFault(); return; }
		if (stillVisible) { MainUiGate("home-hide-rejected"); MainUiRestore(); return; }
		g_mainUiOwned = true;
		++g_mainUiHideCount;
	}
	g_mainUiDraw = g_mainUiOwned;
	g_mainUiUnderlay.store(g_mainUiDraw && (console || g_mainUiModal), std::memory_order_release);
	if (blocked) {
		// Focus loss suspended the editor before shortcut sampling and any early return.
		if (foreground) MainUiInterruptInput(MainUiInputPause::WithEditor);
		skmacro::SuspendEditorInput();
	}
	const bool ready = g_mainUiDraw && !blocked && !startup && !BackgroundOnly();
	g_mainUiInputReady.store(ready, std::memory_order_release);
	MainUiGate(!foreground ? "focus-input-paused" : g_mainUiUnderlay ? (console ? "console-underlay" : "popup-underlay") : g_mainUiDraw ? "ready" : "home-not-owned");

	if (ready && homeTransition.load(std::memory_order_acquire) == HomeTransition::WaitingForInput) {
		auto waiting = HomeTransition::WaitingForInput;
		if (homeTransition.compare_exchange_strong(waiting, HomeTransition::Idle, std::memory_order_acq_rel))
			MainUiEditorBegin();
	}
}
void MainUiPrepareLayer() {
	if (g_mainUiUnderlay) {
		if (!BackgroundInstallGameUiHook()) {
			MainUiRestore(); MainUiGate("underlay-unavailable");
		}
	} else if (!g_backgroundWasMenuActive || !g_optBackgroundEngine || !g_backgroundCoreInitialized.load(std::memory_order_acquire)
		|| g_backgroundShutdownPending.load(std::memory_order_acquire)) {
		BackgroundRemoveGameUiHook();
	}
}
void MainUiPaintUnderlay() {
	if (BackgroundOnly() || !g_mainUiUnderlay || !g_mainUiDraw || !g_run.load(std::memory_order_relaxed)
		|| !SkeetoFeaturesOn() || !g_optMainMenuUi) return;
	// Native PaintBackground already owns the Surface context. Do not begin/end
	// another one or poll input; foreground native controls retain their input.
	SurfFillFlush(); SurfDrawColorInvalidate();
	MainUiDrawHome(); ++g_mainUiDrawCount;
	TraceDraw("underlay");
	SurfFillFlush(); SurfDrawColorInvalidate();
}
void MainUiPaintStartup(int mode){
 if(BackgroundOnly()||!g_mainUiDraw||g_mainUiUnderlay||!(mode&kPaintUiPanels))return;
 SurfFillFlush();SurfDrawingLease drawing;if(!drawing.ready){TraceDraw("startup-no-surface");return;}SurfDrawColorInvalidate();MainUiDrawHome();++g_mainUiDrawCount;
 TraceDraw("startup");
 SurfFillFlush();SurfDrawColorInvalidate();
}
void MainUiAfterPaint(int mode) {
    if(BackgroundOnly())return;
	if (g_mainUiUnderlay) return; // Drawn beneath native panels, never over them.
	if (!g_mainUiDraw || !(mode & kPaintUiPanels)) return;
	if (g_mainUiFontEpoch != g_sktFontEpoch && !MainUiEnsureFonts()) { TraceDraw("font-failed"); MainUiRestore(); return; }
	SurfFillFlush();
	SurfDrawingLease drawing;
	if (!drawing.ready) { TraceDraw("no-surface"); return; }
	SurfDrawColorInvalidate();
	if (g_mainUiQuitting) {
		MainUiDrawHome();
		TraceDraw("quit");
		++g_mainUiDrawCount;
		SurfFillFlush();
		SurfDrawColorInvalidate();
		return;
	}
	if(skmacro::EditorWanted()){
		MainUiInterruptInput(MainUiInputPause::HomeOnly);
		if(g_mainUiInputReady.load(std::memory_order_acquire)) { skmacro::DrawEditor(g_mainUiSw,g_mainUiSh); TraceDraw("macro"); }
		else TraceDraw("macro-paused");
		SurfFillFlush();SurfDrawColorInvalidate();return;
	}
	if(!g_mainUiInputReady.load(std::memory_order_acquire)){MenuCancelHudHold();if(g_menuVisible&&!g_menuParked){MenuPaintEngine();TraceDraw("menu-paused");}else {MainUiDrawHome();TraceDraw("home-paused");}++g_mainUiDrawCount;SurfFillFlush();SurfDrawColorInvalidate();return;}
	MenuPollPaintKeys(); MenuTick();
	if (g_menuVisible && !g_menuParked) {
		MainUiInterruptInput(MainUiInputPause::HomeOnly);
		MenuPaintEngine();
		TraceDraw("menu");
		++g_mainUiDrawCount;
	} else if (g_mainUiDraw) {
		MainUiPollHomeInput();
		if (g_mainUiDraw && !g_menuVisible) { MainUiDrawHome(); ++g_mainUiDrawCount; TraceDraw("home"); }
		else if (g_menuVisible) { MenuPaintEngine(); ++g_mainUiDrawCount; TraceDraw("menu"); }
	}
	SurfFillFlush();
	SurfDrawColorInvalidate();
}
