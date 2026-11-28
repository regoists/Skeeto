#include "skeeto_settings_registry.h"
#include <Windows.h>
#include <cstdio>
#include <cstring>

extern bool g_optMemoryHud;
extern bool g_memoryHudAbs;
extern int g_memoryHudAlign;
extern int g_memoryHudOffX;
extern int g_memoryHudOffY;
extern int g_memoryHudFont;
extern int g_memoryHudScale;
extern int g_memoryHudStyle;
extern int g_memoryHudInfo;
extern bool g_optSiPresenceTotal;
extern bool g_optSiPresenceSmoker;
extern bool g_siPresenceHudAbs;
extern int g_siPresenceHudAlign;
extern int g_siPresenceHudOffX;
extern int g_siPresenceHudOffY;
extern int g_siPresenceHudFont;
extern int g_siPresenceHudScale;

static void MemoryHudSettingsSave(FILE* f) {
	if (!f) return;
	fprintf(f,
		"memory_hud=%d\n"
		"memory_hud_abs=%d\n"
		"memory_hud_align=%d\n"
		"memory_hud_offset_x=%d\n"
		"memory_hud_offset_y=%d\n"
		"memory_hud_font=%d\n"
		"memory_hud_scale=%d\n"
		"memory_hud_style=%d\n"
		"memory_hud_info=%d\n",
		g_optMemoryHud ? 1 : 0,
		g_memoryHudAbs ? 1 : 0,
		g_memoryHudAlign,
		g_memoryHudOffX,
		g_memoryHudOffY,
		g_memoryHudFont,
		g_memoryHudScale,
		g_memoryHudStyle,
		g_memoryHudInfo ? 1 : 0);
}
static void MemoryHudSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "memory_hud") && sscanf(value, "%d", &v) == 1)
		g_optMemoryHud = v != 0;
	else if (!_stricmp(key, "memory_hud_abs") && sscanf(value, "%d", &v) == 1)
		g_memoryHudAbs = v != 0;
	else if (!_stricmp(key, "memory_hud_align") && sscanf(value, "%d", &v) == 1)
		g_memoryHudAlign = v;
	else if (!_stricmp(key, "memory_hud_offset_x") && sscanf(value, "%d", &v) == 1)
		g_memoryHudOffX = v;
	else if (!_stricmp(key, "memory_hud_offset_y") && sscanf(value, "%d", &v) == 1)
		g_memoryHudOffY = v;
	else if (!_stricmp(key, "memory_hud_font") && sscanf(value, "%d", &v) == 1)
		g_memoryHudFont = v;
	else if (!_stricmp(key, "memory_hud_scale") && sscanf(value, "%d", &v) == 1)
		g_memoryHudScale = v;
	else if (!_stricmp(key, "memory_hud_style") && sscanf(value, "%d", &v) == 1)
		g_memoryHudStyle = v;
	else if (!_stricmp(key, "memory_hud_info") && sscanf(value, "%d", &v) == 1)
		g_memoryHudInfo = v != 0;
}
static void SiPresenceSettingsSave(FILE* f) {
	if (!f) return;
	fprintf(f,
		"si_presence_hud_total=%d\n"
		"si_presence_hud_smoker=%d\n"
		"si_presence_hud_abs=%d\n"
		"si_presence_hud_align=%d\n"
		"si_presence_hud_offset_x=%d\n"
		"si_presence_hud_offset_y=%d\n"
		"si_presence_hud_font=%d\n"
		"si_presence_hud_scale=%d\n",
		g_optSiPresenceTotal ? 1 : 0,
		g_optSiPresenceSmoker ? 1 : 0,
		g_siPresenceHudAbs ? 1 : 0,
		g_siPresenceHudAlign,
		g_siPresenceHudOffX,
		g_siPresenceHudOffY,
		g_siPresenceHudFont,
		g_siPresenceHudScale);
}
static void SiPresenceSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "si_presence_hud_total") && sscanf(value, "%d", &v) == 1)
		g_optSiPresenceTotal = v != 0;
	else if (!_stricmp(key, "si_presence_hud_smoker") && sscanf(value, "%d", &v) == 1)
		g_optSiPresenceSmoker = v != 0;
	else if (!_stricmp(key, "si_presence_hud_abs") && sscanf(value, "%d", &v) == 1)
		g_siPresenceHudAbs = v != 0;
	else if (!_stricmp(key, "si_presence_hud_align") && sscanf(value, "%d", &v) == 1)
		g_siPresenceHudAlign = v;
	else if (!_stricmp(key, "si_presence_hud_offset_x") && sscanf(value, "%d", &v) == 1)
		g_siPresenceHudOffX = v;
	else if (!_stricmp(key, "si_presence_hud_offset_y") && sscanf(value, "%d", &v) == 1)
		g_siPresenceHudOffY = v;
	else if (!_stricmp(key, "si_presence_hud_font") && sscanf(value, "%d", &v) == 1)
		g_siPresenceHudFont = v;
	else if (!_stricmp(key, "si_presence_hud_scale") && sscanf(value, "%d", &v) == 1)
		g_siPresenceHudScale = v;
}
struct MemorySiPresenceSettingsReg {
	MemorySiPresenceSettingsReg() {
		SkeetoSettingsRegister({ "memory_hud", &MemoryHudSettingsSave, &MemoryHudSettingsLoad });
		SkeetoSettingsRegister({ "si_presence_hud", &SiPresenceSettingsSave, &SiPresenceSettingsLoad });
	}
};
static MemorySiPresenceSettingsReg g_memorySiPresenceSettingsReg;
