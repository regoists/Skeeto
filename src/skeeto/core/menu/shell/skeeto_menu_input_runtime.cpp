#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/system/skeeto_sound_volume_runtime.h"
#include "menu/shell/skeeto_menu_input_bus_externs.h"
#include "menu/shell/skeeto_menu_paint_engine.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_shell_pages.h"
#include "menu/shell/skeeto_menu_shell_externs.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_ui_text.h"
#include "shared/skeeto_render_effects.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "settings/skeeto_nativeui_settings.h"
#include "nativeui/skeeto_nativeui_game_menu.h"
#include "ui_main/skeeto_mainui_paint_state.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "navigation/skeeto_navigation.h"
#include "view/skeeto_viewmodel_runtime.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "platform/skeeto_background.h"
#include "hud/satellite/skeeto_clock_hud.h"
#include "menu/pages/skeeto_feedback_picker.h"
#include "menu/pages/skeeto_navigation_menu.h"
#include "menu/pages/skeeto_supply_radar_menu.h"
#include "menu/pages/skeeto_skeeto_script_menu.h"
#include "menu/pages/skeeto_sound_volume_menu.h"
#include "menu/pages/skeeto_client_convenience_menu.h"
#include "menu/pages/skeeto_local_listen_menu.h"
#include "menu/pages/skeeto_interact_scan_menu.h"
#include "menu/pages/skeeto_plugins_menu.h"
#include "menu/pages/skeeto_clock_hud_menu.h"

static HWND g_menuHwnd = nullptr;
static DWORD g_menuWndTid = 0;
static int g_menuLastPx = INT_MIN, g_menuLastPy = INT_MIN, g_menuLastPw = 0, g_menuLastPh = 0;
HDC g_menuPaintDc = nullptr;
DWORD g_menuPaintTid = 0;
static HDC g_menuMemDc = nullptr;
static HBITMAP g_menuMemBmp = nullptr;
static HGDIOBJ g_menuMemOld = nullptr;
static int g_menuMemW = 0, g_menuMemH = 0;
static const wchar_t* kMenuClass = L"SkeetoMenuWnd";

static int g_menuChoiceDigit = 0;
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

static void MenuOnVk(DWORD vk) {
	if (!g_menuVisible || g_menuParked) return;
	if(vk=='R' && g_menuPage==kMenuPagePluginPage){PluginMenuRefresh();return;}
	MenuMarkDirty();
	if (vk == VK_ESCAPE) {
		MenuToggle();
		return;
	}
	if (vk == VK_OEM_4) {
		if (!g_optForceMenuBind) return;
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

static void MenuReleaseBackbuffer() {
	if (g_menuMemDc) {
		if (g_menuMemOld)
			SelectObject(g_menuMemDc, g_menuMemOld);
		g_menuMemOld = nullptr;
		if (g_menuMemBmp)
			DeleteObject(g_menuMemBmp);
		g_menuMemBmp = nullptr;
		DeleteDC(g_menuMemDc);
		g_menuMemDc = nullptr;
		g_menuMemW = 0;
		g_menuMemH = 0;
	}
}

static bool MenuEnsureBackbuffer(int w, int h) {
	if (w < 8 || h < 8)
		return false;
	if (g_menuMemDc && g_menuMemBmp && g_menuMemW == w && g_menuMemH == h)
		return true;
	MenuReleaseBackbuffer();
	BITMAPINFO bi{};
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = w;
	bi.bmiHeader.biHeight = -h;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	g_menuMemDc = CreateCompatibleDC(nullptr);
	if (!g_menuMemDc)
		return false;
	void* bits = nullptr;
	g_menuMemBmp = CreateDIBSection(g_menuMemDc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!g_menuMemBmp) {
		DeleteDC(g_menuMemDc);
		g_menuMemDc = nullptr;
		return false;
	}
	g_menuMemOld = SelectObject(g_menuMemDc, g_menuMemBmp);
	g_menuMemW = w;
	g_menuMemH = h;
	return true;
}

static void MenuPaintGdi(HWND hwnd) {
	PAINTSTRUCT ps{};
	HDC hdc = BeginPaint(hwnd, &ps);
	RECT rc{};
	GetClientRect(hwnd, &rc);
	const int w = rc.right - rc.left;
	const int h = rc.bottom - rc.top;
	HDC mem = nullptr;
	if (MenuEnsureBackbuffer(w, h))
		mem = g_menuMemDc;

	g_menuPaintTid = GetCurrentThreadId();
	g_menuPaintDc = mem ? mem : hdc;
	MenuPaintEngine();
	g_menuPaintDc = nullptr;
	g_menuPaintTid = 0;

	if (mem)
		BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
	EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK MenuWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
	switch (msg) {
	case WM_PAINT:
		MenuPaintGdi(hwnd);
		return 0;
	case WM_ERASEBKGND:
		return 1;
	case WM_NCHITTEST:
		return HTTRANSPARENT;
	case WM_MOUSEACTIVATE:
		return MA_NOACTIVATE;
	case WM_ACTIVATE:
	case WM_SETFOCUS:
	case WM_NCACTIVATE:
		return TRUE;
	case WM_DESTROY:
		if (hwnd == g_menuHwnd) {
			g_menuHwnd = nullptr;
			g_menuWndTid = 0;
			g_menuLastPx = INT_MIN;
		}
		return 0;
	default:
		return DefWindowProcW(hwnd, msg, wp, lp);
	}
}

void MenuShellApplyLayeredAlpha() {
	if (!g_menuHwnd) return;
	int a = UiBgA();
	if (a < 140) a = 140;
	if (a > 245) a = 245;
	static HWND s_hwnd = nullptr;
	static int s_a = -1;
	if (s_hwnd == g_menuHwnd && s_a == a) return;
	s_hwnd = g_menuHwnd;
	s_a = a;
	SetLayeredWindowAttributes(g_menuHwnd, 0, (BYTE)a, LWA_ALPHA);
}

static void MenuSyncWindowPos() {
	if (!g_menuHwnd) return;
	MenuUpdateScale();
	g_gameHwnd = FindGameWindow();
	if (!g_gameHwnd) return;
	POINT pt{ g_menuOx, g_menuOy };
	ClientToScreen(g_gameHwnd, &pt);
	if (pt.x == g_menuLastPx && pt.y == g_menuLastPy
		&& g_menuW == g_menuLastPw && g_menuH == g_menuLastPh)
		return;
	g_menuLastPx = pt.x;
	g_menuLastPy = pt.y;
	g_menuLastPw = g_menuW;
	g_menuLastPh = g_menuH;
	SetWindowPos(g_menuHwnd, HWND_TOPMOST, pt.x, pt.y, g_menuW, g_menuH,
		SWP_NOACTIVATE | SWP_NOOWNERZORDER);
	MenuMarkDirty();
}

static void MenuEnsureWindow() {
	if (g_paintTid && GetCurrentThreadId() != g_paintTid)
		return;
	if (g_menuHwnd && IsWindow(g_menuHwnd)) return;

	WNDCLASSEXW wc{};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = MenuWndProc;
	wc.hInstance = g_self ? g_self : GetModuleHandleW(nullptr);
	wc.lpszClassName = kMenuClass;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	RegisterClassExW(&wc);

	MenuUpdateScale();
	g_gameHwnd = FindGameWindow();
	g_menuHwnd = CreateWindowExW(
		WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
		kMenuClass, L"",
		WS_POPUP,
		40, 120, g_menuW, g_menuH,
		nullptr, nullptr, wc.hInstance, nullptr);
	if (!g_menuHwnd) {
		Log("menu ERROR: CreateWindowEx failed err=%lu", GetLastError());
		return;
	}
	g_menuWndTid = GetCurrentThreadId();
	g_menuLastPx = INT_MIN;
	MenuShellApplyLayeredAlpha();
	ShowWindow(g_menuHwnd, SW_HIDE);
	Log("menu Win32 window hwnd=%p game=%p scale=%.2f %dx%d tid=%lu",
		(void*)g_menuHwnd, (void*)g_gameHwnd, g_menuScale, g_menuW, g_menuH,
		(unsigned long)g_menuWndTid);
}

void MenuDestroyWindow() {
	HWND h = g_menuHwnd;
	if (h) {
		if (g_menuWndTid && GetCurrentThreadId() != g_menuWndTid) {
			PostMessageW(h, WM_CLOSE, 0, 0);
			g_menuHwnd = nullptr;
			g_menuWndTid = 0;
			g_menuLastPx = INT_MIN;
		} else {
			g_menuHwnd = nullptr;
			g_menuWndTid = 0;
			g_menuLastPx = INT_MIN;
			DestroyWindow(h);
		}
	}
	MenuReleaseBackbuffer();
	if (g_menuGdiFont) {
		DeleteObject(g_menuGdiFont);
		g_menuGdiFont = nullptr;
		g_menuGdiFontTall = 0;
	}
}

static void MenuPumpMessages() {
	if (!g_menuHwnd) return;
	if (g_menuWndTid && GetCurrentThreadId() != g_menuWndTid) return;
	MSG msg{};
	int n = 0;
	while (n < 8 && PeekMessageW(&msg, g_menuHwnd, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
		++n;
	}
}

static void MenuShow(bool show) {
	g_menuParked = false;
	if (show)
		Log("menu Win32 overlay on");
}

void MenuForceClose() {
	MenuDiscoveryCancelInput();
	MenuReturnReset();
	if (!g_menuVisible && !g_menuParked) {
		if (g_menuHwnd) MenuDestroyWindow();
		return;
	}
	g_menuVisible = false;
	g_menuParked = false;
	g_menuPage = 0;
	g_menuIgnoreOpenUntil = GetTickCount() + 300;
	MenuShow(false);
	if (g_menuHwnd) MenuDestroyWindow();
	Log("necola-dlc menu force-close (left game / main menu)");
}

void MenuToggle() {
	g_menuChoiceDigit = 0;
	MenuDiscoveryCancelInput();
	g_menuCmdStamp = GetTickCount();
	if (g_menuVisible) {
		MenuReturnReset();
		g_menuVisible = false;
		g_menuIgnoreOpenUntil = GetTickCount() + 300;
		Log("necola-dlc menu close page=%d", g_menuPage);
		if (g_engine && EngInGame())
			EngClientCmd("play buttons/button11");
		MenuShow(false);
		return;
	}
	if (!g_engine || (!(EngConnected() && EngInGame())
		&& !g_mainUiInputReady.load(std::memory_order_acquire))) return;
	if (!SkeetoFeaturesOn()) return;
	if (GetTickCount() < g_menuIgnoreOpenUntil) return;
	MenuReturnReset();
	g_menuVisible = true;
	g_menuPage = 0;
	g_menuSub = 0;
	g_menuPagePrev = -1;
	g_menuIgnoreOpenUntil = GetTickCount() + 200; // ignore still-held [
	MenuMarkDirty();
	Log("necola-dlc menu open page=%d", g_menuPage);
	EngClientCmd("play buttons/button14");
	MenuShow(true);
}

// 控制台命令专用：打开菜单并直接跳到指定页面；若已停留在该页则再触发一次即关闭。
// 打开条件与 MenuToggle 一致，返回栈清空，使 0/Esc 走默认回根页/关闭逻辑。
void MenuOpenPage(int target) {
	g_menuChoiceDigit = 0;
	MenuDiscoveryCancelInput();
	g_menuCmdStamp = GetTickCount();
	if (g_menuVisible && g_menuPage == target) {
		MenuReturnReset();
		g_menuVisible = false;
		g_menuIgnoreOpenUntil = GetTickCount() + 300;
		Log("necola-dlc menu close page=%d", g_menuPage);
		if (g_engine && EngInGame())
			EngClientCmd("play buttons/button11");
		MenuShow(false);
		return;
	}
	if (!g_engine || (!(EngConnected() && EngInGame())
		&& !g_mainUiInputReady.load(std::memory_order_acquire))) return;
	if (!SkeetoFeaturesOn()) return;
	if (GetTickCount() < g_menuIgnoreOpenUntil) return;
	MenuReturnReset();
	g_menuVisible = true;
	g_menuPage = target;
	g_menuSub = 0;
	g_menuPagePrev = -1;
	g_menuIgnoreOpenUntil = GetTickCount() + 200;
	MenuMarkDirty();
	Log("necola-dlc menu open page=%d", target);
	EngClientCmd("play buttons/button14");
	MenuShow(true);
}

static void MenuProcessKeyImpl(int digit) {
	if (!g_menuVisible) return;
	MenuSubSync();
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
		MenuMarkDirty();
		EngClientCmd("play buttons/button14");
		return;
	}
	const int parentPage = g_menuPage;
	const int parentSub = g_menuSub;
	const int parentNavSelection = g_navMenuSel;
	const int parentAnchor = MenuDiscoveryAnchor();
	if (digit == 0 && MenuReturnDepth() > 0) {
		const MenuReturnFrame* peek = MenuReturnStackSlot(MenuReturnDepth() - 1);
		if (peek && peek->childPage == parentPage && peek->parentPage == kMenuPageSearch)
			g_menuPage = peek->parentPage;
		else MenuProcessKeyImpl(digit);
	} else MenuProcessKeyImpl(digit);
	MenuReturnApplyPending();
	if (!g_menuVisible || g_menuParked) {
		MenuReturnReset();
		return;
	}
	const int childPage = g_menuPage;
	if (childPage == parentPage) return;
	if (digit == 0) {
		if (MenuReturnDepth() == 0 && childPage == kMenuPageRoot) {
			const int sub = MenuShellRootSubForTargetPage(parentPage);
			if (sub >= 0) { g_menuSub = sub; g_menuPagePrev = kMenuPageRoot; }
		}
		if (MenuReturnDepth() > 0) {
			const MenuReturnFrame* slot = MenuReturnStackSlot(MenuReturnDepth() - 1);
			if (slot && slot->childPage == parentPage) {
				const MenuReturnFrame frame = *slot;
				MenuReturnSetDepth(MenuReturnDepth() - 1);
				g_menuPage = frame.parentPage;
				g_menuSub = frame.parentSub;
				g_menuPagePrev = frame.parentPage;
				g_navMenuSel = frame.parentNavSelection;
				MenuDiscoveryRestore(frame);
				MenuMarkDirty();
			} else {
				MenuReturnReset();
			}
		}
		return;
	}
	if (MenuReturnDepth() < kMenuReturnStackCapacity) {
		MenuReturnFrame* frame = MenuReturnStackSlot(MenuReturnDepth());
		if (frame) {
			*frame = {parentPage, parentSub, parentNavSelection, childPage, parentAnchor, {}};
			if (parentPage == kMenuPageSearch)
				MenuDiscoveryCopyQuery(frame->discoveryQuery, _countof(frame->discoveryQuery));
			MenuReturnSetDepth(MenuReturnDepth() + 1);
		}
	} else {
		MenuReturnReset();
	}
}

// </> 翻页：仅多子页页生效（HUD 编辑页方向键留给挪 HUD，不会进这里）
static void MenuSubTurn(int delta) {
	const int n = MenuPageSubCount(g_menuPage);
	if (n <= 1) return;
	g_menuSub = (g_menuSub + delta + n) % n;
	g_menuChoiceDigit = 0;
	g_navMenuSel = NavMenuPageFirstSetting(g_menuPage, g_menuSub);
	g_radarMenuSel = RadarMenuSettingIndex(g_menuPage, g_menuSub, 0);
	if (g_menuPage == kMenuPageViewModel) ViewModelMenuSyncSubPage(g_menuSub);
	MenuMarkDirty();
	EngClientCmd("play buttons/button14");
	Log("menu: page=%d sub=%d/%d", g_menuPage, g_menuSub, n);
}

void MenuAdjustSoundVolume(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageSoundVolume) return;
	if (!SoundVolumeSelectionVisible(g_menuSub, g_soundVolumeMenuSel)) return;
	int* value = SoundVolumePercentPtr(g_soundVolumeMenuSel);
	if (!value) return;
	*value += delta;
	ClientUxSettingsClampVolumes();
	AudioMixerPushConVars();
	SaveSettings();
	Log("menu: classifiedSoundVolume selection=%d value=%d", g_soundVolumeMenuSel, *value);
	EngClientCmd("play buttons/button14");
}

void MenuAdjustAudioMixerAux(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageSoundVolume) return;
	if (!SoundVolumeAuxSelectionVisible(g_menuSub, g_soundVolumeAuxSel)) return;
	const SoundVolumeAuxMenuItem* item = SoundVolumeAuxItemForSelection(g_soundVolumeAuxSel);
	if (!item || item->action == SoundVolumeAuxAction::OpenDspLock) return;
	const SoundVolumeAuxAction action = item->action;
	if (action == SoundVolumeAuxAction::AdjustHitFeedback) {
		g_optSfxVol += delta;
		MenuShellClampSfxVol();
		AudioMixerPushConVars();
	} else if (action == SoundVolumeAuxAction::AdjustLastMusic) {
		LastMusicAdjustVolume(delta);
	} else if (action == SoundVolumeAuxAction::AdjustSafeMusic) {
		SafeMusicAdjustVolume(delta);
	} else {
		g_backgroundVolume += delta;
		if (g_backgroundVolume < 0) g_backgroundVolume = 0;
		if (g_backgroundVolume > 100) g_backgroundVolume = 100;
		SkeetoBackgroundSetVolume(g_backgroundVolume);
		BackgroundPushVolumeConVar(g_backgroundVolume);
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustFlashlightBrightness(int delta);

void MenuAdjustFlashlightBrightnessForMenu(int delta) {
	MenuAdjustFlashlightBrightness(delta);
}

static void MenuAdjustFlashlightBrightness(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageForceCvar || g_menuSub != 0) return;
	g_clientFlashlightBrightnessQ += delta;
	if (g_clientFlashlightBrightnessQ < 0) g_clientFlashlightBrightnessQ = 0;
	if (g_clientFlashlightBrightnessQ > 12) g_clientFlashlightBrightnessQ = 12;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	Log("menu: flashlightBrightness=%.2f", (double)g_clientFlashlightBrightnessQ * 0.25);
	EngClientCmd("play buttons/button14");
}

void MenuAdjustViewRoll(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageViewRollSetup) return;
	if (g_viewRollAdjSel == 1) {
		g_optLocalViewRollSpeed += delta * 10;
		ClampLocalViewRollSpeed();
		Log("menu: localViewRollSpeed=%d on=%d", g_optLocalViewRollSpeed, g_optLocalViewRoll ? 1 : 0);
	} else {
		g_optLocalViewRollAngle += delta;
		ClampLocalViewRollAngle();
		Log("menu: localViewRollAngle=%d on=%d", g_optLocalViewRollAngle, g_optLocalViewRoll ? 1 : 0);
	}
	ClientUxApplyViewRoll(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

void MenuAdjustDissolveMs(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageDissolveSetup) return;
	int v = g_optClientDissolveMs + delta;
	if (v < kDissMsMin) v = kDissMsMin;
	if (v > kDissMsMax) v = kDissMsMax;
	if (v == g_optClientDissolveMs) return;
	g_optClientDissolveMs = v;
	SaveSettings();
	Log("menu: clientDissolveMs=%d", g_optClientDissolveMs);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustLocalDebugFootsteps(int delta) {
	if (!ListenDetectHost()) return;
	int level = g_optLocalDebugFootsteps;
	if (level < 1 || level > 3) level = 1;
	else level = 1 + ((level - 1 + (delta < 0 ? 2 : 1)) % 3);
	g_optLocalDebugFootsteps = level;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustUiBgAlpha(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageMenuStyle) return;
	g_uiBgAlpha += delta;
	MenuShellClampStyle();
	SaveSettings();
	Log("menu: uiBgAlpha=%d", g_uiBgAlpha);
	MenuShellApplyLayeredAlpha();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustElimOffset(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageElimHud) return;
	g_elimOffX += delta;
	ClampElimHud();
	SaveSettings();
	Log("menu: elimOffX=%d", g_elimOffX);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustElimFont(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageElimHud) return;
	g_elimFont += delta;
	ClampElimHud();
	ElimInvalidateFont();
	SaveSettings();
	Log("menu: elimFont=%d", g_elimFont);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustClockFont(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageWorldClock) return;
	g_clockFont += delta;
	ClampClockHud();
	ClockInvalidateFont();
	SaveSettings();
	Log("menu: clockFont=%d", g_clockFont);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustSpeedFont(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageSpeed) return;
	g_speedFont += delta;
	ClampSpeedHud();
	ElimHudInvalidateSpeedTimerFonts();
	SaveSettings();
	Log("menu: speedFont=%d", g_speedFont);
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustTimerFont(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageRoundTimer) return;
	g_timerFont += delta;
	ClampTimerHud();
	ElimHudInvalidateSpeedTimerFonts();
	SaveSettings();
	Log("menu: timerFont=%d", g_timerFont);
	EngClientCmd("play buttons/button14");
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
		g_radarEditRequest.store(-1, std::memory_order_release); return;
	}
	if (!g_paintInGame.load(std::memory_order_relaxed)) g_radarEditRequest.store(-1, std::memory_order_release);
	if (!g_paintInGame.load(std::memory_order_relaxed)
		&& !g_mainUiInputReady.load(std::memory_order_acquire)) return;
	if (!g_gameHwnd || !IsWindow(g_gameHwnd))
		g_gameHwnd = FindGameWindow();
	HWND fg = GetForegroundWindow();
	if (!fg || !g_gameHwnd || fg != g_gameHwnd) {
		g_radarEditRequest.store(-1, std::memory_order_release);
		if (skeeto_nav::RadarEditing()) skeeto_nav::RadarEndEdit();
		if (skeeto_nav::Editing()) {
			skeeto_nav::EndEdit();
			RequestDeferredSettingsSave(GetTickCount() + 400u);
		}
		return;
	}

	const int radarRequest = g_radarEditRequest.load(std::memory_order_acquire);
	if (radarRequest >= 0 && (!g_optSupplyRadar || !g_paintInGame.load(std::memory_order_relaxed)
		|| g_menuVisible || HudCustomHidden() || !RadarMenuItemEnabled((unsigned)radarRequest)))
		g_radarEditRequest.store(-1, std::memory_order_release);
	else if (radarRequest >= 0 && !g_paintGameUiVisible.load(std::memory_order_relaxed) && !BackgroundConsoleOpen()) {
		g_radarEditRequest.store(-1, std::memory_order_release);
		skeeto_nav::RadarBeginEdit((unsigned)radarRequest);
	}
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
			|| (g_optForceMenuBind && MenuKeyEdge(VK_OEM_4, &bracket));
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

	const bool bracketPressed = MenuKeyEdge(VK_OEM_4, &pOem4);
	if (g_optForceMenuBind && bracketPressed && GetTickCount() >= g_menuIgnoreOpenUntil) {
		if (GetTickCount() - g_menuCmdStamp >= 120)
			MenuToggle();
	}
	if (!g_optForceMenuBind) {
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
	if (g_menuPage != kMenuPageFeedbackPicker && MenuPageSubCount(g_menuPage) > 1) {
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
	// 自由组合页的非数字键：方向键/F/C/V。
	if (g_menuPage == kMenuPageFeedbackPicker) {
		static bool pPicker[7]{};
		const int pickerVk[7] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, 'F', 'C', 'V'};
		for (int k = 0; k < _countof(pickerVk); ++k)
			if (MenuKeyEdge(pickerVk[k], &pPicker[k]))
				FeedbackPickerKey(pickerVk[k]);
	}
}

// Holds move the current page's HUD: immediately, then every 40 ms after 220 ms.
// A hold belongs to the page it started on: after a page change, park or close,
// arrows are ignored until all of them have been released.
static void MenuTickHudMove() {
	static DWORD start = 0;
	static DWORD last = 0;
	static int heldPage = -1;
	static bool waitRelease = false;
	if (!g_menuVisible || g_menuParked) {
		heldPage = -1;
		return;
	}
	if (heldPage != g_menuPage) {
		heldPage = g_menuPage;
		start = 0;
		waitRelease = true;
	}
	const MenuMoveOp move = MenuRouteMove(g_menuPage);
	if (!move) return;
	int dx = 0, dy = 0;
	if (GetAsyncKeyState(VK_UP) & 0x8000) dy -= 1;
	if (GetAsyncKeyState(VK_DOWN) & 0x8000) dy += 1;
	if (GetAsyncKeyState(VK_LEFT) & 0x8000) dx -= 1;
	if (GetAsyncKeyState(VK_RIGHT) & 0x8000) dx += 1;
	if (!dx && !dy) {
		start = 0;
		waitRelease = false;
		return;
	}
	if (waitRelease) return;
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

void MenuTick() {
	if (!g_run.load(std::memory_order_relaxed)) {
		MenuForceClose();
		return;
	}
	// Worker may park via Win32 focus only. When g_paintTid is set, never EngInGame().
	const bool ingame = g_paintTid
		? g_paintInGame.load(std::memory_order_relaxed)
		: (g_engine && EngInGame());
	if (!g_engine || (!ingame && !g_mainUiMenuContext.load(std::memory_order_acquire))) {
		MenuForceClose();
		return;
	}
	if (!SkeetoFeaturesOn()) {
		MenuForceClose();
		return;
	}
	if (!g_menuVisible)
		return;
	// While stock dialogs/console own the main menu, park our settings too.
	// Worker reads only Paint-published flags and cannot unpark over a dialog.
	if (!ingame && g_mainUiMenuContext.load(std::memory_order_acquire)
		&& !g_mainUiInputReady.load(std::memory_order_acquire) && !MenuDiscoveryOwnsFocus(GetForegroundWindow())) {
		g_menuParked = true; return;
	}

	if (!g_gameHwnd || !IsWindow(g_gameHwnd))
		g_gameHwnd = FindGameWindow();
	HWND fg = GetForegroundWindow();
	const bool otherApp = (!fg || !g_gameHwnd || fg != g_gameHwnd) && !MenuDiscoveryOwnsFocus(fg);
	if (otherApp) {
		if (!g_menuParked) {
			g_menuParked = true;
			Log("menu parked (other app focused)");
		}
	} else if (g_menuParked) {
		g_menuParked = false;
		Log("menu unparked");
	}
	MenuTickHudMove();
	// Destroy any leftover 1.4.5 Win32 menu HWND (engine draw needs none).
	if (g_menuHwnd)
		MenuDestroyWindow();
}

