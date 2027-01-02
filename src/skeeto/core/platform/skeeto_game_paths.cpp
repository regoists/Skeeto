#include "platform/skeeto_game_paths.h"
#include "shared/skeeto_bootstrap_common.h"
#include "shared/skeeto_runtime.h"

#include <cstdio>

static char s_contentDirectory[MAX_PATH]{};
const char* const g_gameL4d2Dir = s_contentDirectory;

void InitGamePaths(const wchar_t* bootRoot) {
	char root[MAX_PATH]{};
	if (WideCharToMultiByte(CP_ACP, 0, bootRoot, -1, root, sizeof(root), nullptr, nullptr) && root[0])
		snprintf(s_contentDirectory, sizeof(s_contentDirectory), "%s\\left4dead2", root);
}

void SkeetoGameRoot(char* out, size_t n) {
	out[0] = 0;
	if (!g_self || n < 8) return;
	wchar_t root[SKT_PATH_CAP]{};
	if (SktModuleRoot(g_self, false, root))
		WideCharToMultiByte(CP_ACP, 0, root, -1, out, (int)n, nullptr, nullptr);
}
