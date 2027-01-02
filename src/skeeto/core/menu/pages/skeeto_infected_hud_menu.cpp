#include "menu/pages/skeeto_infected_hud_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_bounded_step.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/world.generated.h"
#include "skeeto_version.generated.h"

namespace {
template <size_t N>
void PaintInfectedHud(MenuPagePaint& ui, const InfectedHudMenuItem (&items)[N],
	const wchar_t* title, const wchar_t* hint, const wchar_t* moveHint,
	bool enabled, int scale, int font) {
	wchar_t buf[192]{};
	swprintf_s(buf, _countof(buf), L"%s  v%s", title, SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	const int step = MenuDesignLineH() + 8;
	int y = SurfWrapDesign(48, ui.cHint, hint, MenuHintGap());
	for (int i = MenuRowBegin(items, g_menuSub); i < MenuRowEnd(items, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		const auto& item = items[i];
		const auto* label = UiText(item.id, item.text);
		MenuRowStyle color = ui.cText;
		switch (item.action) {
		case InfectedHudMenuAction::Toggle:
			swprintf_s(buf, _countof(buf), label, MenuOnOff(enabled));
			color = MenuToggleStyle(enabled);
			break;
		case InfectedHudMenuAction::ToggleWander:
			swprintf_s(buf, _countof(buf), label, MenuOnOff(g_witchRageHudWander));
			color = MenuToggleStyle(g_witchRageHudWander);
			break;
		case InfectedHudMenuAction::AdjustScale:
			swprintf_s(buf, _countof(buf), label, scale, font);
			color = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case InfectedHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), label, _TRUNCATE);
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, color, buf);
		y += step;
		if (item.action == InfectedHudMenuAction::ResetPosition) {
			ui.Line(y, RGB(180, 220, 255), moveHint);
			y += step;
		}
	}
	ui.Footer();
}

template <void (*Clamp)()>
bool AdjustInfectedHud(int dir, int& scale, int& font) {
	if (MenuFontAdjustHeld()) {
		font = ClampAdd(font, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		Clamp();
		SaveSettings();
	} else {
		MenuBumpHudScale(scale, dir * kHudScaleStep);
		Clamp();
	}
	return true;
}
} // namespace

bool TankTargetHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageTankTargetHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kTankTargetHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InfectedHudMenuAction::Toggle:
		g_optTankTargetHud = !g_optTankTargetHud;
		break;
	case InfectedHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InfectedHudMenuAction::ResetPosition:
		TankTargetHudResetPos();
		break;
	default:
		return true;
	}
	TankTargetHudClamp();
	SaveSettings();
	Log("menu: tankTargetHud=%d scale=%d font=%d pos=%d,%d",
		g_optTankTargetHud ? 1 : 0, g_tankTargetHudScale, g_tankTargetHudFont,
		g_tankTargetHudOffX, g_tankTargetHudOffY);
	EngClientCmd("play buttons/button14");
	return true;
}

bool TankTargetHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageTankTargetHud) return false;
	return AdjustInfectedHud<TankTargetHudClamp>(dir, g_tankTargetHudScale, g_tankTargetHudFont);
}

void TankTargetHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageTankTargetHud) return;
	PaintInfectedHud(ui, kTankTargetHudMenuItems,
		UiText(UiId::TankTargetHudTitle, L"Tank 当前仇恨目标 HUD"),
		UiText(UiId::TankTargetHudPageHint, L"已实机确认：这是 Tank 当前仇恨目标。目标为自己时显示红色提醒。"),
		UiText(UiId::TankTargetHudPositionHint, L"方向键挪位置，Shift 大步；仅在开启后每 250ms 检查一次客户端玩家槽。"),
		g_optTankTargetHud, g_tankTargetHudScale, g_tankTargetHudFont);
}

bool SiAggroHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageSiAggroHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kSiAggroHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InfectedHudMenuAction::Toggle:
		g_optSiAggroHud = !g_optSiAggroHud;
		if (!g_optSiAggroHud) SiAggroHudClear();
		break;
	case InfectedHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InfectedHudMenuAction::ResetPosition:
		SiAggroHudResetPos();
		break;
	default:
		return true;
	}
	SiAggroHudClamp();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool SiAggroHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageSiAggroHud) return false;
	return AdjustInfectedHud<SiAggroHudClamp>(dir, g_siAggroHudScale, g_siAggroHudFont);
}

void SiAggroHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSiAggroHud) return;
	PaintInfectedHud(ui, kSiAggroHudMenuItems,
		UiText(UiId::SiAggroHudEntryName, L"特感仇恨显示"),
		UiText(UiId::SiAggroHudPageHint, L"列出仇恨指向自己的特感（不含 Tank），读取与 Tank 仇恨目标相同的客户端字段。"),
		UiText(UiId::SiAggroHudPositionHint, L"方向键挪位置，Shift 大步；仅在开启后每 250ms 检查一次客户端玩家槽。"),
		g_optSiAggroHud, g_siAggroHudScale, g_siAggroHudFont);
}

bool WitchRageHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageWitchRageHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kWitchRageHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InfectedHudMenuAction::Toggle:
		g_optWitchRageHud = !g_optWitchRageHud;
		if (!g_optWitchRageHud) WitchRageHudClear();
		break;
	case InfectedHudMenuAction::ToggleWander:
		g_witchRageHudWander = !g_witchRageHudWander;
		break;
	case InfectedHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InfectedHudMenuAction::ResetPosition:
		WitchRageHudResetPos();
		break;
	default:
		return true;
	}
	WitchRageHudClamp();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool WitchRageHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageWitchRageHud) return false;
	return AdjustInfectedHud<WitchRageHudClamp>(dir, g_witchRageHudScale, g_witchRageHudFont);
}

void WitchRageHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageWitchRageHud) return;
	PaintInfectedHud(ui, kWitchRageHudMenuItems,
		UiText(UiId::WitchRageHudEntryName, L"坐妹惊扰度 HUD"),
		UiText(UiId::WitchRageHudPageHint, L"粗条为坐妹惊扰度，蓝色细条为游荡怒气；数值大于 0 或在变化时显示。"),
		UiText(UiId::WitchRageHudPositionHint, L"方向键挪位置，Shift 大步；开启后每 250ms 更新 Witch 怒气信息。"),
		g_optWitchRageHud, g_witchRageHudScale, g_witchRageHudFont);
}

bool BossDmgBoardHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageBossDmgBoardHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kBossDmgBoardHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InfectedHudMenuAction::Toggle:
		g_optBossDmgBoardHud = !g_optBossDmgBoardHud;
		BossDmgBoardClear(); // re-baseline on the next Paint after toggling
		break;
	case InfectedHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InfectedHudMenuAction::ResetPosition:
		BossDmgBoardResetPos();
		break;
	default:
		return true;
	}
	BossDmgBoardClamp();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool BossDmgBoardHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageBossDmgBoardHud) return false;
	return AdjustInfectedHud<BossDmgBoardClamp>(dir, g_bossDmgBoardHudScale, g_bossDmgBoardHudFont);
}

void BossDmgBoardHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageBossDmgBoardHud) return;
	PaintInfectedHud(ui, kBossDmgBoardHudMenuItems,
		UiText(UiId::BossDmgBoardEntryName, L"Boss 伤害排行 HUD"),
		UiText(UiId::BossDmgBoardPageHint, L"伤害为检查点 Tank / Witch 伤害累计值相对上次 Boss 击杀或回合开始的增量。"),
		UiText(UiId::BossDmgBoardPositionHint, L"方向键挪位置，Shift 大步；只在 Tank / Witch 死亡时读取生还者伤害累计。"),
		g_optBossDmgBoardHud, g_bossDmgBoardHudScale, g_bossDmgBoardHudFont);
}

bool IgniteHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageIgniteHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kIgniteHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InfectedHudMenuAction::Toggle:
		g_optIgniteHud = !g_optIgniteHud;
		if (!g_optIgniteHud) IgniteHudClear();
		break;
	case InfectedHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InfectedHudMenuAction::ResetPosition:
		IgniteHudResetPos();
		break;
	default:
		return true;
	}
	IgniteHudClamp();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool IgniteHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageIgniteHud) return false;
	return AdjustInfectedHud<IgniteHudClamp>(dir, g_igniteHudScale, g_igniteHudFont);
}

void IgniteHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageIgniteHud) return;
	PaintInfectedHud(ui, kIgniteHudMenuItems,
		UiText(UiId::IgniteHudEntryName, L"Boss 点燃提示 HUD"),
		UiText(UiId::IgniteHudPageHint, L"使用 zombie_ignited 事件，受害者为 Witch 或 Tank 时提示约 3 秒。"),
		UiText(UiId::IgniteHudPositionHint, L"方向键挪位置，Shift 大步移动。"),
		g_optIgniteHud, g_igniteHudScale, g_igniteHudFont);
}

bool WitchHpHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageWitchHpHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kWitchHpHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InfectedHudMenuAction::Toggle:
		g_optWitchHpHud = !g_optWitchHpHud;
		WitchHpReleaseIfUnused();
		break;
	case InfectedHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InfectedHudMenuAction::ResetPosition:
		WitchHpHudResetPos();
		break;
	default:
		return true;
	}
	WitchHpHudClamp();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool WitchHpHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageWitchHpHud) return false;
	return AdjustInfectedHud<WitchHpHudClamp>(dir, g_witchHpHudScale, g_witchHpHudFont);
}

void WitchHpHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageWitchHpHud) return;
	PaintInfectedHud(ui, kWitchHpHudMenuItems,
		UiText(UiId::WitchHpHudEntryName, L"Witch 血量 HUD"),
		UiText(UiId::WitchHpHudPageHint, L"屏幕 HUD，不跟随 Witch 模型。客户端无 Witch 实体血量，远程按官方默认 1000 减去检查点伤害估算；受伤时显示。主机读取实际血量。"),
		UiText(UiId::WitchHpHudPositionHint, L"方向键挪位置，Shift 大步；开启后每 250ms 读取生还者对 Witch 的检查点伤害累计。"),
		g_optWitchHpHud, g_witchHpHudScale, g_witchHpHudFont);
}
