#include "settings/skeeto_settings_registry.h"
#include "platform/skeeto_workshop_options.h"

#include <cstdio>
#include <cstring>

static void WorkshopIdSave(SkeetoSettingsSnapshot& out) {
	out.Print("workshop_id=%s\n", g_workshopOptions.id);
}

static void WorkshopIdReset() {
	std::memcpy(g_workshopOptions.id, kWorkshopDefaults.id, sizeof(kWorkshopDefaults.id));
}

static void WorkshopIdLoad(const char* key, const char* value) {
	if (_stricmp(key, "workshop_id")) return;
	// Keep the original 23-character token limit before filtering. A blank
	// value leaves the previous ID intact, a nonblank invalid token resets it.
	char token[sizeof(g_workshopOptions.id)]{};
	if (std::sscanf(value, "%23s", token) != 1) return;
	char cleaned[sizeof(token)]{};
	size_t count = 0;
	for (char c : token) {
		if (!c) break;
		if ((c >= '0' && c <= '9') || c == '_') cleaned[count++] = c;
	}
	if (count) std::memcpy(g_workshopOptions.id, cleaned, sizeof(cleaned));
	else WorkshopIdReset();
}

static const SkeetoSettingsField kWorkshopFields[] = {
	SkeetoField("workshop_update", g_workshopOptions.enabled),
	SkeetoCustomLines(&WorkshopIdSave),
};

static void WorkshopClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "workshop_id"); }

struct WorkshopSettingsReg {
	WorkshopSettingsReg() {
		SkeetoSettingsRegisterFields("workshop", kWorkshopFields, &WorkshopIdLoad, &WorkshopIdReset, false, &WorkshopClaims);
	}
};
static WorkshopSettingsReg g_workshopSettingsReg;
