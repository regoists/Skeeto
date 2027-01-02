#include "settings/skeeto_nativeui_settings.h"

#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"

#include <cstdio>
#include <cstring>

static SRWLOCK g_nativeUiConfigLock = SRWLOCK_INIT;
static sknativeui::Config g_nativeUiConfig[2] = { sknativeui::Defaults(0), sknativeui::Defaults(1) };
std::atomic_uint g_nativeUiRevision[2]{ {1}, {1} };
std::atomic_uint g_nativeUiWanted{ 0 };
std::atomic_int g_nativeUiStatus[2]{};
std::atomic_uint g_nativeUiBindings[2]{};

sknativeui::Config NativeUiConfig(int target) {
	AcquireSRWLockShared(&g_nativeUiConfigLock);
	const auto c = g_nativeUiConfig[target];
	ReleaseSRWLockShared(&g_nativeUiConfigLock);
	return c;
}

static void NativeUiStore(int target, const sknativeui::Config& c) {
	AcquireSRWLockExclusive(&g_nativeUiConfigLock);
	g_nativeUiConfig[target] = c;
	g_nativeUiWanted.store(
		(g_nativeUiConfig[0].v[sknativeui::Enabled] ? 1u : 0u)
			| (g_nativeUiConfig[1].v[sknativeui::Enabled] ? 2u : 0u),
		std::memory_order_release);
	g_nativeUiRevision[target].fetch_add(1, std::memory_order_release);
	ReleaseSRWLockExclusive(&g_nativeUiConfigLock);
}

void NativeUiApplyEdit(int target, const sknativeui::Config& c) {
	NativeUiStore(target, c);
	RequestDeferredSettingsSave(GetTickCount() + 400);
}

static void NativeUiSave(SkeetoSettingsSnapshot& out) {
	sknativeui::Config copies[2];
	AcquireSRWLockShared(&g_nativeUiConfigLock);
	for (int t = 0; t < 2; ++t) copies[t] = g_nativeUiConfig[t];
	ReleaseSRWLockShared(&g_nativeUiConfigLock);
	for (int t = 0; t < 2; ++t) sknativeui::Save(out, copies[t], t);
}

static void NativeUiLoadDefaults() {
	for (int t = 0; t < 2; ++t) NativeUiStore(t, sknativeui::Defaults(t));
}

static void NativeUiSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	char line[160];
	const int n = snprintf(line, sizeof(line), "%s=%s", key, value);
	if (n <= 0 || n >= (int)sizeof(line)) return;  // never apply a truncated record
	for (int t = 0; t < 2; ++t) {
		auto c = NativeUiConfig(t);
		if (sknativeui::ReadLine(c, t, line)) {
			NativeUiStore(t, c);
			return;
		}
	}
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