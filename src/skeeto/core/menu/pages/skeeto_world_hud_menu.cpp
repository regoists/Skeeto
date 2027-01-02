#include "menu/pages/skeeto_world_hud_menu.h"
#include "menu/pages/skeeto_interaction_style_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/menu.generated.h"
#include "shared/ui_ids/client.generated.h"
#include "skeeto_version.generated.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "clientux/combat/skeeto_si_health.h"
#include "clientux/combat/skeeto_stagger_hud.h"
#include "clientux/combat/skeeto_stagger_hud_externs.h"
#include "clientux/system/skeeto_tank_predict.h"
#include "clientux/system/skeeto_tank_predict_externs.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/shared/skeeto_interaction_skin.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "hud/world/skeeto_corpse_mark.h"
#include "hud/world/skeeto_downed_mark.h"
#include "hud/world/skeeto_rescue_notice.h"
#include "hud/world/skeeto_si_head_mark.h"
#include "hud/world/skeeto_tank_rock_path.h"
#include "hud/world/skeeto_world_notice.h"
#include "settings/skeeto_hud_visibility.h"

static constexpr WorldNoticeBadge WorldNoticeMenuBadge(int page) {
	switch (page) {
	case kMenuPageWorldNoticeMeleeSkeet: return WorldNoticeBadge::MeleeSkeet;
	case kMenuPageWorldNoticeLevel: return WorldNoticeBadge::Level;
	case kMenuPageWorldNoticeSkeet: return WorldNoticeBadge::Skeet;
	case kMenuPageWorldNoticeTongueCut: return WorldNoticeBadge::TongueCut;
	case kMenuPageWorldNoticeMeleeCrown: return WorldNoticeBadge::MeleeCrown;
	case kMenuPageWorldNoticeCrown: return WorldNoticeBadge::Crown;
	case kMenuPageWorldNoticeRockSkeet: return WorldNoticeBadge::RockSkeet;
	case kMenuPageWorldNoticeTankSlayer: return WorldNoticeBadge::TankSlayer;
	case kMenuPageWorldNoticeBlackWhite: return WorldNoticeBadge::BlackWhite;
	default: return WorldNoticeBadge::Count;
	}
}

static constexpr bool IsWorldNoticeSettingsPage(int page) {
	return page == kMenuPageWorldInteraction || WorldNoticeMenuBadge(page) != WorldNoticeBadge::Count;
}

static const WorldHudMenuItem* WorldNoticeMenuTargetForPage(int page) {
	if (!IsWorldNoticeSettingsPage(page)) return nullptr;
	for (const auto& item : kWorldHudMenu)
		if (item.targetPage == page) return &item;
	return nullptr;
}

static WorldNoticeBadge WorldNoticeMenuStyleBadge(int page, int digit) {
	if (digit == 2) return WorldNoticeMenuBadge(page);
	if (digit == 3 && page == kMenuPageWorldNoticeCrown) return WorldNoticeBadge::PerfectCrown;
	return WorldNoticeBadge::Count;
}

static constexpr bool WorldHudMenuItemsValid() {
	for (int i = 0; i < _countof(kWorldHudMenu); ++i) {
		const WorldHudMenuItem& item = kWorldHudMenu[i];
		if ((item.action == WorldHudMenuAction::OpenPage || IsWorldNoticeSettingsPage(item.targetPage))
			!= (item.targetPage >= 0)) return false;
	}
	return _countof(kWorldHudMenu) == 30 && MenuRowPages(kWorldHudMenu) == 4;
}
static_assert(WorldHudMenuItemsValid(), "world HUD menu order, targets, or pagination need review");

static bool WorldHudMenuItemEnabled(WorldHudMenuAction action) {
	switch (action) {
	case WorldHudMenuAction::TogglePerspective: return g_optWorldHudPerspective;
	case WorldHudMenuAction::ToggleHideAll: return g_optHideAllWorldHud;
	case WorldHudMenuAction::ToggleTankRockPath: return TankRockPathEnabled();
	case WorldHudMenuAction::ToggleCorpseMark: return CorpseMarkEnabled();
	case WorldHudMenuAction::ToggleDownedMark: return DownedMarkEnabled();
	case WorldHudMenuAction::ToggleRockSkeet: return g_optWorldRockSkeet;
	case WorldHudMenuAction::ToggleTeamHud: return g_optTeamWorldHud;
	case WorldHudMenuAction::ToggleWitchKill: return g_optWorldWitchKill;
	case WorldHudMenuAction::ToggleTankKill: return g_optWorldTankKill;
	case WorldHudMenuAction::ToggleRescue: return g_optWorldRescue;
	case WorldHudMenuAction::ToggleMeleeSkeet: return g_optWorldMeleeSkeet;
	case WorldHudMenuAction::ToggleLevel: return g_optWorldLevel;
	case WorldHudMenuAction::ToggleSkeet: return g_optWorldSkeet;
	case WorldHudMenuAction::ToggleTongueCut: return g_optWorldTongueCut;
	case WorldHudMenuAction::ToggleMeleeCrown: return g_optWorldMeleeCrown;
	case WorldHudMenuAction::ToggleCrown: return g_optWorldCrown;
	case WorldHudMenuAction::ToggleActionProgress: return g_optWorldActionProgress;
	case WorldHudMenuAction::ToggleBileMark: return g_optWorldBileMark;
	case WorldHudMenuAction::ToggleTankSlayer: return g_optWorldTankSlayer;
	case WorldHudMenuAction::ToggleWitchStartle: return g_optWorldWitchStartle;
	case WorldHudMenuAction::ToggleBlackWhite: return g_optWorldBlackWhite;
	case WorldHudMenuAction::ToggleFriendlyFire: return g_optWorldFriendlyFire;
	case WorldHudMenuAction::ToggleFriendlyFireDamage: return g_optWorldFriendlyFireDmgNum;
	case WorldHudMenuAction::OpenPage: return false;
	}
	return false;
}

bool WorldHudPagesMenuKey(int digit) {
	const auto* notice = WorldNoticeMenuTargetForPage(g_menuPage);
	if (g_menuPage == kMenuPageWorldHud || notice) {
		if (digit == 0) {
			MenuNavigate(notice ? kMenuPageWorldHud : kMenuPageRoot);
			EngClientCmd("play buttons/button11");
			return true;
		}
		if (notice && digit != 1) {
			if ((g_menuPage == kMenuPageWorldInteraction && digit == 2)
				|| WorldNoticeMenuStyleBadge(g_menuPage, digit) != WorldNoticeBadge::Count)
				return MenuSelectChoice(digit);
			return true;
		}
		const WorldHudMenuItem* item = notice ? notice : MenuRowAt(kWorldHudMenu, g_menuSub, digit);
		if (!item) return true;
		if (!notice && item->targetPage >= 0) {
			MenuNavigate(item->targetPage);
			EngClientCmd("play buttons/button14");
			return true;
		}
		if (item->action == WorldHudMenuAction::ToggleHideAll) {
			g_optHideAllWorldHud = !g_optHideAllWorldHud;
			SaveSettings();
			Log("menu: hideAllWorldHud=%d", g_optHideAllWorldHud ? 1 : 0);
			EngClientCmd("play buttons/button14");
			return true;
		}
		switch (item->action) {
		case WorldHudMenuAction::ToggleTankRockPath:
			TankRockPathSetEnabled(!TankRockPathEnabled());
			break;
		case WorldHudMenuAction::ToggleCorpseMark:
			CorpseMarkSetEnabled(!CorpseMarkEnabled());
			break;
		case WorldHudMenuAction::ToggleDownedMark:
			DownedMarkSetEnabled(!DownedMarkEnabled());
			break;
		case WorldHudMenuAction::TogglePerspective:
			g_optWorldHudPerspective = !g_optWorldHudPerspective;
			break;
		case WorldHudMenuAction::ToggleTeamHud:
			g_optTeamWorldHud = !g_optTeamWorldHud;
			break;
		case WorldHudMenuAction::ToggleWitchKill:
			WorldNoticeToggleWitchKill();
			break;
		case WorldHudMenuAction::ToggleTankKill:
			WorldNoticeToggleTankKill();
			break;
		case WorldHudMenuAction::ToggleRescue:
			WorldRescueToggle();
			break;
		case WorldHudMenuAction::ToggleMeleeSkeet:
			WorldNoticeToggleMeleeSkeet();
			break;
		case WorldHudMenuAction::ToggleLevel:
			WorldNoticeToggleLevel();
			break;
		case WorldHudMenuAction::ToggleSkeet:
			WorldNoticeToggleSkeet();
			break;
		case WorldHudMenuAction::ToggleTongueCut:
			WorldNoticeToggleTongueCut();
			break;
		case WorldHudMenuAction::ToggleMeleeCrown:
			WorldNoticeToggleMeleeCrown();
			break;
		case WorldHudMenuAction::ToggleCrown:
			WorldNoticeToggleCrown();
			break;
		case WorldHudMenuAction::ToggleActionProgress:
			g_optWorldActionProgress = !g_optWorldActionProgress;
			break;
		case WorldHudMenuAction::ToggleBileMark:
			WorldNoticeToggleBileMark();
			break;
		case WorldHudMenuAction::ToggleRockSkeet:
			WorldNoticeToggleRockSkeet();
			break;
		case WorldHudMenuAction::ToggleTankSlayer:
			WorldNoticeToggleTankSlayer();
			break;
		case WorldHudMenuAction::ToggleWitchStartle:
			WorldNoticeToggleWitchStartle();
			break;
		case WorldHudMenuAction::ToggleBlackWhite:
			g_optWorldBlackWhite = !g_optWorldBlackWhite;
			// The badge is state-driven from the per-teammate gather; nothing to clear.
			break;
		case WorldHudMenuAction::ToggleFriendlyFire:
			WorldNoticeToggleFriendlyFire();
			break;
		case WorldHudMenuAction::ToggleFriendlyFireDamage:
			ClientDmgNumToggle(DamageNumberKind::FriendlyFire);
			break;
		case WorldHudMenuAction::ToggleHideAll:
		case WorldHudMenuAction::OpenPage:
			return true;
		}
		AttackClearUnusedTrackers();
		SaveSettings();
		Log("menu: worldHud hp=%d compact=%d dmg=%d ffDmg=%d team=%d stagger=%d witch=%d tank=%d rescue=%d meleeSkeet=%d level=%d skeet=%d tongue=%d meleeCrown=%d crown=%d action=%d bile=%d tankSlayer=%d startle=%d blackWhite=%d",
			g_optClientInfectedHp ? 1 : 0, g_optClientInfectedHpCompact ? 1 : 0, g_optClientDmgNum ? 1 : 0,
			g_optWorldFriendlyFireDmgNum ? 1 : 0,
			g_optTeamWorldHud ? 1 : 0, g_optStaggerHud ? 1 : 0,
			g_optWorldWitchKill ? 1 : 0,
			g_optWorldTankKill ? 1 : 0, g_optWorldRescue ? 1 : 0,
			g_optWorldMeleeSkeet ? 1 : 0, g_optWorldLevel ? 1 : 0,
			g_optWorldSkeet ? 1 : 0, g_optWorldTongueCut ? 1 : 0,
			g_optWorldMeleeCrown ? 1 : 0, g_optWorldCrown ? 1 : 0,
			g_optWorldActionProgress ? 1 : 0, g_optWorldBileMark ? 1 : 0,
			g_optWorldTankSlayer ? 1 : 0, g_optWorldWitchStartle ? 1 : 0,
			g_optWorldBlackWhite ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageInfectedHp) {
		if (digit == 0) {
			MenuNavigate(kMenuPageWorldHud);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const InfectedHpMenuItem* item = MenuRowAt(kInfectedHpMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case InfectedHpMenuAction::Toggle:
			SiHealthToggleInfectedHp();
			break;
		case InfectedHpMenuAction::ToggleCompact:
			g_optClientInfectedHpCompact = !g_optClientInfectedHpCompact;
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageStaggerHud) {
		if (digit == 0) {
			MenuNavigate(kMenuPageWorldHud);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const StaggerHudMenuItem* item = MenuRowAt(kStaggerHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case StaggerHudMenuAction::Toggle:
			g_optStaggerHud = !g_optStaggerHud;
			if (!g_optStaggerHud) StaggerHudClear();
			break;
		case StaggerHudMenuAction::CycleStyle:
			return MenuSelectChoice(digit);
		default:
			return true;
		}
		SaveSettings();
		Log("menu: staggerHud=%d style=%d", g_optStaggerHud ? 1 : 0, g_staggerHudStyle);
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageSiHeadMark) {
		if (digit == 0) {
			MenuNavigate(kMenuPageWorldHud);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const SiHeadMarkMenuItem* item = MenuRowAt(kSiHeadMarkMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case SiHeadMarkMenuAction::CycleColor: return MenuSelectChoice(digit);
		case SiHeadMarkMenuAction::ToggleMaster: SiHeadMarkSetEnabled(!SiHeadMarkEnabled()); break;
		case SiHeadMarkMenuAction::ToggleSmoker: SiHeadMarkSetKindEnabled(kSiHeadMarkSmoker, !SiHeadMarkKindEnabled(kSiHeadMarkSmoker)); break;
		case SiHeadMarkMenuAction::ToggleBoomer: SiHeadMarkSetKindEnabled(kSiHeadMarkBoomer, !SiHeadMarkKindEnabled(kSiHeadMarkBoomer)); break;
		case SiHeadMarkMenuAction::ToggleHunter: SiHeadMarkSetKindEnabled(kSiHeadMarkHunter, !SiHeadMarkKindEnabled(kSiHeadMarkHunter)); break;
		case SiHeadMarkMenuAction::ToggleSpitter: SiHeadMarkSetKindEnabled(kSiHeadMarkSpitter, !SiHeadMarkKindEnabled(kSiHeadMarkSpitter)); break;
		case SiHeadMarkMenuAction::ToggleJockey: SiHeadMarkSetKindEnabled(kSiHeadMarkJockey, !SiHeadMarkKindEnabled(kSiHeadMarkJockey)); break;
		case SiHeadMarkMenuAction::ToggleCharger: SiHeadMarkSetKindEnabled(kSiHeadMarkCharger, !SiHeadMarkKindEnabled(kSiHeadMarkCharger)); break;
		case SiHeadMarkMenuAction::ToggleWitch: SiHeadMarkSetKindEnabled(kSiHeadMarkWitch, !SiHeadMarkKindEnabled(kSiHeadMarkWitch)); break;
		case SiHeadMarkMenuAction::ToggleTank: SiHeadMarkSetKindEnabled(kSiHeadMarkTank, !SiHeadMarkKindEnabled(kSiHeadMarkTank)); break;
		default: return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageWorldTankPredict) {
		if (digit == 0) {
			MenuNavigate(kMenuPageWorldHud);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const WorldTankPredictMenuItem* item = MenuRowAt(kWorldTankPredictMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case WorldTankPredictMenuAction::ToggleMaster: g_optWorldTankPredict = !g_optWorldTankPredict; break;
		case WorldTankPredictMenuAction::ToggleTimer: g_optWorldTankPredictTimer = !g_optWorldTankPredictTimer; break;
		case WorldTankPredictMenuAction::ToggleFacing: g_optWorldTankPredictFacing = !g_optWorldTankPredictFacing; break;
		case WorldTankPredictMenuAction::ToggleRange: g_optWorldTankPredictRange = !g_optWorldTankPredictRange; break;
		case WorldTankPredictMenuAction::ToggleTarget: g_optWorldTankPredictTarget = !g_optWorldTankPredictTarget; break;
		default: return true;
		}
		if (!WorldTankPredictWanted()) WorldTankPredictClear();
		SaveSettings();
		Log("menu: worldTankPredict=%d timer=%d facing=%d range=%d target=%d",
			g_optWorldTankPredict ? 1 : 0, g_optWorldTankPredictTimer ? 1 : 0,
			g_optWorldTankPredictFacing ? 1 : 0, g_optWorldTankPredictRange ? 1 : 0,
			g_optWorldTankPredictTarget ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

bool WorldHudPagesMenuAdjust(int dir) {
	const int digit = MenuChoiceDigit();
	if (!digit) return false;
	if (g_menuPage == kMenuPageSiHeadMark) {
		const auto* item = MenuRowAt(kSiHeadMarkMenuItems, g_menuSub, digit);
		if (!item || item->action != SiHeadMarkMenuAction::CycleColor) return false;
		SiHeadMarkAdjustColor(dir);
	} else if (g_menuPage == kMenuPageStaggerHud) {
		const auto* item = MenuRowAt(kStaggerHudMenuItems, g_menuSub, digit);
		if (!item || item->action != StaggerHudMenuAction::CycleStyle) return false;
		g_staggerHudStyle = !g_staggerHudStyle;
	} else if (g_menuPage == kMenuPageWorldInteraction && digit == 2) {
		g_worldInteractionStyle = interaction_hud::NextStyle(g_worldInteractionStyle, dir);
	} else {
		const auto badge = WorldNoticeMenuStyleBadge(g_menuPage, digit);
		if (badge == WorldNoticeBadge::Count) return false;
		g_worldNoticeTextureStyles ^= WorldNoticeBadgeBit(badge);
	}
	SaveSettings();
	return true;
}

void WorldHudHubMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageWorldHud) return;
	wchar_t buf[192]{};

	const int subN = MenuRowPages(kWorldHudMenu);
	swprintf_s(buf, 192, UiText(UiId::Text_4426d51a, L"世界HUD (%d/%d)  v%s"), g_menuSub + 1, subN, SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, ui.cHint, UiText(UiId::Text_f2ee01ed, L"人物提示、伤害数字与投掷物轨迹，各功能独立开关。"));
	int y = 80;
	const int lh = MenuDesignLineH();
	for (int row = 0; row < kMenuItemsPerPage; ++row) {
		const WorldHudMenuItem* item = MenuRowAt(kWorldHudMenu, g_menuSub, row + 1);
		if (!item) break;
		const bool drill = item->targetPage >= 0;
		const wchar_t* name = UiText(item->nameId, item->name);
		const wchar_t* desc = UiText(item->descId, item->desc);
		if (drill) {
			swprintf_s(buf, 192, UiText(UiId::MenuEnterSettingsFmt, L"[%d] %s 【进入设置】"), row + 1, name);
			ui.Line(y, ui.cText, buf); y += lh;
			if (item->action == WorldHudMenuAction::OpenPage && item->targetPage == kMenuPageClientDmgNum)
				desc = UiText(UiId::ClientDmgNumEnter, L"    进入设置开/关、数字大小与暴击阈值");
			y = SurfWrapDesign(y, ui.cMuted, desc, MenuHintGap());
		} else {
			const bool enabled = WorldHudMenuItemEnabled(item->action);
			swprintf_s(buf, 192, L"[%d] %s %s", row + 1, name, MenuOnOff(enabled));
			ui.Line(y, MenuToggleStyle(enabled), buf); y += lh;
			y = SurfWrapDesign(y, item->action == WorldHudMenuAction::ToggleHideAll
				? RGB(255, 205, 72) : ui.cMuted, desc, MenuHintGap());
		}
	}
	if (subN > 1) {
		MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
		if (!g_menuLayoutDry) {
			wchar_t tip[96]{};
			if (g_menuSub <= 0)
				wcsncpy(tip, UiText(UiId::Text_b825dd88, L"→ 下一页（→键）"), 95);
			else
				wcsncpy(tip, UiText(UiId::Text_465c2dbc, L"← 上一页（←键）"), 95);
			tip[95] = 0;
			const unsigned long useFont = MenuOutlineTipFont();
			const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
			const int tipX = MenuSx(14);
			const int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
			int tipW = SurfTextWFont(useFont, tip);
			int drawX = tipX;
			if (drawX + tipW > tipMaxR) drawX = tipMaxR - tipW;
			if (drawX < tipX) drawX = tipX;
			SurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
		}
	}
	ui.Footer();
}

void WorldNoticeSettingsPaint(MenuPagePaint& ui) {
	const auto* route = WorldNoticeMenuTargetForPage(g_menuPage);
	if (!route) return;
	ui.Line(10, ui.cTitle, UiText(route->nameId, route->name));
	ui.Rule();
	int y = 48;
	y = SurfWrapDesign(y, ui.cMuted, UiText(route->descId, route->desc), MenuHintGap());
	wchar_t buf[192]{};
	const bool enabled = WorldHudMenuItemEnabled(route->action);
	swprintf_s(buf, 192, UiText(UiId::WorldNoticeEnableFmt, L"[1] 显示提示 %s"), MenuOnOff(enabled));
	ui.Line(y, MenuToggleStyle(enabled), buf);
	const int step = MenuDesignLineH() + 7;
	y += step;
	if (g_menuPage == kMenuPageWorldInteraction) {
		swprintf_s(buf, 192, L"[2] %s [%s]",
			UiText(UiId::InteractionBarStyle, L"进度条样式"), InteractionStyleName(g_worldInteractionStyle));
		ui.Line(y, MenuChoiceLabel(buf, _countof(buf), 2, ui.cAdjust), buf);
		ui.Footer();
		return;
	}
	for (int digit = 2; digit <= 3; ++digit) {
		const auto badge = WorldNoticeMenuStyleBadge(g_menuPage, digit);
		if (badge == WorldNoticeBadge::Count) break;
		const wchar_t* name = g_menuPage != kMenuPageWorldNoticeCrown
			? UiText(UiId::WorldNoticeStyle, L"图标样式")
			: badge == WorldNoticeBadge::PerfectCrown
				? UiText(UiId::WorldNoticeStylePerfect, L"一枪秒杀图标样式")
				: UiText(UiId::WorldNoticeStyleCrown, L"普通枪杀图标样式");
		const wchar_t* style = (g_worldNoticeTextureStyles & WorldNoticeBadgeBit(badge))
			? UiText(UiId::WorldNoticeStyleTexture, L"贴图")
			: UiText(UiId::WorldNoticeStyleClassic, L"原版绘制");
		swprintf_s(buf, 192, L"[%d] %s 【%s】", digit, name, style);
		ui.Line(y, MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
		y += step;
	}
	ui.Footer();
}

void InfectedHpMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageInfectedHp) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::Text_dc574edb, L"特感血条  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_ff5c57cc, L"受到自己伤害后显示，死亡立即消失"), MenuHintGap());
	for (int i = MenuRowBegin(kInfectedHpMenuItems, g_menuSub); i < MenuRowEnd(kInfectedHpMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kInfectedHpMenuItems[i].action) {
		case InfectedHpMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_7d584006, L"[1] 显示特感血条 %s"), MenuOnOff(g_optClientInfectedHp));
			rowColor = MenuToggleStyle(g_optClientInfectedHp);
			break;
		case InfectedHpMenuAction::ToggleCompact:
			swprintf_s(buf, 192, UiText(UiId::Text_a7ea8762, L"[2] 简洁模式 %s"), MenuOnOff(g_optClientInfectedHpCompact));
			rowColor = MenuToggleStyle(g_optClientInfectedHpCompact);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kInfectedHpMenuItems[i].action == InfectedHpMenuAction::ToggleCompact)
			y = SurfWrapDesign(y - 4, ui.cMuted, UiText(UiId::Text_2fed61ea, L"    开启后只显示血条，不显示名字和血量数字"), MenuHintGap());
	}
	ui.Footer();
}

void StaggerHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageStaggerHud) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::Text_731ef2af, L"特感硬直 / 踉跄提示  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_aa843d42, L"跟踪自己刚推击或命中的一个特感，按实际踉跄动画显示在模型侧边。"), MenuHintGap());
	for (int i = MenuRowBegin(kStaggerHudMenuItems, g_menuSub); i < MenuRowEnd(kStaggerHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kStaggerHudMenuItems[i].action) {
		case StaggerHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_83cd1191, L"[1] 显示踉跄提示 %s"), MenuOnOff(g_optStaggerHud));
			rowColor = MenuToggleStyle(g_optStaggerHud);
			break;
		case StaggerHudMenuAction::CycleStyle: {
			const wchar_t* styleName = g_staggerHudStyle == 0 ? UiText(UiId::Text_f4446c93, L"黄色竖向进度条")
				: UiText(UiId::Text_6d3f2498, L"倒三角沙漏倒计时");
			swprintf_s(buf, 192, UiText(UiId::Text_14f381a3, L"[2] 显示样式 【%s】"), styleName);
			rowColor = RGB(180, 220, 255);
			break;
		}
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, kStaggerHudMenuItems[i].action != StaggerHudMenuAction::CycleStyle ? rowColor
			: MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust), buf);
		y += lh + 4;
		if (kStaggerHudMenuItems[i].action == StaggerHudMenuAction::CycleStyle) {
			y = SurfWrapDesign(y - 4, ui.cMuted, g_staggerHudStyle == 0
				? UiText(UiId::Text_2a598591, L"    黄色余量从顶部向下收缩，避免遮挡特感模型和血条。")
				: UiText(UiId::Text_975aa751, L"    倒三角沙漏随剩余时间减少填充，中央显示整数秒；最后 1 秒变红。"), MenuHintGap());
		}
	}
	ui.Footer();
}

void WorldTankPredictMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageWorldTankPredict) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::TankPredictTitle, L"Tank 行为预测  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TankPredictPageHint,
		L"跟随 Tank 的世界空间提示。出拳计时是估算，不是命中或安全窗口。Mod 可能误判。"), MenuHintGap());
	for (int i = MenuRowBegin(kWorldTankPredictMenuItems, g_menuSub); i < MenuRowEnd(kWorldTankPredictMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kWorldTankPredictMenuItems[i].action) {
		case WorldTankPredictMenuAction::ToggleMaster:
			swprintf_s(buf, 192, UiText(UiId::TankPredictMaster, L"[1] Tank 行为预测 %s"), MenuOnOff(g_optWorldTankPredict));
			rowColor = MenuToggleStyle(g_optWorldTankPredict);
			break;
		case WorldTankPredictMenuAction::ToggleTimer:
			swprintf_s(buf, 192, UiText(UiId::TankPredictTimer, L"[2] 出拳计时 %s"), MenuOnOff(g_optWorldTankPredictTimer));
			rowColor = MenuToggleStyle(g_optWorldTankPredictTimer);
			break;
		case WorldTankPredictMenuAction::ToggleFacing:
			swprintf_s(buf, 192, UiText(UiId::TankPredictFacing, L"[3] 朝向箭头 %s"), MenuOnOff(g_optWorldTankPredictFacing));
			rowColor = MenuToggleStyle(g_optWorldTankPredictFacing);
			break;
		case WorldTankPredictMenuAction::ToggleRange:
			swprintf_s(buf, 192, UiText(UiId::TankPredictRange, L"[4] 攻击范围 %s"), MenuOnOff(g_optWorldTankPredictRange));
			rowColor = MenuToggleStyle(g_optWorldTankPredictRange);
			break;
		case WorldTankPredictMenuAction::ToggleTarget:
			swprintf_s(buf, 192, UiText(UiId::TankPredictTarget, L"[5] 目标连线 %s"), MenuOnOff(g_optWorldTankPredictTarget));
			rowColor = MenuToggleStyle(g_optWorldTankPredictTarget);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kWorldTankPredictMenuItems[i].action == WorldTankPredictMenuAction::ToggleMaster) {
			y = SurfWrapDesign(y - 4, ui.cMuted, UiText(UiId::TankPredictMasterHint,
				L"    打开后由下面四项控制显示。出拳计时按预备时间与出拳间隔之和估算，不是命中或安全窗口；Mod 可能误判；投石时停出拳计时，举石预警屏幕条仍独立；朝向箭头是出拳朝向，不是假仇恨；目标连线使用现有看向目标，与屏幕仇恨面板互补。"), MenuHintGap());
		}
	}
	ui.Footer();
}

void SiHeadMarkMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSiHeadMark) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::SiHeadMarkTitle, L"特感头部标记  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::SiHeadMarkPageHint,
		L"在看得见的头部和颈部画准星。颈部打中也算爆头。隔墙不显示。"), MenuHintGap());
	for (int i = MenuRowBegin(kSiHeadMarkMenuItems, g_menuSub); i < MenuRowEnd(kSiHeadMarkMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		const SiHeadMarkMenuItem& item = kSiHeadMarkMenuItems[i];
		bool on = false;
		switch (item.action) {
		case SiHeadMarkMenuAction::CycleColor:
			swprintf_s(buf, 192, L"[%d] %s 【%s】", digit, UiText(item.nameId, item.name), SiHeadMarkColorName());
			ui.Line(y, MenuPreviewLabel(buf, _countof(buf), digit, SiHeadMarkColorRgb()), buf);
			y += lh + 4;
			continue;
		case SiHeadMarkMenuAction::ToggleMaster: on = SiHeadMarkEnabled(); break;
		case SiHeadMarkMenuAction::ToggleSmoker: on = SiHeadMarkKindEnabled(kSiHeadMarkSmoker); break;
		case SiHeadMarkMenuAction::ToggleBoomer: on = SiHeadMarkKindEnabled(kSiHeadMarkBoomer); break;
		case SiHeadMarkMenuAction::ToggleHunter: on = SiHeadMarkKindEnabled(kSiHeadMarkHunter); break;
		case SiHeadMarkMenuAction::ToggleSpitter: on = SiHeadMarkKindEnabled(kSiHeadMarkSpitter); break;
		case SiHeadMarkMenuAction::ToggleJockey: on = SiHeadMarkKindEnabled(kSiHeadMarkJockey); break;
		case SiHeadMarkMenuAction::ToggleCharger: on = SiHeadMarkKindEnabled(kSiHeadMarkCharger); break;
		case SiHeadMarkMenuAction::ToggleWitch: on = SiHeadMarkKindEnabled(kSiHeadMarkWitch); break;
		case SiHeadMarkMenuAction::ToggleTank: on = SiHeadMarkKindEnabled(kSiHeadMarkTank); break;
		default: continue;
		}
		swprintf_s(buf, 192, L"[%d] %s %s", digit, UiText(item.nameId, item.name), MenuOnOff(on));
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, MenuToggleStyle(on), buf);
		y += lh + 4;
		y = SurfWrapDesign(y - 4, ui.cMuted, UiText(item.descId, item.desc), MenuHintGap());
	}
	ui.Footer();
	ui.PageNav(MenuRowPages(kSiHeadMarkMenuItems));
}
