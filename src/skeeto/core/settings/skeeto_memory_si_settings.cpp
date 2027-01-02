#include "settings/skeeto_memory_si_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "hud/shared/skeeto_hud_layout.h"
#include <cstdio>
#include <cstring>

bool g_optMemoryHud = false;
bool g_memoryHudTexture = false;
bool g_memoryHudAbs = false;
int g_memoryHudAlign = 0;
int g_memoryHudOffX = 24;
int g_memoryHudOffY = 168;
int g_memoryHudFont = 18;
int g_memoryHudScale = 100;
int g_memoryHudStyle = 1; // 0 full card, 1 compact rows
int g_memoryHudInfo = 1; // 0 basic DC/AV/ENTS, 1 detailed information
int g_memoryHudLayoutFont = 18;

BossPresenceSettings g_bossPresence;
bool g_optSiPresenceTotal = false;
bool g_optSiPresenceSmoker = false;
bool g_optSiPresenceCommon = false;
bool g_siPresenceHudAbs = false;
int g_siPresenceHudAlign = 4;
int g_siPresenceHudOffX = 0;
int g_siPresenceHudOffY = 86;
int g_siPresenceHudFont = 18;
int g_siPresenceHudScale = 100;
int g_siPresenceHudLayoutFont = 18;

void ClampMemoryHud() {
	if (g_memoryHudAlign < 0) g_memoryHudAlign = 0;
	if (g_memoryHudAlign > 3) g_memoryHudAlign = 3;
	ClampHudAbsCoord(g_memoryHudAbs, &g_memoryHudOffX, &g_memoryHudOffY, 0, 600);
	HudClampFont(&g_memoryHudFont);
	g_memoryHudScale = HudClampScale(g_memoryHudScale);
	g_memoryHudStyle = g_memoryHudStyle ? 1 : 0;
}

void ClampSiPresenceHud() {
	auto& boss = g_bossPresence;
	ClampHudAbsCoord(boss.absolute, &boss.x, &boss.y, -400, 600);
	HudClampFont(&boss.font);
	boss.scale = HudClampScale(boss.scale);
	if (g_siPresenceHudAlign < 0) g_siPresenceHudAlign = 0;
	if (g_siPresenceHudAlign > 5) g_siPresenceHudAlign = 5;
	ClampHudAbsCoord(g_siPresenceHudAbs, &g_siPresenceHudOffX, &g_siPresenceHudOffY, -400, 600);
	HudClampFont(&g_siPresenceHudFont);
	g_siPresenceHudScale = HudClampScale(g_siPresenceHudScale);
}

static unsigned g_memoryHudLoadKeys = 0;

static void MemoryHudSettingsReset() {
	g_memoryHudLoadKeys = 0;
}

static void SiPresenceSettingsReset() {
	g_siPresenceHudLayoutFont = 18; // derived from the font after load
}

// One bit per current key, so a retired l4n_usage_hud_* line never overrides it.
template <unsigned Bit>
static void MemoryHudNoteCurrent() {
	g_memoryHudLoadKeys |= 1u << Bit;
}

static const SkeetoSettingsField kMemoryHudFields[] = {
	SkeetoField("memory_hud", g_optMemoryHud).OnSet(&MemoryHudNoteCurrent<0>),
	SkeetoField("memory_hud_abs", g_memoryHudAbs).OnSet(&MemoryHudNoteCurrent<1>),
	SkeetoField("memory_hud_align", g_memoryHudAlign).OnSet(&MemoryHudNoteCurrent<2>),
	SkeetoField("memory_hud_offset_x", g_memoryHudOffX).OnSet(&MemoryHudNoteCurrent<3>),
	SkeetoField("memory_hud_offset_y", g_memoryHudOffY).OnSet(&MemoryHudNoteCurrent<4>),
	SkeetoField("memory_hud_font", g_memoryHudFont).OnSet(&MemoryHudNoteCurrent<5>),
	SkeetoField("memory_hud_scale", g_memoryHudScale).OnSet(&MemoryHudNoteCurrent<6>),
	SkeetoField("memory_hud_style", g_memoryHudStyle).Flag().OnSet(&MemoryHudNoteCurrent<7>),
	SkeetoField("memory_hud_info", g_memoryHudInfo).Flag().OnSet(&MemoryHudNoteCurrent<8>),
	SkeetoField("memory_hud_texture", g_memoryHudTexture),
};

// The retired prefix covered every row except info and texture.
static void MemoryHudLegacyLoad(const char* key, const char* value) {
	if (strncmp(key, "l4n_usage_hud", 13)) return;
	char current[64]{};
	const int n = snprintf(current, sizeof(current), "memory_hud%s", key + 13);
	if (n <= 0 || n >= (int)sizeof(current)) return;
	const int count = static_cast<int>(sizeof(kMemoryHudFields) / sizeof(kMemoryHudFields[0])) - 2;
	for (int i = 0; i < count; ++i) {
		if (strcmp(current, kMemoryHudFields[i].key) || (g_memoryHudLoadKeys & (1u << i))) continue;
		const unsigned seen = g_memoryHudLoadKeys;
		SkeetoSettingsFieldsLoad(&kMemoryHudFields[i], 1, current, value, true);
		g_memoryHudLoadKeys = seen; // retired lines stay last-wins among themselves
		return;
	}
}

static const SkeetoSettingsField kSiPresenceFields[] = {
	SkeetoField("si_presence_hud_boss_tank", g_bossPresence.tank),
	SkeetoField("si_presence_hud_boss_witch", g_bossPresence.witch),
	SkeetoField("si_presence_hud_boss_absolute", g_bossPresence.absolute),
	SkeetoField("si_presence_hud_boss_x", g_bossPresence.x),
	SkeetoField("si_presence_hud_boss_y", g_bossPresence.y),
	SkeetoField("si_presence_hud_boss_font", g_bossPresence.font),
	SkeetoField("si_presence_hud_boss_scale", g_bossPresence.scale),
	SkeetoField("si_presence_hud_total", g_optSiPresenceTotal),
	SkeetoField("si_presence_hud_smoker", g_optSiPresenceSmoker),
	SkeetoField("si_presence_hud_common", g_optSiPresenceCommon),
	SkeetoField("si_presence_hud_abs", g_siPresenceHudAbs),
	SkeetoField("si_presence_hud_align", g_siPresenceHudAlign),
	SkeetoField("si_presence_hud_offset_x", g_siPresenceHudOffX),
	SkeetoField("si_presence_hud_offset_y", g_siPresenceHudOffY),
	SkeetoField("si_presence_hud_font", g_siPresenceHudFont),
	SkeetoField("si_presence_hud_scale", g_siPresenceHudScale),
};

static void MemoryHudClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	char key[48]{};
	const int count = static_cast<int>(sizeof(kMemoryHudFields) / sizeof(kMemoryHudFields[0])) - 2;
	for (int i = 0; i < count; ++i) {
		snprintf(key, sizeof(key), "l4n_usage_hud%s", kMemoryHudFields[i].key + 10);
		visit(ctx, key);
	}
}

struct MemorySiPresenceSettingsReg {
	MemorySiPresenceSettingsReg() {
		SkeetoSettingsRegisterFields("memory_hud", kMemoryHudFields, &MemoryHudLegacyLoad, &MemoryHudSettingsReset, true, &MemoryHudClaims);
		SkeetoSettingsRegisterFields("si_presence_hud", kSiPresenceFields, nullptr, &SiPresenceSettingsReset, true);
	}
};
static MemorySiPresenceSettingsReg g_memorySiPresenceSettingsReg;
