#include "settings/skeeto_cf_feedback_settings.h"
#include "shared/skeeto_bounded_step.h"
#include "settings/skeeto_settings_registry.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"

#include <cstdio>
#include <cstring>
#include <iterator>

int g_cfFeedbackMode = 0, g_cfFeedbackScope = 0;
bool g_cfDefense = false;
static CfFeedbackLayout s_layout;
const CfFeedbackLayout& g_cfLayout = s_layout;

// INI order is independent of both page order and member offsets.
static constexpr CfLayoutField kLayoutFields[] = {
	&CfFeedbackLayout::bioStarSize, &CfFeedbackLayout::bioFlightSpeed,
	&CfFeedbackLayout::challengeStarSize, &CfFeedbackLayout::challengeFlightSpeed,
	&CfFeedbackLayout::sideSize, &CfFeedbackLayout::sideX, &CfFeedbackLayout::sideY,
	&CfFeedbackLayout::energySize, &CfFeedbackLayout::energyX, &CfFeedbackLayout::energyY,
	&CfFeedbackLayout::badgeSize, &CfFeedbackLayout::badgeX, &CfFeedbackLayout::badgeY,
};

static int LayoutValue(CfLayoutField field, int value, int steps) {
	const bool position = field == &CfFeedbackLayout::sideX || field == &CfFeedbackLayout::sideY
		|| field == &CfFeedbackLayout::energyX || field == &CfFeedbackLayout::energyY
		|| field == &CfFeedbackLayout::badgeX || field == &CfFeedbackLayout::badgeY;
	return position ? ClampAdd(value, steps, 0, 100) : ClampAdd(value, steps * 5, 30, 250);
}

void CfFeedbackAdjustLayout(CfLayoutField field, int steps) {
	int& value = s_layout.*field;
	value = LayoutValue(field, value, steps);
}

void CfFeedbackResetLayout() {
	s_layout = {};
	CfFeedbackRequestReset();
}

static void CfFeedbackLayoutSave(SkeetoSettingsSnapshot& out) {
	int values[13];
	static_assert(std::size(values) == std::size(kLayoutFields));
	for (std::size_t i = 0; i < std::size(kLayoutFields); ++i) values[i] = s_layout.*kLayoutFields[i];
	out.Print("cf_feedback_layout=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,0\n",
		values[0], values[1], values[2], values[3], values[4], values[5], values[6],
		values[7], values[8], values[9], values[10], values[11], values[12]);
}

static void CfFeedbackLayoutLoad(const char* key, const char* value) {
	if (strcmp(key, "cf_feedback_layout") != 0) return;
	// Retain the original 160-byte line bound including prefix and terminator.
	constexpr auto capacity = 160 - (sizeof("cf_feedback_layout=") - 1);
	if (strnlen(value, capacity) == capacity) return;
	int values[14]{};
	const int count = sscanf(value, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
		&values[0], &values[1], &values[2], &values[3], &values[4], &values[5], &values[6],
		&values[7], &values[8], &values[9], &values[10], &values[11], &values[12], &values[13]);
	if (count < 12) return;
	// A legacy 12-field prefix has a single star size/speed pair and a reserved tail.
	// It is still accepted when the 14th conversion is missing or malformed.
	for (std::size_t i = 0; i < std::size(kLayoutFields); ++i) {
		const auto field = kLayoutFields[i];
		const std::size_t source = count < 14 && i >= 2 ? i - 2 : i;
		s_layout.*field = LayoutValue(field, values[source], 0);
	}
}

static const SkeetoSettingsField kCfFeedbackFields[] = {
	SkeetoField("cf_feedback_mode", g_cfFeedbackMode).Clamp(0, 2),
	SkeetoField("cf_feedback_scope", g_cfFeedbackScope).Clamp(0, 2),
	SkeetoCustomLines(&CfFeedbackLayoutSave),
	SkeetoField("cf_defense", g_cfDefense),
};

static void CfFeedbackClaims(void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "cf_feedback_layout"); }

struct CfFeedbackSettingsReg {
	CfFeedbackSettingsReg() {
		SkeetoSettingsRegisterFields("cf_feedback", kCfFeedbackFields, &CfFeedbackLayoutLoad, &CfFeedbackResetLayout, true, &CfFeedbackClaims);
	}
};
static CfFeedbackSettingsReg g_cfFeedbackSettingsReg;
