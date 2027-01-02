#include "settings/skeeto_fast_load_settings.h"

#include "settings/skeeto_settings_registry.h"

#include <cstring>

FastLoadSettings g_fastLoadSettings;
static bool g_fastLoadAsyncSplitSeen = false;

static void FastLoadMasterSave(SkeetoSettingsSnapshot& out) {
	out.Print("fast_load_master=%d\n", g_fastLoadSettings.enabled ? 1 : 0);
}

// The master switch matches case exactly; fast_load_async is the pre-split key and never
// overrides a split one.
static void FastLoadCustomLoad(const char* key, const char* value) {
	int v = 0;
	if (!strcmp(key, "fast_load_master") && sscanf(value, "%d", &v) == 1)
		g_fastLoadSettings.enabled = v != 0;
	else if (!_stricmp(key, "fast_load_async") && sscanf(value, "%d", &v) == 1 && !g_fastLoadAsyncSplitSeen) {
		g_fastLoadSettings.asyncMesh = g_fastLoadSettings.asyncCollide = v != 0;
		g_fastLoadSettings.asyncAnims = false;
	}
}

static void FastLoadSettingsReset() {
	g_fastLoadSettings = {};
	g_fastLoadAsyncSplitSeen = false;
}

static const SkeetoSettingsField kFastLoadFields[] = {
	SkeetoCustomLines(&FastLoadMasterSave),
	SkeetoField("fast_load_repeat_path", g_fastLoadSettings.pathReuse),
	SkeetoField("fast_load_vpk_skip", g_fastLoadSettings.vpkSkip),
	SkeetoField("fast_load_async_mesh", g_fastLoadSettings.asyncMesh).OnSet([] { g_fastLoadAsyncSplitSeen = true; }),
	SkeetoField("fast_load_async_collide", g_fastLoadSettings.asyncCollide).OnSet([] { g_fastLoadAsyncSplitSeen = true; }),
	SkeetoField("fast_load_async_anims", g_fastLoadSettings.asyncAnims).OnSet([] { g_fastLoadAsyncSplitSeen = true; }),
	SkeetoField("fast_load_background_wait", g_fastLoadSettings.wait),
	SkeetoField("fast_load_local_start_wait", g_fastLoadSettings.localReady),
	SkeetoField("fast_load_early_view", g_fastLoadSettings.earlyView),
	SkeetoField("fast_load_local_transition_wait", g_fastLoadSettings.localTransition),
	SkeetoField("fast_load_measure", g_fastLoadSettings.diag),
	SkeetoField("fast_load_chat_time", g_fastLoadSettings.chatTime),
	SkeetoField("fast_load_less_model_data", g_fastLoadSettings.lessModelData),
	SkeetoField("fast_load_less_touch", g_fastLoadSettings.lessTouch),
	SkeetoField("fast_load_less_preload", g_fastLoadSettings.lessPreload),
	SkeetoField("fast_load_map_packs", g_fastLoadSettings.mapPacks),
	SkeetoField("fast_load_file_filter", g_fastLoadSettings.fileFilter),
	SkeetoField("fast_load_less_texture_warmup", g_fastLoadSettings.lessTextureWarmup),
	SkeetoField("fast_load_wide_directories", g_fastLoadSettings.wideDirectories),
	SkeetoField("fast_load_miss_span", g_fastLoadSettings.missSpan),
	SkeetoField("fast_load_reuse_graphics", g_fastLoadSettings.reuseGraphics),
	SkeetoField("fast_load_keep_index", g_fastLoadSettings.keepIndex),
	SkeetoField("fast_load_read_ahead", g_fastLoadSettings.readAhead),
};

static void FastLoadClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	visit(ctx, "fast_load_master");
	visit(ctx, "fast_load_async");
}

struct FastLoadSettingsReg {
	FastLoadSettingsReg() {
		SkeetoSettingsRegisterFields("fast_load", kFastLoadFields, &FastLoadCustomLoad, &FastLoadSettingsReset, false, &FastLoadClaims);
	}
};
static FastLoadSettingsReg g_fastLoadSettingsReg;
