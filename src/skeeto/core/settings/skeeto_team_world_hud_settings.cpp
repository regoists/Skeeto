#include "hud/world/skeeto_rescue_notice.h"
#include "hud/world/skeeto_world_notice.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "settings/skeeto_team_world_hud_settings.h"
#include "hud/shared/skeeto_interaction_skin.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/team/skeeto_team_hud_fonts.h"
#include "hud/world/skeeto_tank_rock_path.h"
#include "settings/skeeto_hud_visibility.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/team/skeeto_team_world_hud.h"

#include <cstdio>
#include <cstring>

static WorldHudDisplay s_worldDisplay;
const WorldHudDisplay& g_worldDisplay = s_worldDisplay;

void WorldHudSet(WorldHudOption option, bool on) {
	switch (option) {
	case WorldHudOption::HideAll: s_worldDisplay.hidden = on; break;
	case WorldHudOption::Perspective: s_worldDisplay.perspective = on; break;
	}
}

static bool g_teamWorldHadDirLayoutFont = false;

void TeamWorldHudSettingsLoadBegin() {
	g_teamWorldHadDirLayoutFont = false;
}

void TeamWorldHudSettingsLoadEnd() {
	if (!g_teamWorldHadDirLayoutFont) g_dirHudLayoutFont = g_dirHudFont;
	TeamHudNormalizeLayout();
	for (int i = 0; i < kTeamHudCardMax; ++i)
		ClampHudAbsCoord(true, &g_teamHudX[i], &g_teamHudY[i], 0, 7680);
	ClampHudAbsCoord(true, &g_selfHudX, &g_selfHudY, 0, 7680);
}

static TeamWorldNamesSettings s_teamWorldNames;
const TeamWorldNamesSettings& g_teamWorldNames = s_teamWorldNames;

void NativeWorldNamesToggle() {
	s_teamWorldNames.native = !s_teamWorldNames.native;
	SaveSettings();
}

void TeamWorldNamesToggle() {
	s_teamWorldNames.enabled = !s_teamWorldNames.enabled;
	SaveSettings();
}

static int EvenNameSize(int size) {
	return (size + 1) & ~1;
}

void TeamWorldNamesApplyStyle(TeamWorldNameStyle style) {
	style.size = EvenNameSize(style.size);
	// Leave the previous font alone until Paint can acquire one at the new size.
	s_teamWorldNames.style = style;
	SaveSettings();
}

static int NormalizeTeamWorldNamesSize(int v) {
	return v >= TeamWorldNameStyle::kMinSize && v <= TeamWorldNameStyle::kMaxSize
		? EvenNameSize(v) : TeamWorldNameStyle::kDefaultSize;
}

static int NormalizeTeamWorldNamesColor(int v) {
	return v >= 0 && v <= 0xFFFFFF ? v : TeamWorldNameStyle::kDefaultColor;
}

static void ClearHiddenRockSkeetNotice() {
	if (!g_optWorldRockSkeet) WorldNoticeClearRockSkeet();
}

static constexpr unsigned kWorldNoticeAllTextures = WorldNoticeBadgeBit(WorldNoticeBadge::Count) - 1;
static unsigned s_worldNoticeTextureStyles = kWorldNoticeAllTextures;
const unsigned& g_worldNoticeTextureStyles = s_worldNoticeTextureStyles;

void WorldNoticeToggleTexture(WorldNoticeBadge badge) {
	s_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(badge);
	SaveSettings();
}

// Each INI field owns the bits in [First, End). Only the rock icon is a boolean.
template<WorldNoticeBadge First, WorldNoticeBadge End>
static SkeetoSettingsField SkeetoField(const char* key) {
	static constexpr unsigned shift = static_cast<unsigned>(First);
	static constexpr unsigned mask = WorldNoticeBadgeBit(End) - WorldNoticeBadgeBit(First);
	SkeetoSettingsField field;
	field.key = key;
	field.storage = &s_worldNoticeTextureStyles;
	field.get = [](const void* p) { return static_cast<int>((*static_cast<const unsigned*>(p) & mask) >> shift); };
	field.set = [](void* p, int value) {
		auto& styles = *static_cast<unsigned*>(p);
		styles = (styles & ~mask) | (static_cast<unsigned>(value) << shift);
	};
	field.fallback = field.get(field.storage);
	if constexpr (First == WorldNoticeBadge::RockSkeet) return field.Flag();
	return field.Reject(0, mask >> shift);
}

static bool s_worldBlackWhite = false;
const bool& g_optWorldBlackWhite = s_worldBlackWhite;

static void ClearHiddenBlackWhiteNotice() {
	if (!s_worldBlackWhite) WorldNoticeClearBlackWhite();
}

void WorldNoticeToggleBlackWhite() {
	s_worldBlackWhite = !s_worldBlackWhite;
	ClearHiddenBlackWhiteNotice();
}

static void TeamHudCardPositionSave(SkeetoSettingsSnapshot& out) {
	out.Print("teamhud_x=%d,%d,%d,%d,%d,%d,%d,%d\nteamhud_y=%d,%d,%d,%d,%d,%d,%d,%d\n",
		g_teamHudX[0], g_teamHudX[1], g_teamHudX[2], g_teamHudX[3],
		g_teamHudX[4], g_teamHudX[5], g_teamHudX[6], g_teamHudX[7],
		g_teamHudY[0], g_teamHudY[1], g_teamHudY[2], g_teamHudY[3],
		g_teamHudY[4], g_teamHudY[5], g_teamHudY[6], g_teamHudY[7]);
}

static int TeamHudShowMode(int mode) {
	return mode == kTeamHudShowSelf ? kTeamHudShowSelf : kTeamHudShowAll;
}

static const SkeetoSettingsField kTeamWorldHudFields[] = {
	SkeetoField("teamhud", g_optTeamHud),
	SkeetoField("team_world_names_size", s_teamWorldNames.style.size).Normalize(&NormalizeTeamWorldNamesSize),
	SkeetoField("team_world_names_color", s_teamWorldNames.style.color).Normalize(&NormalizeTeamWorldNamesColor),
	SkeetoField("team_world_names", s_teamWorldNames.enabled),
	SkeetoField("team_world_hud", g_optTeamWorldHud),
	SkeetoField<WorldNoticeBadge::MeleeSkeet, WorldNoticeBadge::RockSkeet>("world_notice_texture_styles"),
	SkeetoField("world_rock_skeet_notice", g_optWorldRockSkeet).OnSet(&ClearHiddenRockSkeetNotice),
	SkeetoField<WorldNoticeBadge::RockSkeet, WorldNoticeBadge::TankSlayer>("world_rock_skeet_texture"),
	SkeetoField<WorldNoticeBadge::TankSlayer, WorldNoticeBadge::Count>("world_extra_notice_texture_styles"),
	SkeetoField("world_ff_notice", g_optWorldFriendlyFire),
	SkeetoField("world_witch_notice", g_optWorldWitchKill),
	SkeetoField("world_tank_notice", g_optWorldTankKill),
	SkeetoField("world_rescue_notice", g_optWorldRescue),
	SkeetoField("world_melee_skeet_notice", g_optWorldMeleeSkeet),
	SkeetoField("world_level_notice", g_optWorldLevel),
	SkeetoField("world_skeet_notice", g_optWorldSkeet),
	SkeetoField("world_tongue_cut_notice", g_optWorldTongueCut),
	SkeetoField("world_melee_crown_notice", g_optWorldMeleeCrown),
	SkeetoField("world_crown_notice", g_optWorldCrown),
	SkeetoField("world_action_progress", g_optWorldActionProgress),
	SkeetoField("world_action_progress_style", g_worldInteractionStyle).Normalize(&interaction_hud::NormalizeStyle),
	SkeetoField("world_bile_mark", g_optWorldBileMark),
	SkeetoField("world_tank_slayer_notice", g_optWorldTankSlayer),
	SkeetoField("world_witch_startle", g_optWorldWitchStartle),
	SkeetoField("world_black_white", s_worldBlackWhite).OnSet(&ClearHiddenBlackWhiteNotice),
	SkeetoField("teamhud_font", g_teamHudFont).Clamp(kHudFontMin, kHudFontMax),
	SkeetoField("teamhud_sel", g_teamHudSel),
	SkeetoField("teamhud_style", g_teamHudStyle),
	SkeetoField("teamhud_scale", g_teamHudScale),
	SkeetoField("teamhud_show", g_teamHudShow).Normalize(TeamHudShowMode),
	SkeetoField("teamhud_max_others", g_teamHudMaxOthers).Clamp(1, kTeamHudCardMax),
	SkeetoCustomLines(&TeamHudCardPositionSave),
	SkeetoField("world_hud_hide_all", s_worldDisplay.hidden),
	SkeetoField("world_hud_perspective", s_worldDisplay.perspective),
	SkeetoField("native_world_names", s_teamWorldNames.native),
	SkeetoField("selfhud_x", g_selfHudX),
	SkeetoField("selfhud_y", g_selfHudY),
	SkeetoField("dirhud_abs", g_dirHudAbs),
	SkeetoField("dirhud_x", g_dirHudX),
	SkeetoField("dirhud_y", g_dirHudY),
	SkeetoField("dirhud_scale", g_dirHudScale),
	SkeetoField("dirhud_font", g_dirHudFont),
	SkeetoField("dirhud_layout_font", g_dirHudLayoutFont).OnSet([] { g_teamWorldHadDirLayoutFont = true; }),
	SkeetoField("witch_startle_hud", g_optWitchStartleHud),
	SkeetoField("witch_startle_hud_abs", g_witchStartleHudAbs),
	SkeetoField("witch_startle_hud_align", g_witchStartleHudAlign),
	SkeetoField("witch_startle_hud_offset_x", g_witchStartleHudOffX),
	SkeetoField("witch_startle_hud_offset_y", g_witchStartleHudOffY),
	SkeetoField("witch_startle_hud_font", g_witchStartleHudFont),
	SkeetoField("witch_startle_hud_scale", g_witchStartleHudScale),
	SkeetoField("bwself_hud", g_optBwSelfHud),
	SkeetoField("bwself_hud_abs", g_bwSelfHudAbs),
	SkeetoField("bwself_hud_align", g_bwSelfHudAlign),
	SkeetoField("bwself_hud_offset_x", g_bwSelfHudOffX),
	SkeetoField("bwself_hud_offset_y", g_bwSelfHudOffY),
	SkeetoField("bwself_hud_scale", g_bwSelfHudScale),
};

static void TeamWorldHudSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	if (!strcmp(key, "teamhud_x")) {
		sscanf(value, "%d,%d,%d,%d,%d,%d,%d,%d",
			&g_teamHudX[0], &g_teamHudX[1], &g_teamHudX[2], &g_teamHudX[3],
			&g_teamHudX[4], &g_teamHudX[5], &g_teamHudX[6], &g_teamHudX[7]);
	} else if (!strcmp(key, "teamhud_y")) {
		sscanf(value, "%d,%d,%d,%d,%d,%d,%d,%d",
			&g_teamHudY[0], &g_teamHudY[1], &g_teamHudY[2], &g_teamHudY[3],
			&g_teamHudY[4], &g_teamHudY[5], &g_teamHudY[6], &g_teamHudY[7]);
	}
}

// Card positions depend on the card size, so they reset after the table.
static void TeamWorldHudSettingsReset() {
	WorldRescueReset();
	WorldNoticeClearRockSkeet();
	WorldNoticeClearBlackWhite();
	WitchStartleHudClear();
	TeamHudResetPos();
}

static void TeamWorldHudClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	static const char* const keys[] = {"teamhud_x", "teamhud_y"};
	SkeetoSettingsVisitLiteral(ctx, visit, keys, _countof(keys));
}

struct TeamWorldHudSettingsReg {
	TeamWorldHudSettingsReg() {
		SkeetoSettingsRegisterFields("team_world_hud", kTeamWorldHudFields, &TeamWorldHudSettingsLoad, &TeamWorldHudSettingsReset, true, &TeamWorldHudClaims);
	}
};
static TeamWorldHudSettingsReg g_teamWorldHudSettingsReg;
