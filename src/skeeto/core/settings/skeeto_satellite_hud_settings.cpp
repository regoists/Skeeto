#include "settings/skeeto_satellite_hud_settings.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "hud/shared/skeeto_interaction_skin.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_adren_shove_hud.h"
#include "hud/satellite/skeeto_fire_gate_hud.h"
#include "hud/world/skeeto_finale_rescue_hud.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_item_hud.h"
#include "hud/satellite/skeeto_interact_hud.h"
#include "hud/satellite/skeeto_revive_hud.h"
#include "settings/skeeto_settings_registry.h"
#include "hud/satellite/skeeto_haz_hud.h"

#include <cstdio>
#include <cstring>

static bool g_satHadRevLayoutFont = false;
static bool g_satHadAdrenLayoutFont = false;
static bool g_satHadShoveLayoutFont = false;
static bool g_satHadHazLayoutFont = false;
static bool g_satHadFinaleLayoutFont = false;

void SatelliteHudSettingsLoadBegin() {
	g_satHadRevLayoutFont = false;
	g_satHadAdrenLayoutFont = false;
	g_satHadShoveLayoutFont = false;
	g_satHadHazLayoutFont = false;
	g_satHadFinaleLayoutFont = false;
}

// Older profiles inherit each HUD's main font when no layout font was saved.
static void FinishHudLayout(bool hasLayoutFont, int mainFont, int& layoutFont, int& scale) {
	if (!hasLayoutFont) layoutFont = mainFont;
	HudClampFont(&layoutFont);
	scale = HudClampScale(scale);
}

void SatelliteHudSettingsLoadEnd() {
	FinishHudLayout(g_satHadRevLayoutFont, g_revHudFont, g_revHudLayoutFont, g_revHudScale);
	FinishHudLayout(g_satHadAdrenLayoutFont, g_adrenHudFont, g_adrenHudLayoutFont, g_adrenHudScale);
	FinishHudLayout(g_satHadShoveLayoutFont, g_shoveHudFont, g_shoveHudLayoutFont, g_shoveHudScale);
	FinishHudLayout(g_satHadHazLayoutFont, g_hazHudFont, g_hazHudLayoutFont, g_hazHudScale);
	FinishHudLayout(g_satHadFinaleLayoutFont, g_finaleHudFont, g_finaleHudLayoutFont, g_finaleHudScale);
	ClampReviveHud();
	ClampAdrenHud();
	ClampShoveHud();
	ClampFireGateHud();
	ClampHazHud();
	ClampFinaleHud();
}

// Runtime samples and banners; the persisted switches reset from the table.
static void SatelliteHudSettingsReset() {
	DamageSourceHudClear();
	FriendlyFireHudClear();
	SiAggroHudClear();
	WitchRageHudClear();
	WitchHpHudClear();
	BossDmgBoardClear();
	IgniteHudClear();
	HazHudClearZones();
	ItemHudClearSample();
}

static const SkeetoSettingsField kSatelliteHudFields[] = {
	SkeetoField("revivehud", g_optReviveHud),
	SkeetoField("interacthud", g_optInteractHud),
	SkeetoField("interacthud_style", g_selfInteractionStyle).Normalize(&interaction_hud::NormalizeStyle),
	SkeetoField("interacthud_abs", g_optInteractHudAbs),
	SkeetoField("interacthud_align", g_optInteractHudAlign),
	SkeetoField("interacthud_ox", g_interactHudOffX),
	SkeetoField("interacthud_oy", g_interactHudOffY),
	SkeetoField("interacthud_scale", g_interactHudScale).OnSet(&ClampInteractHud),
	SkeetoField("revivehud_abs", g_revHudAbs),
	SkeetoField("revivehud_align", g_revHudAlign),
	SkeetoField("revivehud_offset_x", g_revHudOffX),
	SkeetoField("revivehud_offset_y", g_revHudOffY),
	SkeetoField("revivehud_font", g_revHudFont),
	SkeetoField("adrenhud", g_optAdrenHud),
	SkeetoField("adrenhud_abs", g_adrenHudAbs),
	SkeetoField("adrenhud_align", g_adrenHudAlign),
	SkeetoField("adrenhud_offset_x", g_adrenHudOffX),
	SkeetoField("adrenhud_offset_y", g_adrenHudOffY),
	SkeetoField("adrenhud_font", g_adrenHudFont),
	SkeetoField("shovehud", g_optShoveHud),
	SkeetoField("shovehud_texture", g_shoveHudTexture),
	SkeetoField("shovehud_abs", g_shoveHudAbs),
	SkeetoField("shovehud_align", g_shoveHudAlign),
	SkeetoField("shovehud_offset_x", g_shoveHudOffX),
	SkeetoField("shovehud_offset_y", g_shoveHudOffY),
	SkeetoField("shovehud_font", g_shoveHudFont),
	SkeetoField("firegatehud", g_optFireGateHud),
	SkeetoField("firegatehud_abs", g_fireGateHudAbs),
	SkeetoField("firegatehud_offset_x", g_fireGateHudOffX),
	SkeetoField("firegatehud_offset_y", g_fireGateHudOffY),
	SkeetoField("firegatehud_size", g_fireGateHudSize),
	SkeetoField("firegatehud_side", g_fireGateHudSide),
	SkeetoField("haz_molotov", g_optHazMolotov),
	SkeetoField("haz_bilejar", g_optHazBileJar),
	SkeetoField("haz_spitter", g_optHazSpitter),
	SkeetoField("hazhud_abs", g_hazHudAbs),
	SkeetoField("hazhud_align", g_hazHudAlign),
	SkeetoField("hazhud_offset_x", g_hazHudOffX),
	SkeetoField("hazhud_offset_y", g_hazHudOffY),
	SkeetoField("hazhud_font", g_hazHudFont),
	SkeetoField("finalehud_abs", g_finaleHudAbs),
	SkeetoField("finalehud_align", g_finaleHudAlign),
	SkeetoField("finalehud_offset_x", g_finaleHudOffX),
	SkeetoField("finalehud_offset_y", g_finaleHudOffY),
	SkeetoField("finalehud_font", g_finaleHudFont),
	SkeetoField("revivehud_scale", g_revHudScale),
	SkeetoField("adrenhud_scale", g_adrenHudScale),
	SkeetoField("shovehud_scale", g_shoveHudScale),
	SkeetoField("hazhud_scale", g_hazHudScale),
	SkeetoField("finalehud_scale", g_finaleHudScale),
	SkeetoField("revivehud_layout_font", g_revHudLayoutFont).OnSet([] { g_satHadRevLayoutFont = true; }),
	SkeetoField("adrenhud_layout_font", g_adrenHudLayoutFont).OnSet([] { g_satHadAdrenLayoutFont = true; }),
	SkeetoField("shovehud_layout_font", g_shoveHudLayoutFont).OnSet([] { g_satHadShoveLayoutFont = true; }),
	SkeetoField("hazhud_layout_font", g_hazHudLayoutFont).OnSet([] { g_satHadHazLayoutFont = true; }),
	SkeetoField("finalehud_layout_font", g_finaleHudLayoutFont).OnSet([] { g_satHadFinaleLayoutFont = true; }),
	SkeetoField("firegatehud_reload", g_fireGateHudReload),
	SkeetoField("firegatehud_fire", g_fireGateHudFire),
	SkeetoField("tank_target_hud", g_optTankTargetHud),
	SkeetoField("tank_target_hud_abs", g_tankTargetHudAbs),
	SkeetoField("tank_target_hud_align", g_tankTargetHudAlign),
	SkeetoField("tank_target_hud_offset_x", g_tankTargetHudOffX),
	SkeetoField("tank_target_hud_offset_y", g_tankTargetHudOffY),
	SkeetoField("tank_target_hud_font", g_tankTargetHudFont),
	SkeetoField("tank_target_hud_scale", g_tankTargetHudScale),
	SkeetoField("damage_source_hud", g_optDamageSourceHud),
	SkeetoField("damage_source_hud_mode", g_damageSourceHudMode),
	SkeetoField("damage_source_hud_abs", g_damageSourceHudAbs),
	SkeetoField("damage_source_hud_align", g_damageSourceHudAlign),
	SkeetoField("damage_source_hud_offset_x", g_damageSourceHudOffX),
	SkeetoField("damage_source_hud_offset_y", g_damageSourceHudOffY),
	SkeetoField("damage_source_hud_font", g_damageSourceHudFont),
	SkeetoField("damage_source_hud_scale", g_damageSourceHudScale),
	SkeetoField("world_ff_damage_num", g_optWorldFriendlyFireDmgNum),
	SkeetoField("friendly_fire_hud", g_optFriendlyFireHud),
	SkeetoField("friendly_fire_hud_all", g_friendlyFireHudAll),
	SkeetoField("friendly_fire_reverse_compat", g_optFriendlyFireReverseCompat),
	SkeetoField("friendly_fire_hud_abs", g_friendlyFireHudAbs),
	SkeetoField("friendly_fire_hud_align", g_friendlyFireHudAlign),
	SkeetoField("friendly_fire_hud_offset_x", g_friendlyFireHudOffX),
	SkeetoField("friendly_fire_hud_offset_y", g_friendlyFireHudOffY),
	SkeetoField("friendly_fire_hud_font", g_friendlyFireHudFont),
	SkeetoField("friendly_fire_hud_scale", g_friendlyFireHudScale),
	SkeetoField("si_aggro_hud", g_optSiAggroHud),
	SkeetoField("si_aggro_hud_abs", g_siAggroHudAbs),
	SkeetoField("si_aggro_hud_align", g_siAggroHudAlign),
	SkeetoField("si_aggro_hud_offset_x", g_siAggroHudOffX),
	SkeetoField("si_aggro_hud_offset_y", g_siAggroHudOffY),
	SkeetoField("si_aggro_hud_font", g_siAggroHudFont),
	SkeetoField("si_aggro_hud_scale", g_siAggroHudScale),
	SkeetoField("witch_rage_hud", g_optWitchRageHud),
	SkeetoField("witch_rage_hud_wander", g_witchRageHudWander),
	SkeetoField("witch_rage_hud_abs", g_witchRageHudAbs),
	SkeetoField("witch_rage_hud_align", g_witchRageHudAlign),
	SkeetoField("witch_rage_hud_offset_x", g_witchRageHudOffX),
	SkeetoField("witch_rage_hud_offset_y", g_witchRageHudOffY),
	SkeetoField("witch_rage_hud_font", g_witchRageHudFont),
	SkeetoField("witch_rage_hud_scale", g_witchRageHudScale),
	SkeetoField("witch_hp_hud", g_optWitchHpHud),
	SkeetoField("witch_hp_hud_abs", g_witchHpHudAbs),
	SkeetoField("witch_hp_hud_align", g_witchHpHudAlign),
	SkeetoField("witch_hp_hud_offset_x", g_witchHpHudOffX),
	SkeetoField("witch_hp_hud_offset_y", g_witchHpHudOffY),
	SkeetoField("witch_hp_hud_font", g_witchHpHudFont),
	SkeetoField("witch_hp_hud_scale", g_witchHpHudScale),
	SkeetoField("boss_dmg_board_hud", g_optBossDmgBoardHud),
	SkeetoField("boss_dmg_board_hud_abs", g_bossDmgBoardHudAbs),
	SkeetoField("boss_dmg_board_hud_align", g_bossDmgBoardHudAlign),
	SkeetoField("boss_dmg_board_hud_offset_x", g_bossDmgBoardHudOffX),
	SkeetoField("boss_dmg_board_hud_offset_y", g_bossDmgBoardHudOffY),
	SkeetoField("boss_dmg_board_hud_font", g_bossDmgBoardHudFont),
	SkeetoField("boss_dmg_board_hud_scale", g_bossDmgBoardHudScale),
	SkeetoField("ignite_hud", g_optIgniteHud),
	SkeetoField("ignite_hud_abs", g_igniteHudAbs),
	SkeetoField("ignite_hud_align", g_igniteHudAlign),
	SkeetoField("ignite_hud_offset_x", g_igniteHudOffX),
	SkeetoField("ignite_hud_offset_y", g_igniteHudOffY),
	SkeetoField("ignite_hud_font", g_igniteHudFont),
	SkeetoField("ignite_hud_scale", g_igniteHudScale),
	SkeetoField("itemhud", g_itemHudSettings.enabled),
	SkeetoField("itemhud_abs", g_itemHudSettings.absolute),
	SkeetoField("itemhud_align", g_itemHudSettings.align),
	SkeetoField("itemhud_offset_x", g_itemHudSettings.offsetX),
	SkeetoField("itemhud_offset_y", g_itemHudSettings.offsetY),
	SkeetoField("itemhud_scale", g_itemHudSettings.scale),
};

struct SatelliteHudSettingsReg {
	SatelliteHudSettingsReg() {
		SkeetoSettingsRegisterFields("satellite_hud", kSatelliteHudFields, nullptr, &SatelliteHudSettingsReset, true);
	}
};
static SatelliteHudSettingsReg g_satelliteHudSettingsReg;
