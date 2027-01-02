#include "platform/skeeto_launch_options.h"

#include <Windows.h>
#include <shellapi.h>
#include <cstring>
#include <cwchar>

// Value-bearing switches follow Win32 argument quoting. First occurrence wins,
// including a malformed value. Do not consume the next token as it may be a switch.
LaunchOptions ReadLaunchOptions() {
	LaunchOptions options;
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	if (!argv) return options;
	for (int i = 1; i < argc; ++i) {
		const auto* value = i + 1 < argc ? argv[i + 1] : nullptr;
		if (options.language == LaunchLanguage::Detect && value && !_wcsicmp(argv[i], L"-language")) {
			options.language = !_wcsicmp(value, L"english") ? LaunchLanguage::English : LaunchLanguage::Other;
			continue;
		}
		int* target = nullptr;
		if (!_wcsicmp(argv[i], L"-skeeto_necola")) target = &options.necola;
		else if (!_wcsicmp(argv[i], L"-skeeto_plugin_platform")) target = &options.pluginPlatform;
		else if (!_wcsicmp(argv[i], L"-skeeto_particle_platform")) target = &options.particlePlatform;
		if (!target || *target != -1) continue;
		if (value && !wcscmp(value, L"1")) *target = 1;
		else if (value && !wcscmp(value, L"0")) *target = 0;
		else *target = -2;
	}
	LocalFree(argv);
	return options;
}

// Existing standalone flags use raw command-line boundaries, including the
// opening quote accepted before a flag. Keep them separate from value parsing.
bool CmdLineHasFlag(const char* flag) {
	if (!flag || !flag[0]) return false;
	const char* cmd = GetCommandLineA();
	if (!cmd || !cmd[0]) return false;
	const size_t n = strlen(flag);
	for (const char* p = cmd; *p; ++p) {
		if (_strnicmp(p, flag, n) != 0) continue;
		const char next = p[n];
		const bool boundary =
			 next == 0 || next == ' ' || next == '\t' || next == '\r' || next == '\n';
		if (!boundary) continue;
		if (p > cmd) {
			const char prev = p[-1];
			if (prev != ' ' && prev != '\t' && prev != '"')
				continue;
		}
		return true;
	}
	return false;
}
