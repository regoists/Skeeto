#include "settings/skeeto_nativeui_settings.h"

#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

int g_nativeUiMenuSelection[2] = {};
SRWLOCK g_nativeUiConfigLock = SRWLOCK_INIT;
sknativeui::Config g_nativeUiConfig[2] = { sknativeui::Defaults(0), sknativeui::Defaults(1) };
std::atomic_uint g_nativeUiRevision[2]{ {1}, {1} };
std::atomic_uint g_nativeUiWanted{ 0 };
std::atomic_int g_nativeUiStatus[2]{};
std::atomic_uint g_nativeUiBindings[2]{};

static void NativeUiSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	char line[160];
	const int n = snprintf(line, sizeof(line), "%s=%s", key, value);
	if (n <= 0 || n >= (int)sizeof(line)) return;  // never apply a truncated record
	NativeUiLoadLine(line);
}

static void NativeUiClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	char key[48]{};
	for (int target = 0; target < 2; ++target) {
		for (int i = 0; i < sknativeui::Count; ++i) {
			if (!sknativeui::Applies((sknativeui::Field)i, target)) continue;
			snprintf(key, sizeof(key), "%s%s", sknativeui::Prefix(target), sknativeui::kFields[i].key);
			visit(ctx, key);
		}
	}
}

struct NativeUiSettingsReg {
	NativeUiSettingsReg() {
		SkeetoSettingsRegister({ "native_ui", &NativeUiSave, &NativeUiSettingsLoad, &NativeUiLoadDefaults, nullptr, 0, false, &NativeUiClaims });
	}
};
static NativeUiSettingsReg g_nativeUiSettingsReg;