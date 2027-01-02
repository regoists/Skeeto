#include "settings/skeeto_background_settings.h"
#include "platform/skeeto_background.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

bool g_optBackgroundEngine = false;
bool g_optBackgroundRandomStart = false;
int g_optBackgroundMp4Advance = SKEETO_BG_MP4_SEQUENTIAL;
char g_backgroundId[64]{};
int g_backgroundFit = -1;
int g_backgroundVolume = 100;

void BackgroundRememberAsset(const char* id) {
	std::strncpy(g_backgroundId, id ? id : "", sizeof(g_backgroundId) - 1);
	g_backgroundId[sizeof(g_backgroundId) - 1] = 0;
}

static void BackgroundIdSave(SkeetoSettingsSnapshot& out) {
	out.Print("background_id=%s\n", g_backgroundId[0] ? g_backgroundId : "@auto");
}

static void BackgroundIdLoad(const char* key, const char* value) {
	if (_stricmp(key, "background_id")) return;
	char trimmed[64]{};
	const char* src = value;
	while (*src == ' ' || *src == '\t') ++src;
	size_t len = strlen(src);
	while (len > 0 && (src[len - 1] == '\r' || src[len - 1] == '\n' || src[len - 1] == ' ' || src[len - 1] == '\t'))
		--len;
	const size_t copyLen = len < sizeof(trimmed) - 1 ? len : sizeof(trimmed) - 1;
	memcpy(trimmed, src, copyLen);
	trimmed[copyLen] = 0;
	if (copyLen == 5 && !_strnicmp(trimmed, "@auto", 5))
		g_backgroundId[0] = 0;
	else {
		memcpy(g_backgroundId, trimmed, copyLen + 1);
	}
}

static void BackgroundSettingsReset() {
	g_backgroundId[0] = 0;
}

static const SkeetoSettingsField kBackgroundFields[] = {
	SkeetoField("background_engine", g_optBackgroundEngine),
	SkeetoField("background_random_start", g_optBackgroundRandomStart),
	SkeetoField("background_mp4_advance", g_optBackgroundMp4Advance).Normalize([](int v) -> int { return v < SKEETO_BG_MP4_LOOP || v > SKEETO_BG_MP4_RANDOM ? SKEETO_BG_MP4_SEQUENTIAL : v; }),
	SkeetoCustomLines(&BackgroundIdSave),
	SkeetoField("background_fit", g_backgroundFit).Normalize([](int v) -> int { return (v >= -1 && v <= SKEETO_BG_STRETCH) ? v : -1; }),
	SkeetoField("background_volume", g_backgroundVolume).Clamp(0, 100),
};

static void BackgroundClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "background_id"); }

struct BackgroundSettingsReg {
	BackgroundSettingsReg() {
		SkeetoSettingsRegisterFields("background", kBackgroundFields, &BackgroundIdLoad, &BackgroundSettingsReset, false, &BackgroundClaims);
	}
};
static BackgroundSettingsReg g_backgroundSettingsReg;
