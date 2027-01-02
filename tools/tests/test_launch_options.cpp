#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <cstring>
#include "platform/skeeto_launch_options.h"
#include "platform/skeeto_game_paths.h"

static DWORD now = 0u - 500u; // First retry is due at tick zero.
#define GetTickCount() ::now
#include "menu/shell/skeeto_menu_language.cpp"
#undef GetTickCount

HMODULE g_self = nullptr;
int g_uiLang = 0;
std::atomic_bool g_run{true};
static bool botMessageVisible;
void BotNameDismissMenuStatus() { botMessageVisible = false; }
static int invalidations = 0, reads = 0, cleared = 0;
static const char* language = nullptr;
static const char* mutation = nullptr;
static char requested[64]{};
void* g_cvar = &language;

void MapHudInvalidateText() { ++invalidations; }
void* CvarFind(const char* name) {
	if (!std::strcmp(name, "cl_language")) {
		++reads;
		return &language;
	}
	assert(!std::strcmp(name, "ui_mainmenu_challenge"));
	return &mutation;
}
bool CvarReadNativeText(void* var, char* out, size_t cap) {
	const char* value = *static_cast<const char**>(var);
	if (!value || std::strlen(value) >= cap) return false;
	std::strcpy(out, value);
	return true;
}
bool MainUiOpenNative(const char* command) {
	strcpy_s(requested, command);
	return true;
}
void MainUiClearExpertPending() { ++cleared; }
PRODUCTION_CHALLENGE

static void CheckChallenge() {
	const char* invalid[] = {nullptr, "", "abc-123", "a;b", "a b", "a\n", "123456789012345678901234567890123456789012345678"};
	for (const char* token : invalid) {
		mutation = token;
		MainUiPlayCurrentMutation();
		assert(!std::strcmp(requested, "ChooseChallengeMode") && cleared == 0);
	}
	mutation = "My_Mod09";
	MainUiPlayCurrentMutation();
	assert(!std::strcmp(requested, "SoloPlay_My_Mod09") && cleared == 1);
}

static void CheckMenu() {
	const bool automatic = g_uiEnglish.load();
	const int initial = invalidations;
	botMessageVisible = true;
	g_uiLang = automatic ? 2 : 1;
	MenuShellLanguagePublish();
	assert(invalidations == initial && botMessageVisible);
	g_uiLang = automatic ? 1 : 2;
	MenuShellLanguagePublish();
	assert(g_uiEnglish.load() != automatic && invalidations == initial + 1 && !botMessageVisible);
	g_uiLang = 0;
	MenuShellLanguagePublish();
	assert(g_uiEnglish.load() == automatic && invalidations == initial + 2);
}

static void CheckDiscovery(bool missing) {
	g_run = false;
	UiLanguagePump();
	assert(!reads);
	g_run = true;
	for (int i = 0; i < 20; ++i) {
		language = i == 0 ? "" : i == 1 ? "01234567890123456789012345678901" : nullptr;
		if (i == 19 && !missing) language = "english";
		UiLanguagePump();
		assert(reads == i + 1);
		now += 499;
		UiLanguagePump();
		assert(reads == i + 1);
		++now;
	}
	language = missing ? "english" : "schinese";
	UiLanguagePump();
	assert(reads == 20 && g_uiEnglish.load() != missing && invalidations == int(!missing));
}

static void CheckPaths(const wchar_t* relativeRoot) {
	wchar_t root[MAX_PATH]{};
	const DWORD size = GetFullPathNameW(relativeRoot, MAX_PATH, root, nullptr);
	assert(size && size < MAX_PATH);
	char expected[MAX_PATH]{}, actual[MAX_PATH]{};
	assert(WideCharToMultiByte(CP_ACP, 0, root, -1, expected, MAX_PATH, nullptr, nullptr));
	assert(!g_gameL4d2Dir[0]);
	g_self = GetModuleHandleW(nullptr);
	SkeetoGameRoot(actual, sizeof(actual));
	assert(!std::strcmp(actual, expected));
	InitGamePaths(root);
	strcat_s(expected, "\\left4dead2");
	assert(!std::strcmp(g_gameL4d2Dir, expected));
}

int main(int argc, char** argv) {
	assert(argc > 1);
	const auto is = [&](const char* name) { return !std::strcmp(argv[1], name); };
	if (is("root") || is("nested")) {
		CheckPaths(is("nested") ? L"..\\..\\.." : L".");
		printf("PASS game directory %s\n", argv[1]);
		return 0;
	}
	const auto launch = ReadLaunchOptions();
	UiLanguageInit(launch.language);
	assert(CmdLineHasFlag("-sw") == is("english") && CmdLineHasFlag("-vulkan") == is("other"));
	if (is("late") || is("missing")) {
		assert(launch.language == LaunchLanguage::Detect);
		assert(launch.necola == -1 && launch.pluginPlatform == -1 && launch.particlePlatform == -1);
		CheckDiscovery(is("missing"));
	} else if (is("end")) {
		assert(launch.necola == 1 && launch.pluginPlatform == -2 && launch.particlePlatform == -2);
		assert(launch.language == LaunchLanguage::Detect);
	} else {
		UiLanguagePump();
		assert(!reads && g_uiEnglish.load() == is("english"));
		assert(launch.language == (is("english") ? LaunchLanguage::English : LaunchLanguage::Other));
		if (is("invalid")) {
			assert(launch.necola == -2 && launch.pluginPlatform == -2 && launch.particlePlatform == -2);
		} else {
			assert(is("english") || is("other"));
			assert(launch.necola == int(is("english")));
			assert(launch.pluginPlatform == int(is("other")) && launch.particlePlatform == int(is("other")));
		}
	}
	for (bool saved : {false, true}) {
		assert(LaunchOverrideEnabled(-1, saved) == saved && LaunchOverrideEnabled(-2, saved) == saved);
		assert(!LaunchOverrideEnabled(0, saved) && LaunchOverrideEnabled(1, saved));
	}
	CheckMenu();
	CheckChallenge();
	printf("PASS launch %s\n", argv[1]);
}
