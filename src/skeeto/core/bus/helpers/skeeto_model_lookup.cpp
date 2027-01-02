#include "bus/helpers/skeeto_model_lookup.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_paint_pawn.h"
#include <cstring>

struct ModelNameCacheEntry {
	int idx;
	char name[80];
};
static ModelNameCacheEntry g_modelNameCache[32]{};
static int g_modelNameCacheN = 0;

void ResetClientModelNames() {
	g_modelNameCacheN = 0;
}

bool LocalIsSpectating() {
	return g_paintPawn.observerMode.load(std::memory_order_relaxed) > 0
		|| g_paintPawn.lifeState.load(std::memory_order_relaxed) > 0
		|| g_paintPawn.team.load(std::memory_order_relaxed) == 1;
}

const char* ClientModelName(int modelIndex, bool allowWhileSpectating) {
	// Out-of-range model indices (stale weapon / wrong ent) can fault inside engine GetModel.
	if (modelIndex <= 0 || modelIndex > 8192) return nullptr;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return nullptr;
	// Default path stays quiet while spectating; Tab/kill-feed inventory may opt in.
	if (!allowWhileSpectating && LocalIsSpectating()) return nullptr;
	for (int i = 0; i < g_modelNameCacheN; ++i) {
		if (g_modelNameCache[i].idx != modelIndex) continue;
		if (g_modelNameCache[i].name[0]) return g_modelNameCache[i].name;
		g_modelNameCache[i] = g_modelNameCache[--g_modelNameCacheN];
		break;
	}
	static void* s_mi = nullptr;
	static bool s_tried = false;
	if (!s_tried) {
		s_tried = true;
		s_mi = GetIface("engine.dll", "VModelInfoClient004");
		Log("modelinfo=%p", s_mi);
	}
	if (!s_mi || !IfaceAlive(s_mi)) return nullptr;
	using GetModelFn = void*(__thiscall*)(void*, int);
	using GetNameFn = const char*(__thiscall*)(void*, const void*);
	// VModelInfoClient004 uses the same GetModel/GetModelName pair as the viewmodel.
	auto getModel = (GetModelFn)VGet(s_mi, 1);
	auto getName = (GetNameFn)VGet(s_mi, 3);
	if (!getModel || !getName || !IsExec((void*)getModel) || !IsExec((void*)getName))
		return nullptr;
	const char* n = nullptr;
	__try {
		void* mdl = getModel(s_mi, modelIndex);
		if (!mdl || !PtrCommitted(mdl)) return nullptr;
		n = getName(s_mi, mdl);
		if (!n || !PtrCommitted(n) || (!strstr(n, ".mdl") && !strstr(n, ".MDL"))) return nullptr;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return nullptr;
	}
	if (g_modelNameCacheN < 32) {
		g_modelNameCache[g_modelNameCacheN].idx = modelIndex;
		strncpy(g_modelNameCache[g_modelNameCacheN].name, n, 79);
		g_modelNameCache[g_modelNameCacheN].name[79] = 0;
		++g_modelNameCacheN;
	}
	return n;
}
