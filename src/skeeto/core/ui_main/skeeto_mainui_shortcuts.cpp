#include "ui_main/skeeto_mainui_shortcuts.h"
#include "ui_main/skeeto_mainui_preferences.h"
#include "bus/helpers/skeeto_engine_commands.h"

#include "platform/skeeto_source_keys.h"
#include "shared/ui_ids/main.generated.h"
#include "shared/skeeto_runtime.h"

#include <cstdio>
#include <cstring>
#include <cwchar>

static MainUiShortcutState s_shortcuts;
const MainUiShortcutState& g_mainUiShortcuts = s_shortcuts;
static bool s_seedHotkeys = true;
static DWORD g_mainUiBindingsAt = 0;
static bool g_mainUiCaptureKeys[256]{};

void MainUiCancelKeyCapture(bool reseed) {
	s_shortcuts.capture = -1;
	if (reseed) s_seedHotkeys = true;
}

void MainUiApplyShortcutProfile(bool startup, bool fixed) {
	// A shared layout must not change local bindings or the fixed key policy.
	if (startup) s_shortcuts.fixed = fixed;
	MainUiCancelKeyCapture(true);
}

void MainUiToggleFixedShortcuts() {
	s_shortcuts.fixed = !s_shortcuts.fixed;
	g_mainUiBindingsAt = 0;
	// The numbered menu can switch policy while homepage input is suspended.
	MainUiCancelKeyCapture(true);
	MainUiSettingsChanged();
}

static const char* kMainUiShortcutCommands[] = {
	"skeeto_mainmenu_native", "skeeto_mainmenu_home", "skeeto_mainmenu_edit"
};
bool MainUiRefreshBindings() {
	if (!g_ready.load(std::memory_order_relaxed)) return false;
	const DWORD now = GetTickCount();
	if (g_mainUiBindingsAt && now - g_mainUiBindingsAt < 200u) return false;
	g_mainUiBindingsAt = now;

	int* values[] = { &s_shortcuts.nativeKey, &s_shortcuts.homeKey, &s_shortcuts.editorKey };
	bool changed = false;
	for (int i = 0; i < 3; ++i) {
		const int vk = s_shortcuts.fixed
			? VK_F3 + i : SourceBindingVirtualKey(EngLookupBinding(kMainUiShortcutCommands[i]));
		if (vk != *values[i]) {
			*values[i] = vk;
			changed = true;
		}
	}
	if (changed) s_seedHotkeys = true;
	return changed;
}

MainUiShortcutKeys MainUiShortcutPresses(MainUiShortcutKeys down, bool paused) {
	static MainUiShortcutKeys held{};
	MainUiShortcutKeys pressed{};
	if (!s_seedHotkeys && !paused) {
		pressed.native = down.native && !held.native;
		pressed.home = down.home && !held.home;
		pressed.editor = down.editor && !held.editor;
	}
	held = down;
	s_seedHotkeys = paused;
	return pressed;
}

static bool MainUiBindShortcut(int which, int vk) {
	const char* keyName = SourceBindingKeyName(vk);
	if (vk && !keyName) return false;
	const char* old = EngLookupBinding(kMainUiShortcutCommands[which]);
	char prior[32]{};
	if (old && strlen(old) < sizeof(prior)) strcpy_s(prior, old);

	// Only clear this command's binding; never clear an unrelated key assignment.
	if (prior[0]) {
		char command[64]{};
		snprintf(command, sizeof(command), "unbind \"%s\"", prior);
		EngClientCmdUnrestricted(command);
	}
	if (keyName) {
		char command[96]{};
		snprintf(command, sizeof(command), "bind %s %s", keyName, kMainUiShortcutCommands[which]);
		EngClientCmdUnrestricted(command);
	}
	g_mainUiBindingsAt = 0;
	MainUiSettingsChanged();
	return true;
}

const wchar_t* MainUiKeyLabel(int key) {
	static wchar_t labels[256][48]{};
	if (!key) return UiText(UiId::MainUiUnbound, L"未绑定");
	if (key < 0 || key > 255) return L"--";
	if (!labels[key][0]) {
		const UINT scan = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
		LONG code = static_cast<LONG>(scan << 16);
		if (key == VK_INSERT || key == VK_DELETE || key == VK_HOME || key == VK_END
			|| key == VK_PRIOR || key == VK_NEXT || (key >= VK_LEFT && key <= VK_DOWN))
			code |= 1 << 24;
		if (!GetKeyNameTextW(code, labels[key], 48))
			swprintf_s(labels[key], L"VK %d", key);
	}
	return labels[key];
}

static void MainUiSeedCapturedKeys() {
	for (int key = 0; key < 256; ++key)
		g_mainUiCaptureKeys[key] = (GetAsyncKeyState(key) & 0x8000) != 0;
}

bool MainUiStartKeyCapture(int which) {
	if (s_shortcuts.fixed) return false;
	s_shortcuts.capture = which;
	MainUiSeedCapturedKeys();
	return true;
}

MainUiCaptureResult MainUiCaptureInput(bool reseed) {
	if (s_shortcuts.capture < 0) return MainUiCaptureResult::Inactive;
	if (reseed) {
		MainUiSeedCapturedKeys();
		return MainUiCaptureResult::Listening;
	}
	for (int key = VK_BACK; key < 256; ++key) {
		const bool down = (GetAsyncKeyState(key) & 0x8000) != 0;
		const bool edge = down && !g_mainUiCaptureKeys[key];
		g_mainUiCaptureKeys[key] = down;
		if (!edge || key == VK_SHIFT || key == VK_CONTROL || key == VK_MENU || (key >= VK_LSHIFT && key <= VK_RMENU))
			continue;
		if (key != VK_ESCAPE) {
			const int chosen = key == VK_BACK || key == VK_DELETE ? 0 : key;
			if (!MainUiBindShortcut(s_shortcuts.capture, chosen)) continue;
		}
		MainUiCancelKeyCapture(true);
		return key == VK_ESCAPE ? MainUiCaptureResult::Cancelled : MainUiCaptureResult::Changed;
	}
	return MainUiCaptureResult::Listening;
}
