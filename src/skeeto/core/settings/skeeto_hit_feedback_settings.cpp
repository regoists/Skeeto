#include "settings/skeeto_hit_feedback_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "clientux/combat/skeeto_style.h"
#include "clientux/combat/skeeto_hit_feedback.h"

#include <cstdio>
#include <cstring>

// Registered in the original menu-shell field order alongside the sound controls.
bool g_optIcon = false;
int g_optHitMode = 0;
bool g_optHitHead = false;
bool g_optKillFx = false;
bool g_optFeedbackInterruptSound = false;
bool g_optSiVisual = false;
bool g_optSiSound = false;
bool g_optFeedbackWorkshopRecovery = false;
bool g_optFf = false;
bool g_optSkeetoParticlePlatform = false;
int g_skeetoParticleManifestLimit = kSkeetoParticleManifestDefault;
int g_feedbackStreakWindowSec = 0;
bool g_optBloodSplat = false;

static bool s_hadHitMode = false;
static bool s_hadCiId = false;
static bool s_hadSiId = false;
static int s_legacyCi = -1;
static int s_legacySi = -1;
static bool s_migratedLegacyPtDisp = false;

static int SkeetoParticleManifestLimitNormalize(int v) {
	for (const int limit : kSkeetoParticleManifestLimits)
		if (v == limit) return limit;
	return kSkeetoParticleManifestDefault;
}

static constexpr int kFeedbackWindows[] = { 3, 5, 8, 10, 20, 30, 60, 0 };
static constexpr int kFeedbackWindowCount = sizeof(kFeedbackWindows) / sizeof(kFeedbackWindows[0]);

static int FeedbackWindowIndex() {
	for (int i = 0; i < kFeedbackWindowCount; ++i)
		if (g_feedbackStreakWindowSec == kFeedbackWindows[i]) return i;
	return kFeedbackWindowCount - 1; // Zero selects the default cycling rule.
}

void HitFeedbackClampStreakWindow() {
	g_feedbackStreakWindowSec = kFeedbackWindows[FeedbackWindowIndex()];
}

void HitFeedbackCycleStreakWindow(int dir) {
	const int next = (FeedbackWindowIndex() + dir + kFeedbackWindowCount) % kFeedbackWindowCount;
	g_feedbackStreakWindowSec = kFeedbackWindows[next];
	HitFeedbackResetStyleStreaks();
}

static void MigrateLegacyStyleInts(int ciStyle, int siStyle) {
	static const char* kCi[] = { "off", "ci_ow", "ci_apex", "ci_cf", "ci_cod", "ci_l4d2" };
	if (ciStyle >= 0 && ciStyle <= 5)
		DlcSetSelected("ci", kCi[ciStyle]);
	DlcSetSelected("si", siStyle == 0 ? "si_cf" : "si_valorant");
}

// Selections and runtime streaks; the persisted switches reset from the table.
static void HitFeedbackSettingsReset() {
	DlcSetStyleLimit(64);
	HitFeedbackBloodSplatReset();
	HitFeedbackSetHeadHitEnabled(false);
	HitFeedbackResetStyleStreaks();
	DlcSetSelected("ci", "off");
	DlcSetSelected("si", "off");
	DlcSetSelected("ff", "off");
	DlcSetSelected("fx", "off");
	DlcSetSoundSelected("ci", "follow");
	DlcSetSoundSelected("si", "follow");
}

void HitFeedbackSettingsLoadBegin() {
	HitFeedbackSetHeadHitEnabled(false);
	s_hadHitMode = false;
	s_hadCiId = false;
	s_hadSiId = false;
	s_legacyCi = -1;
	s_legacySi = -1;
	s_migratedLegacyPtDisp = false;
	g_optBloodSplat = false;
}

void HitFeedbackSettingsLoadEnd() {
	if ((!s_hadCiId || !s_hadSiId) && (s_legacyCi >= 0 || s_legacySi >= 0))
		MigrateLegacyStyleInts(s_legacyCi >= 0 ? s_legacyCi : 1, s_legacySi >= 0 ? s_legacySi : 1);
}

bool HitFeedbackConsumeLegacyPtDispMigration() {
	const bool migrated = s_migratedLegacyPtDisp;
	s_migratedLegacyPtDisp = false;
	return migrated;
}

static void HitFeedbackSaveKillVoiceSelection(SkeetoSettingsSnapshot& out) {
	out.Print("ci_kill_voice_id=%s\n", DlcGetSoundSelected("ci"));
	out.Print("si_kill_voice_id=%s\n", DlcGetSoundSelected("si"));
}

static void HitFeedbackLoadKillVoiceSelection(const char* key, const char* value) {
	const char* channel = !_stricmp(key, "ci_kill_voice_id") ? "ci"
		: !_stricmp(key, "si_kill_voice_id") ? "si" : nullptr;
	char id[48]{};
	if (channel && sscanf(value, "%47s", id) == 1) DlcSetSoundSelected(channel, id);
}

static const char* HitFeedbackSelected(const char* channel) {
	const char* id = DlcGetSelected(channel);
	return (id && id[0]) ? id : "off";
}

static void HitFeedbackSaveCiStyle(SkeetoSettingsSnapshot& out) { out.Print("ci_style_id=%s\n", HitFeedbackSelected("ci")); }
static void HitFeedbackSaveSiStyle(SkeetoSettingsSnapshot& out) { out.Print("si_style_id=%s\n", HitFeedbackSelected("si")); }
static void HitFeedbackSaveFfStyle(SkeetoSettingsSnapshot& out) { out.Print("ff_style_id=%s\n", HitFeedbackSelected("ff")); }
static void HitFeedbackSaveFxStyle(SkeetoSettingsSnapshot& out) { out.Print("fx_style_id=%s\n", HitFeedbackSelected("fx")); }
static void HitFeedbackSaveJsonLimit(SkeetoSettingsSnapshot& out) { out.Print("feedback_json_limit=%d\n", DlcStyleLimit()); }

static const SkeetoSettingsField kHitFeedbackFields[] = {
	SkeetoField("hit_mode", g_optHitMode).Clamp(0, 2).OnSet([] { s_hadHitMode = true; }),
	SkeetoCustomLines(&HitFeedbackSaveCiStyle),
	SkeetoField("si_dedicated", g_optSiVisual),
	SkeetoField("si_sound", g_optSiSound),
	SkeetoCustomLines(&HitFeedbackSaveSiStyle),
	SkeetoField("ff_feedback", g_optFf),
	SkeetoCustomLines(&HitFeedbackSaveFfStyle),
	SkeetoField("kill_fx", g_optKillFx),
	SkeetoField("skeeto_particle_platform", g_optSkeetoParticlePlatform),
	SkeetoField("skeeto_particle_manifest_limit", g_skeetoParticleManifestLimit).Normalize(&SkeetoParticleManifestLimitNormalize),
	SkeetoCustomLines(&HitFeedbackSaveFxStyle),
	SkeetoField("feedback_hit_head", g_optHitHead).OnSet([] { HitFeedbackSetHeadHitEnabled(g_optHitHead); }),
	SkeetoField("feedback_interrupt_sound", g_optFeedbackInterruptSound),
	SkeetoField("feedback_streak_window", g_feedbackStreakWindowSec),
	SkeetoField("si_streak_window", g_feedbackStreakWindowSec).Alias(),
	SkeetoCustomLines(&HitFeedbackSaveJsonLimit),
	SkeetoField("feedback_workshop_recovery", g_optFeedbackWorkshopRecovery),
	SkeetoField("blood_splat", g_optBloodSplat),
	SkeetoCustomLines(&HitFeedbackSaveKillVoiceSelection),
};

// Ids, the accessor-owned style limit and retired keys.
static void HitFeedbackSettingsLoad(const char* key, const char* value) {
	int v = 0;
	char id[64]{};
	if (!_stricmp(key, "feedback_json_limit") && sscanf(value, "%d", &v) == 1) {
		DlcSetStyleLimit(v);
	} else if (!s_hadHitMode && !_stricmp(key, "hit_feedback") && sscanf(value, "%d", &v) == 1) {
		g_optHitMode = (v != 0) ? 2 : 0;
	} else if (!_stricmp(key, "ci_style_id") && sscanf(value, "%63s", id) == 1) {
		DlcSetSelected("ci", id);
		s_hadCiId = true;
	} else if (!_stricmp(key, "si_style_id") && sscanf(value, "%63s", id) == 1) {
		DlcSetSelected("si", id);
		s_hadSiId = true;
	} else if (!_stricmp(key, "ff_style_id") && sscanf(value, "%63s", id) == 1) {
		DlcSetSelected("ff", id);
	} else if (!_stricmp(key, "fx_style_id") && sscanf(value, "%63s", id) == 1) {
		DlcSetSelected("fx", id);
	} else if (!_stricmp(key, "ci_style") && sscanf(value, "%d", &v) == 1) {
		s_legacyCi = v;
	} else if (!_stricmp(key, "si_style") && sscanf(value, "%d", &v) == 1) {
		s_legacySi = (v == 0) ? 0 : 1;
	} else if (!_stricmp(key, "pt_disp_warm") && sscanf(value, "%d", &v) == 1) {
		s_migratedLegacyPtDisp = true;
	} else {
		HitFeedbackLoadKillVoiceSelection(key, value);
	}
}

static void HitFeedbackClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	static const char* const keys[] = {
		"ci_kill_voice_id", "si_kill_voice_id", "ci_style_id", "si_style_id", "ff_style_id", "fx_style_id",
		"feedback_json_limit", "hit_feedback", "ci_style", "si_style", "pt_disp_warm"
	};
	SkeetoSettingsVisitLiteral(ctx, visit, keys, 11);
}

struct HitFeedbackSettingsReg {
	HitFeedbackSettingsReg() {
		SkeetoSettingsRegisterFields("hit_feedback", kHitFeedbackFields, &HitFeedbackSettingsLoad, &HitFeedbackSettingsReset, false, &HitFeedbackClaims);
	}
};
static HitFeedbackSettingsReg g_hitFeedbackSettingsReg;
