#include "menu/pages/skeeto_supply_scan_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "settings/skeeto_scan_outline_settings.h"
#include "clientux/scan/skeeto_acid_outline.h"
#include "menu/pages/skeeto_interact_scan_menu.h"
#include "menu/shell/skeeto_menu_row.h"
#include "shared/skeeto_client_perf_types.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_supply_scan_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "settings/skeeto_listen_local_settings.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/system/skeeto_force_cvars.h"

static int CycleWrapDir(int v, int lo, int hi, int dir) {
	if (hi < lo) return v;
	if (v < lo || v > hi) v = lo;
	int span = hi - lo + 1;
	int rel = v - lo;
	rel = (rel + (dir >= 0 ? dir : span + dir)) % span;
	return lo + rel;
}

int g_supplyScanFilterCat = -1;

void SupplyScanFilterFreshEntry() {
	g_supplyScanFilterCat = -1;
}

int SupplyScanCatKindCount(int cat) {
	int count = 0;
	for (const auto& kind : kSupplyScanKinds)
		if (kind.cat == cat) ++count;
	return count;
}

const SupplyScanKindDef* SupplyScanFilterKindAt(int cat, int itemIndex) {
	int seen = 0;
	for (const auto& kind : kSupplyScanKinds) {
		if (kind.cat != cat) continue;
		if (seen == itemIndex) return &kind;
		++seen;
	}
	return nullptr;
}

int SupplyScanFilterPageCount() {
	if (g_supplyScanFilterCat < 0 || g_supplyScanFilterCat > 4) return 1;
	const int rows = 1 + SupplyScanCatKindCount(g_supplyScanFilterCat);
	return (rows + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}

bool SupplyScanMenuAdjust(int direction) {
	if (g_menuPage == kMenuPageSupplyScanHud) {
		if (MenuFontAdjustHeld()) {
			g_supplyScanHudFont = ClampAdd(g_supplyScanHudFont, direction * kHudFontStep, kHudFontMin, kHudFontMax);
			ClampSupplyScanHud();
			SaveSettings();
		} else {
			MenuBumpHudScale(g_supplyScanHudScale, direction * kHudScaleStep);
		}
		return true;
	}
	if (!g_menuVisible || g_menuPage != kMenuPageSupplyScan) return false;
	const auto* item = SupplyScanMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	const int step = direction < 0 ? -1 : 1;
	switch (item->action) {
	case SupplyScanMenuAction::AdjustRadius: {
		const int next = ClampAdd(g_supplyScanRadius, step * 200, 400, 3200);
		if (next == g_supplyScanRadius) return true;
		g_supplyScanRadius = next;
		break;
	}
	case SupplyScanMenuAction::AdjustHold: {
		const int next = ClampAdd(g_supplyScanHoldSec, step, 1, 15);
		if (next == g_supplyScanHoldSec) return true;
		g_supplyScanHoldSec = next;
		break;
	}
	case SupplyScanMenuAction::AdjustLimit: {
		const int next = ClampAdd(g_supplyScanSlotLimit, step * 32, kSupplyScanSlotMin, kSupplyScanSlotMax);
		if (next == g_supplyScanSlotLimit) return true;
		g_supplyScanSlotLimit = next;
		break;
	}
	case SupplyScanMenuAction::ColorHealth:
	case SupplyScanMenuAction::ColorAmmo:
	case SupplyScanMenuAction::ColorThrow:
	case SupplyScanMenuAction::ColorWeapon: {
		const int which = (int)item->action - (int)SupplyScanMenuAction::ColorHealth;
		const int next = CycleWrapDir(g_supplyScanColor[which], 0, kAcidOutlineColorCount - 1, step);
		if (next == g_supplyScanColor[which]) return true;
		g_supplyScanColor[which] = next;
		break;
	}
	default:
		return false;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool SupplyScanMenuKey(int digit) {
	if (g_menuPage == kMenuPageClientPerf) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript, 2);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ClientPerfMenuItem* item = ClientPerfMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		const int group = ClientPerfGroupFromAction(item->action);
		if (item->action == ClientPerfMenuAction::ToggleListenNet && !ListenDetectHost()) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		g_optClientPerf[group] = !g_optClientPerf[group];
		ClientPerfPump(true);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageSupplyScan) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const SupplyScanMenuItem* item = SupplyScanMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		if (SupplyScanAdjustable(item->action)) return MenuSelectChoice(digit);
		switch (item->action) {
		case SupplyScanMenuAction::Toggle:
			SupplyScanToggle();
			break;
		case SupplyScanMenuAction::ToggleSound:
			g_optSupplyScanSound = !g_optSupplyScanSound;
			break;
		case SupplyScanMenuAction::ToggleFx:
			g_optSupplyScanFx = !g_optSupplyScanFx;
			break;
		case SupplyScanMenuAction::OpenFilter:
			MenuNavigate(kMenuPageSupplyScanFilter);
			EngClientCmd("play buttons/button14");
			return true;
		case SupplyScanMenuAction::OpenHud:
			MenuNavigate(kMenuPageSupplyScanHud);
			EngClientCmd("play buttons/button14");
			return true;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageSupplyScanFilter) {
		if (digit == 0) {
			if (g_supplyScanFilterCat >= 0) {
				g_supplyScanFilterCat = -1;
				MenuNavigate(g_menuPage);
			} else {
				MenuNavigate(kMenuPageSupplyScan);
			}
			EngClientCmd("play buttons/button11");
			return true;
		}
		if (g_supplyScanFilterCat < 0 || g_supplyScanFilterCat > 4) {
			if (g_supplyScanFilterCat > 4) SupplyScanFilterFreshEntry();
			const auto* item = MenuRowAt(kSupplyScanFilterCatItems, g_menuSub, digit);
			if (!item) return true;
			g_supplyScanFilterCat = item->cat;
			MenuNavigate(g_menuPage);
			EngClientCmd("play buttons/button14");
			return true;
		}
		const int rows = 1 + SupplyScanCatKindCount(g_supplyScanFilterCat);
		const int row = g_menuSub * kMenuItemsPerPage + digit - 1;
		if (row < 0 || row >= rows) return true;
		if (row == 0)
			g_supplyScanCatGate ^= 1u << g_supplyScanFilterCat;
		else {
			const SupplyScanKindDef* def = SupplyScanFilterKindAt(g_supplyScanFilterCat, row - 1);
			if (!def) return true;
			g_supplyScanFilter ^= 1ull << (int)(def - kSupplyScanKinds);
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageSupplyScanHud) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSupplyScan);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const SupplyScanHudMenuItem* item = MenuRowAt(kSupplyScanHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case SupplyScanHudMenuAction::Toggle:
			SupplyScanHudToggle();
			break;
		case SupplyScanHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case SupplyScanHudMenuAction::ResetPosition:
			SupplyScanHudResetPos();
			break;
		default:
			return true;
		}
		ClampSupplyScanHud();
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

void ClientPerfMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageClientPerf) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::ClientPerfTitle, L"客户端性能预设  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::ClientPerfHint,
	        L"    按组写入 ConVar；关闭还原本组。不含加载提速已管的 mod_load_*。收益因机而异，默认关。"),
	    MenuHintGap());
	const bool host = ListenDetectHost();
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const ClientPerfMenuItem* item = ClientPerfMenuItemAt(g_menuSub, digit);
		if (!item) break;
		const int group = ClientPerfGroupFromAction(item->action);
		const bool locked = item->action == ClientPerfMenuAction::ToggleListenNet && !host;
		const bool on = g_optClientPerf[group];
		swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(on));
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, locked ? ui.cMuted : MenuToggleStyle(on), buf);
		y += lh;
		if (item->action == ClientPerfMenuAction::ToggleParticles)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::ClientPerfParticlesHint, L"    粒子回退倍率与 mat_reduceparticles。"), MenuHintGap());
		else if (item->action == ClientPerfMenuAction::ToggleBones)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::ClientPerfBonesHint, L"    物理 tick、骨骼混合与 SIMD 相关项。"), MenuHintGap());
		else if (item->action == ClientPerfMenuAction::ToggleRender)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::ClientPerfRenderHint, L"    阴影 / 雾 / 帧缓冲复制等渲染项。"), MenuHintGap());
		else if (item->action == ClientPerfMenuAction::ToggleSound)
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::ClientPerfSoundHint, L"    声音异步与 dsp_slow_cpu（可能损听感）。"), MenuHintGap());
		else if (item->action == ClientPerfMenuAction::ToggleListenNet)
			y = SurfWrapDesign(y, locked ? ui.cMuted : ui.cHint,
			    locked
			        ? UiText(UiId::ClientPerfListenNetLocked, L"    仅听服主机可用；当前非主机已锁定。")
			        : UiText(UiId::ClientPerfListenNetHint,
			              L"    听服 pure/consistency 与 cl_interp_npcs；不改 tick/nb/lerp 主路径。「允许 0 lerp」优先占用 min_interp_ratio。"),
			    MenuHintGap());
	}
	ui.Footer();
}

void SupplyScanMenuPaintBundle(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	if (g_menuPage == kMenuPageSupplyScan) {
		const int pages = SupplyScanMenuPageCount();
		swprintf_s(buf, 192, UiText(UiId::SupplyScanTitle, L"物资扫描，即Survivor Sense (%d/%d)"), g_menuSub + 1,
		    pages);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const SupplyScanMenuItem* item = SupplyScanMenuItemAt(g_menuSub, digit);
			if (!item) break;
			MenuRowStyle color = ui.cText;
			COLORREF swatch = CLR_INVALID;
			buf[0] = 0;
			switch (item->action) {
			case SupplyScanMenuAction::Toggle:
				swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_optSupplyScan));
				color = MenuToggleStyle(g_optSupplyScan);
				break;
			case SupplyScanMenuAction::AdjustRadius:
				swprintf_s(buf, 192, UiText(item->id, item->text), g_supplyScanRadius);
				color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case SupplyScanMenuAction::AdjustHold:
				swprintf_s(buf, 192, UiText(item->id, item->text), g_supplyScanHoldSec);
				color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case SupplyScanMenuAction::AdjustLimit:
				swprintf_s(buf, 192, UiText(item->id, item->text), g_supplyScanSlotLimit);
				color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case SupplyScanMenuAction::ColorHealth:
			case SupplyScanMenuAction::ColorAmmo:
			case SupplyScanMenuAction::ColorThrow:
			case SupplyScanMenuAction::ColorWeapon: {
				const int which = (int)item->action - (int)SupplyScanMenuAction::ColorHealth;
				swprintf_s(buf, 192, UiText(item->id, item->text), AcidOutlineColorName(g_supplyScanColor[which]));
				swatch = AcidOutlineColorRgb(g_supplyScanColor[which]);
				color = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			}
			case SupplyScanMenuAction::ToggleSound:
				swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_optSupplyScanSound));
				color = MenuToggleStyle(g_optSupplyScanSound);
				break;
			case SupplyScanMenuAction::ToggleFx:
				swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_optSupplyScanFx));
				color = MenuToggleStyle(g_optSupplyScanFx);
				break;
			case SupplyScanMenuAction::OpenFilter:
			case SupplyScanMenuAction::OpenHud:
				wcsncpy_s(buf, _countof(buf), UiText(item->id, item->text), _TRUNCATE);
				color = ui.cText;
				break;
			default:
				buf[0] = 0;
				color = ui.cMuted;
				break;
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, color, buf, swatch);
			y += lh;
			if (item->action == SupplyScanMenuAction::Toggle)
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::SupplyScanToggleHint,
				        L"    开启后，按下绑定按键才会扫描。控制台绑定：bind <按键> skeeto_supply_scan。"),
				    MenuHintGap());
			else if (item->action == SupplyScanMenuAction::AdjustRadius)
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::SupplyScanRadiusHint, L"    扫描波最远到达的距离。默认 1600，可调 400-3200。"),
				    MenuHintGap());
			else if (item->action == SupplyScanMenuAction::AdjustHold)
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::SupplyScanHoldHint,
				        L"    物资描边保留多久。默认 5 秒，可调 1-15 秒。墙后的物资一样会亮。"),
				    MenuHintGap());
			else if (item->action == SupplyScanMenuAction::AdjustLimit)
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::SupplyScanLimitHint,
				        L"    一次扫描最多同时描边多少件物资。默认 192，可调 32-512。更近的会优先留下。"),
				    MenuHintGap());
			else if (item->action == SupplyScanMenuAction::OpenFilter)
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::SupplyScanFilterEntryHint,
				        L"    默认扫描全部物资。本类全部是这一类自己的总开关，和下面每一项分开。关掉其中一项不会动总开关。"),
				    MenuHintGap());
			else if (item->action == SupplyScanMenuAction::OpenHud)
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::SupplyScanHudEntryHint,
				        L"    这一次扫描到的物资和数量。图标和物资雷达是同一套。默认开启。"),
				    MenuHintGap());
			else if (item->action == SupplyScanMenuAction::ToggleSound)
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::SupplyScanSoundHint,
				        L"    扫描时播放 sound\\skeeto\\scan\\scan.wav。支持松散文件和已挂载 VPK。"),
				    MenuHintGap());
		}
		ui.Footer();
		ui.PageNav(pages);
	}
	if (g_menuPage == kMenuPageSupplyScanFilter) {
		ui.Line(10, ui.cTitle, UiText(UiId::SupplyScanFilterTitle, L"物资过滤"));
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		if (g_supplyScanFilterCat < 0) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::SupplyScanFilterHint,
			        L"    默认全部扫描。进入某一类后，可以关掉这一类，或只关掉其中几种。"),
			    MenuHintGap());
			for (int i = 0; i < (int)_countof(kSupplyScanFilterCatItems); ++i) {
				const SupplyScanFilterCatItem& item = kSupplyScanFilterCatItems[i];
				wcsncpy_s(buf, _countof(buf), UiText(item.id, item.text), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), i + 1);
				ui.Line(y, ui.cText, buf);
				y += lh;
			}
		} else {
			const int cat = g_supplyScanFilterCat;
			const int rows = 1 + SupplyScanCatKindCount(cat);
			for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
				const int row = g_menuSub * kMenuItemsPerPage + digit - 1;
				if (row >= rows) break;
				if (row == 0) {
					const bool gate = (g_supplyScanCatGate & (1u << cat)) != 0;
					swprintf_s(buf, 192, UiText(UiId::SupplyScanFilterAll, L"[1] 本类全部 %s"), MenuOnOff(gate));
					MenuRenumberItem(buf, _countof(buf), digit);
					ui.Line(y, MenuToggleStyle(gate), buf);
				} else {
					const SupplyScanKindDef* def = SupplyScanFilterKindAt(cat, row - 1);
					if (!def) break;
					const bool on = (g_supplyScanFilter & (1ull << (int)(def - kSupplyScanKinds))) != 0;
					swprintf_s(buf, 192, UiText(UiId::SupplyScanFilterRow, L"[1] %s %s"),
					    UiText(def->nameId, def->name), MenuOnOff(on));
					MenuRenumberItem(buf, _countof(buf), digit);
					ui.Line(y, MenuToggleStyle(on), buf);
				}
				y += lh;
			}
		}
		ui.Footer();
		ui.PageNav(SupplyScanFilterPageCount());
	}
	if (g_menuPage == kMenuPageSupplyScanHud) {
		swprintf_s(buf, 192, UiText(UiId::SupplyScanHudTitle, L"扫描结果  v%s"), SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::SupplyScanHudToggleHint, L"    显示这一次扫描到的物资和数量。方向键挪位置，Shift 大步。"),
		    MenuHintGap());
		for (int i = MenuRowBegin(kSupplyScanHudMenuItems, g_menuSub);
		    i < MenuRowEnd(kSupplyScanHudMenuItems, g_menuSub); ++i) {
			const int digit = MenuRowDigit(i);
			MenuRowStyle rowColor = ui.cText;
			switch (kSupplyScanHudMenuItems[i].action) {
			case SupplyScanHudMenuAction::Toggle:
				swprintf_s(buf, 192, UiText(UiId::SupplyScanHudToggle, L"[1] 扫描结果 %s"),
				    MenuOnOff(g_optSupplyScanHud));
				rowColor = MenuToggleStyle(g_optSupplyScanHud);
				break;
			case SupplyScanHudMenuAction::AdjustScale:
				swprintf_s(buf, 192,
				    UiText(UiId::SupplyScanHudSize, L"[2] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】"),
				    g_supplyScanHudScale, g_supplyScanHudFont);
				rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
				break;
			case SupplyScanHudMenuAction::ResetPosition:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::SupplyScanHudReset, L"[3] 复位位置（右侧）"), _TRUNCATE);
				break;
			default:
				buf[0] = L'\0';
				rowColor = ui.cMuted;
				break;
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, rowColor, buf);
			y += lh + 4;
		}
		ui.Footer();
	}
}
