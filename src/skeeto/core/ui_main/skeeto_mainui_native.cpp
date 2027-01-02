#include "ui_main/skeeto_mainui_native.h"

#include "bus/helpers/skeeto_interfaces.h"
#include "platform/skeeto_vgui_panel.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/main.generated.h"
#include "ui_main/skeeto_mainui_background.h"
#include "ui_main/skeeto_mainui_dispatch.h"
#include "ui_main/skeeto_mainui_editor.h"
#include "ui_main/skeeto_mainui_paint.h"
#include "ui_main/skeeto_mainui_paint_state.h"
#include "ui_main/skeeto_mainui_shell_state.h"

#include <cstdio>
#include <cstring>

char g_mainUiLastCommand[64]{};

// Paint-owned history survives a menu reset. Keep no user-provided command text.
static struct {
	const char* stage = nullptr;
	DWORD at = 0;
	int action = -1;
	int flyout = -1;
	unsigned count = 0;
	bool recovered = false;
} s_nativeFailure;

static bool SameFailedAction() {
	return !s_nativeFailure.recovered && s_nativeFailure.action == g_mainUiActionSource.action &&
	       s_nativeFailure.flyout == g_mainUiActionSource.flyout;
}

const wchar_t* MainUiNoticeText() {
	switch (g_mainUiNotice) {
	case MainUiInvalidInput:
		return UiText(UiId::MainUiEditorInvalid, L"内容无效或超长；请检查动作参数或主菜单方案格式。");
	case MainUiQueueBusy:
		return UiText(UiId::MainUiHubBusy, L"任务队列忙；请稍后重试。");
	case MainUiProfileApplied:
		return UiText(UiId::MainUiProfileApplied, L"主菜单方案已应用。");
	case MainUiIoError:
		return UiText(UiId::MainUiHubIoError, L"文件读取、写入或打开失败；请检查路径、文件与权限。");
	}

	const char* stage = s_nativeFailure.stage;
	if (stage && !strcmp(stage, "home-identity"))
		return UiText(UiId::MainUiHomeChanged, L"主界面已变化或暂不可用，请重新打开菜单。");
	if (stage && !strncmp(stage, "lobby-", 6))
		return UiText(UiId::MainUiLobbyFailed, L"大厅操作失败，请使用原版大厅入口。");
	if (stage && !strcmp(stage, "panel-missing"))
		return UiText(UiId::MainUiPanelMissing, L"原生面板暂不可用，请返回主菜单后重试。");
	if (stage && !strcmp(stage, "command-exception"))
		return UiText(UiId::MainUiActionFailed, L"原生操作执行异常，请使用原版菜单。");
	return UiText(UiId::MainUiNativeUnavailable, L"原生入口未通过兼容核验；可从原版主菜单入口操作。");
}

void MainUiFailureStatus(char* line, size_t size) {
	const auto& f = s_nativeFailure;
	snprintf(line, size, "mainmenu: last-stage=%s action=%d age-ms=%lu count=%u recovered=%d flyout=%d",
	         f.stage ? f.stage : "none", f.action, f.stage ? GetTickCount() - f.at : 0UL, f.count,
	         f.recovered ? 1 : 0, f.flyout);
}

bool MainUiNativeFailure(const char* stage) {
	auto& f = s_nativeFailure;
	const bool repeat = f.stage && SameFailedAction() && !strcmp(stage, f.stage);
	f.count = repeat ? f.count + 1 : 1;
	f.stage = stage;
	f.action = g_mainUiActionSource.action;
	f.flyout = g_mainUiActionSource.flyout;
	f.at = GetTickCount();
	f.recovered = false;
	MainUiReportAction(MainUiOperation::Native, false);
	char message[96];
	snprintf(message, sizeof(message), "failed stage=%s action=%d", stage, f.action);
	RuntimeEvent("MainUI", message);
	return false;
}

static void MainUiNativeSuccess(bool lobby) {
	auto& f = s_nativeFailure;
	if (f.stage && SameFailedAction() && lobby == !strncmp(f.stage, "lobby-", 6)) {
		f.recovered = true;
		RuntimeEvent("MainUI", "native-recovered");
	}
}

bool MainUiOpenNative(const char* command) {
	// Click/Enter edge on Paint thread, never a per-frame command or a worker call.
	// VGUI_Panel009::GetPanel(55) checks the module and returns the primary Panel.
	// Retail MainMenu::OnCommand is primary-vtable slot 96 (thiscall, ret 4).
	using GetPanelFn = void*(__thiscall*)(void*, unsigned int, const char*);
	using CommandFn = void(__thiscall*)(void*, const char*);
	static HMODULE checkedModule = nullptr;
	static uintptr_t expectedCommand = 0;
	HMODULE module = GetModuleHandleA("gameui.dll");
	if (!module) return MainUiNativeFailure("module-unavailable");
	if (!command || !command[0]) return MainUiNativeFailure("empty-command");
	if (!MainUiHomeMatches()) return MainUiNativeFailure("home-identity");
	if (module != checkedModule) {
		checkedModule = module;
		// Unique retail command dispatcher, verified against the current x86 DLL.
		expectedCommand = FindPat(
		    "gameui.dll",
		    "55 8B EC 81 EC CC 01 00 00 A1 ? ? ? ? 33 C5 89 45 FC 53 8B 5D 08 56 57 8B F1 89 9D 68 FE FF FF");
	}
	auto getPanel = (GetPanelFn)VGet(g_ipanel, 55);
	if (!expectedCommand) return MainUiNativeFailure("dispatcher-unavailable");
	if (!getPanel || !IsExec((void*)getPanel)) return MainUiNativeFailure("panel-api");
	__try {
		void* panel = getPanel(g_ipanel, g_mainUiHome, "GameUI");
		auto onCommand = panel ? (CommandFn)VGet(panel, 96) : nullptr;
		if (!onCommand || (uintptr_t)onCommand != expectedCommand || !IsExec((void*)onCommand)) {
			return MainUiNativeFailure(!panel                                    ? "panel-missing"
			                           : !onCommand                              ? "command-missing"
			                           : (uintptr_t)onCommand != expectedCommand ? "command-mismatch"
			                                                                     : "command-unavailable");
		}
		const bool server = !_stricmp(command, "OpenServerBrowser");
		MainUiHandOff(server ? MainUiDestination::ServerBrowser : MainUiDestination::Dialog);
		strncpy_s(g_mainUiLastCommand, command, _TRUNCATE);
		if (server) RuntimeEvent("MainUI", "server-browser dispatch");
		MainUiTraceAction("native-call", g_mainUiActionSource.action);
		onCommand(panel, command);
		MainUiTraceAction("native-return", g_mainUiActionSource.action);
		MainUiNativeSuccess(false);
		MainUiExpectPopup(!_stricmp(command, "SteamController") ? MainUiPopupSource::Controller
		                                                        : MainUiPopupSource::Dialog);
		MainUiReportAction(MainUiOperation::Native, true);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		MainUiPanelFault("native-command-fault", "command-exception");
		return false;
	}
}

struct MainUiLobbyNativeApi {
	void*(__cdecl* base)() = nullptr;
	void*(__cdecl* parse)(const char*, const char*, const char**) = nullptr;
	void*(__thiscall* open)(void*, const int*, void*, bool, void*) = nullptr;
	void(__thiscall* close)(void*, int) = nullptr;
	void(__thiscall* destroy)(void*) = nullptr;
};
static bool MainUiLobbyNativeBind(MainUiLobbyNativeApi* out) {
	static HMODULE checked = nullptr;
	static MainUiLobbyNativeApi api{};
	HMODULE module = GetModuleHandleA("gameui.dll");
	if (!module) return false;
	if (module != checked) {
		checked = module;
		api = MainUiLobbyNativeApi{};
		uintptr_t parse = FindPat(
		    "gameui.dll",
		    "6A 00 68 ? ? ? ? 68 ? ? ? ? E8 ? ? ? ? 8B 8E FC 02 00 00 83 C4 0C 68 ? ? ? ? 68 ? ? ? ? 8B F8");
		uintptr_t window = FindPat(
		    "gameui.dll",
		    "57 6A 01 8D 4D B8 6A 00 51 C7 45 B8 0B 00 00 00 E8 ? ? ? ? 8B C8 E8 ? ? ? ? 85 FF 0F 84 ? ? ? ? 8B CF E8 ? ? ? ?");

		auto target = [&](uintptr_t p) -> uintptr_t {
			if (!p || !IsExec((void*)p) || *(unsigned char*)p != 0xE8) return 0;
			int relative = 0;
			memcpy(&relative, (void*)(p + 1), 4);
			uintptr_t fn = p + 5 + relative;
			return BackgroundPtrInModule((void*)fn, module) && IsExec((void*)fn) ? fn : 0;
		};
		uintptr_t make = parse ? target(parse + 12) : 0, base = window ? target(window + 16) : 0,
		          open = window ? target(window + 23) : 0, free = window ? target(window + 38) : 0;
		uintptr_t close = window && BackgroundPtrInModule((void*)(window - 14), module) &&
		                          *(unsigned char*)(window - 14) == 0x6A && *(unsigned char*)(window - 13) == 0 &&
		                          target(window - 12) == base
		                      ? target(window - 5)
		                      : 0;
		if (make && base && open && free && close) {
			api.close = (decltype(api.close))close;
			api.parse = (decltype(api.parse))make;
			api.base = (decltype(api.base))base;
			api.open = (decltype(api.open))open;
			api.destroy = (decltype(api.destroy))free;
		}
	}
	if (!api.base) return false;
	if (out) *out = api;
	return true;
}
bool MainUiOpenLobbyPreset(const char* parameter) {
	// No command execution while importing/editing; this is reached by a click edge.
	if (!g_mainUiInputReady.load(std::memory_order_relaxed) || g_mainUiUnderlay || MainUiEditorActive() ||
	    g_mainUiConnected || g_mainUiInGame || g_mainUiLoading || !MainUiHomeMatches())
		return false;
	char settings[768]{};
	if (!MainUiLobbySettingsText(parameter, settings, sizeof(settings))) {
		MainUiReportAction(MainUiOperation::Command, false);
		return false;
	}
	MainUiLobbyNativeApi api{};
	if (!MainUiLobbyNativeBind(&api)) return MainUiNativeFailure("lobby-bind");
	// FromString allocates via GameUI's own KeyValues allocator; OpenWindow copies
	// synchronously through GameSettings::SetDataSettings. The caller then deletes.
	__try {
		void* manager = api.base();
		if (!manager || !IfaceAlive(manager)) return MainUiNativeFailure("lobby-manager");
		void* values = api.parse("Settings", settings, nullptr);
		if (!values) return MainUiNativeFailure("lobby-parse");
		MainUiHandOff(MainUiDestination::Dialog);
		// Match retail CreateGame: CloseAllWindows(0) before GameSettings.
		api.close(manager, 0);
		const int window = 11;
		void* panel = api.open(manager, &window, nullptr, true, values);
		api.destroy(values);
		if (!panel) return MainUiNativeFailure("lobby-open");
		MainUiNativeSuccess(true);
		snprintf(g_mainUiLastCommand, sizeof(g_mainUiLastCommand), "CreateLobby preset: %.60s", parameter);
		MainUiExpectPopup(MainUiPopupSource::Dialog);
		MainUiReportAction(MainUiOperation::Native, true);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		MainUiPanelFault("lobby-preset-fault", "lobby-exception");
		return false;
	}
}
