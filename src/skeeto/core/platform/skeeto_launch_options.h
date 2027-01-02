#pragma once

enum class LaunchLanguage { Detect, English, Other };

struct LaunchOptions {
	// Preserve the diagnostic distinction between absent (-1) and invalid (-2).
	int necola = -1;
	int pluginPlatform = -1;
	int particlePlatform = -1;
	LaunchLanguage language = LaunchLanguage::Detect;
};

LaunchOptions ReadLaunchOptions();
bool CmdLineHasFlag(const char* flag);
constexpr bool LaunchOverrideEnabled(int value, bool saved) {
	return value >= 0 ? value != 0 : saved;
}
