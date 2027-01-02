#include "settings/skeeto_workshop_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "platform/skeeto_workshop.h"

#include <cstdio>
#include <cstring>

extern bool g_optWorkshopUpdate;
extern char g_workshopId[24];

static void WorkshopIdSave(SkeetoSettingsSnapshot& out) {
	out.Print("workshop_id=%s\n", g_workshopId);
}

static void WorkshopIdLoad(const char* key, const char* value) {
	if (_stricmp(key, "workshop_id") || sscanf(value, "%23s", g_workshopId) != 1) return;
	char cleaned[24]{};
	size_t j = 0;
	for (size_t i = 0; g_workshopId[i] && j + 1 < sizeof(cleaned); ++i) {
		const char c = g_workshopId[i];
		if ((c >= '0' && c <= '9') || c == '_') cleaned[j++] = c;
	}
	cleaned[j] = 0;
	strncpy(g_workshopId, cleaned, sizeof(g_workshopId) - 1);
	g_workshopId[sizeof(g_workshopId) - 1] = 0;
}

static void WorkshopSettingsReset() {
	strncpy(g_workshopId, kSkeetoWorkshopIdDefault, sizeof(g_workshopId) - 1);
	g_workshopId[sizeof(g_workshopId) - 1] = 0;
}

static const SkeetoSettingsField kWorkshopFields[] = {
	SkeetoField("workshop_update", g_optWorkshopUpdate),
	SkeetoCustomLines(&WorkshopIdSave),
};

static void WorkshopClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "workshop_id"); }

struct WorkshopSettingsReg {
	WorkshopSettingsReg() {
		SkeetoSettingsRegisterFields("workshop", kWorkshopFields, &WorkshopIdLoad, &WorkshopSettingsReset, false, &WorkshopClaims);
	}
};
static WorkshopSettingsReg g_workshopSettingsReg;
