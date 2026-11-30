#include "skeeto_fast_load_settings.h"

FastLoadSettings g_fastLoadSettings;
static bool g_fastLoadAsyncSplitSeen = false;

void FastLoadResetSettings() {
	g_fastLoadSettings = {};
	g_fastLoadAsyncSplitSeen = false;
}

bool FastLoadLoadSetting(const char* line) {
	int v = 0;
	if (sscanf(line, "fast_load_master=%d", &v) == 1) { g_fastLoadSettings.enabled = v != 0; return true; }
	if (sscanf(line, "fast_load_repeat_path=%d", &v) == 1) { g_fastLoadSettings.pathReuse = v != 0; return true; }
	if (sscanf(line, "fast_load_vpk_skip=%d", &v) == 1) { g_fastLoadSettings.vpkSkip = v != 0; return true; }
	if (sscanf(line, "fast_load_async=%d", &v) == 1) {
		if (!g_fastLoadAsyncSplitSeen) {
			g_fastLoadSettings.asyncMesh = g_fastLoadSettings.asyncCollide = v != 0;
			g_fastLoadSettings.asyncAnims = false;
		}
		return true;
	}
	if (sscanf(line, "fast_load_async_mesh=%d", &v) == 1) { g_fastLoadSettings.asyncMesh = v != 0; g_fastLoadAsyncSplitSeen = true; return true; }
	if (sscanf(line, "fast_load_async_collide=%d", &v) == 1) { g_fastLoadSettings.asyncCollide = v != 0; g_fastLoadAsyncSplitSeen = true; return true; }
	if (sscanf(line, "fast_load_async_anims=%d", &v) == 1) { g_fastLoadSettings.asyncAnims = v != 0; g_fastLoadAsyncSplitSeen = true; return true; }
	if (sscanf(line, "fast_load_background_wait=%d", &v) == 1) { g_fastLoadSettings.wait = v != 0; return true; }
	if (sscanf(line, "fast_load_local_start_wait=%d", &v) == 1) { g_fastLoadSettings.localReady = v != 0; return true; }
	if (sscanf(line, "fast_load_early_view=%d", &v) == 1) { g_fastLoadSettings.earlyView = v != 0; return true; }
	if (sscanf(line, "fast_load_local_transition_wait=%d", &v) == 1) { g_fastLoadSettings.localTransition = v != 0; return true; }
	if (sscanf(line, "fast_load_measure=%d", &v) == 1) { g_fastLoadSettings.diag = v != 0; return true; }
	if (sscanf(line, "fast_load_chat_time=%d", &v) == 1) { g_fastLoadSettings.chatTime = v != 0; return true; }
	if (sscanf(line, "fast_load_less_model_data=%d", &v) == 1) { g_fastLoadSettings.lessModelData = v != 0; return true; }
	if (sscanf(line, "fast_load_less_touch=%d", &v) == 1) { g_fastLoadSettings.lessTouch = v != 0; return true; }
	if (sscanf(line, "fast_load_less_preload=%d", &v) == 1) { g_fastLoadSettings.lessPreload = v != 0; return true; }
	if (sscanf(line, "fast_load_map_packs=%d", &v) == 1) { g_fastLoadSettings.mapPacks = v != 0; return true; }
	if (sscanf(line, "fast_load_file_filter=%d", &v) == 1) { g_fastLoadSettings.fileFilter = v != 0; return true; }
	if (sscanf(line, "fast_load_less_texture_warmup=%d", &v) == 1) { g_fastLoadSettings.lessTextureWarmup = v != 0; return true; }
	return false;
}

void FastLoadSaveSettings(FILE* f) {
	fprintf(f, "fast_load_master=%d\nfast_load_repeat_path=%d\nfast_load_vpk_skip=%d\nfast_load_async_mesh=%d\nfast_load_async_collide=%d\nfast_load_async_anims=%d\nfast_load_background_wait=%d\nfast_load_local_start_wait=%d\nfast_load_early_view=%d\nfast_load_local_transition_wait=%d\nfast_load_measure=%d\nfast_load_chat_time=%d\nfast_load_less_model_data=%d\nfast_load_less_touch=%d\nfast_load_less_preload=%d\nfast_load_map_packs=%d\nfast_load_file_filter=%d\nfast_load_less_texture_warmup=%d\n",
		g_fastLoadSettings.enabled ? 1 : 0, g_fastLoadSettings.pathReuse ? 1 : 0, g_fastLoadSettings.vpkSkip ? 1 : 0,
		g_fastLoadSettings.asyncMesh ? 1 : 0, g_fastLoadSettings.asyncCollide ? 1 : 0, g_fastLoadSettings.asyncAnims ? 1 : 0,
		g_fastLoadSettings.wait ? 1 : 0, g_fastLoadSettings.localReady ? 1 : 0, g_fastLoadSettings.earlyView ? 1 : 0, g_fastLoadSettings.localTransition ? 1 : 0, g_fastLoadSettings.diag ? 1 : 0, g_fastLoadSettings.chatTime ? 1 : 0,
		g_fastLoadSettings.lessModelData?1:0,g_fastLoadSettings.lessTouch?1:0,g_fastLoadSettings.lessPreload?1:0,g_fastLoadSettings.mapPacks?1:0,g_fastLoadSettings.fileFilter?1:0,g_fastLoadSettings.lessTextureWarmup?1:0);
}
