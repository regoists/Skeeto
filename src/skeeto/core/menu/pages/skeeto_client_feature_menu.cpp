#include "menu/pages/skeeto_client_feature_menu.h"
#include "menu/pages/skeeto_world_hud_menu.h"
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
#include "clientux/listen/skeeto_silent_si.h"
#include "clientux/system/skeeto_bot_names.h"
#include "clientux/system/skeeto_screenfade.h"
#include "clientux/system/skeeto_script_extras.h"
#include "clientux/system/skeeto_script_extras_externs.h"
#include "clientux/system/skeeto_throw_land.h"

static_assert(_countof(kBotNamesMenuItems) == kBotNameCount + 1);
static_assert(_countof(kParryFlashMenuItems) == 13 && MenuRowPages(kParryFlashMenuItems) == 2,
	"parry flash menu order or pagination needs review");

constexpr int BotNamesRoleIndex(BotNamesMenuAction action) {
	return (int)action - (int)BotNamesMenuAction::OpenEditRole0;
}

static const wchar_t* SilentSiSourceName() {
	return g_silentSiSettings.source == 1 ? UiText(UiId::Text_eb05cb72, L"原版出场音乐")
		: UiText(UiId::Text_0e079f78, L"原版 alert");
}
static const wchar_t* SilentSiSourceHint() {
	return g_silentSiSettings.source == 1
		? UiText(UiId::Text_7968000d, L"    用原版每种特感的出场音乐（sound/music/bacteria）替代 alert。文件本身是单声道，方向感来自 [2] 的近距离补声；需要先开启游戏音乐音量。")
		: UiText(UiId::Text_6f8bd946, L"    原版特感的 alert 提示音。先选中来源，再用 - / + 切换。");
}

static constexpr int ThrowLandParentSubpage() {
	for (int i = 0; i < _countof(kWorldHudMenu); ++i)
		if (kWorldHudMenu[i].targetPage == kMenuPageThrowLand) return i / kMenuItemsPerPage;
	return -1;
}
static_assert(ThrowLandParentSubpage() >= 0, "throw preview needs a world HUD entry");

struct ThrowLandStyleText { UiTextEntry name, hint; };
static constexpr ThrowLandStyleText kThrowLandStyles[] = {
	{{UiId::ThrowLandStyleClassic, L"原版线条"},
	 {UiId::ThrowLandClassicHint, L"    保留原来的细线与落点标记，画面最简洁。"}},
	{{UiId::ThrowLandStyleBeam, L"光束"},
	 {UiId::ThrowLandBeamHint, L"    冰蓝软边包住白色亮芯，形成连续光束。"}},
	{{UiId::ThrowLandStyleHelix, L"螺旋轨道"},
	 {UiId::ThrowLandHelixHint, L"    青紫双色绕预测中心线盘旋，形成动态螺旋轨道。"}},
	{{UiId::ThrowLandStyleTunnel, L"全息通道"},
	 {UiId::ThrowLandTunnelHint, L"    绿色截面环与边轨组成全息通道，中心线指示实际弹道。"}},
};
static_assert(_countof(kThrowLandStyles) == kThrowStyleCount);

static bool* ParryFlashMenuValue(ParryFlashMenuAction action) {
	switch (action) {
	case ParryFlashMenuAction::CycleSound:
	case ParryFlashMenuAction::CycleFlashDuration: return nullptr;
	case ParryFlashMenuAction::ToggleMaster: return &g_optParry;
	case ParryFlashMenuAction::ToggleWhiteFlash: return &g_optParryWhiteFlash;
	case ParryFlashMenuAction::ToggleHunter: return &g_optParryHunter;
	case ParryFlashMenuAction::ToggleJockey: return &g_optParryJockey;
	case ParryFlashMenuAction::ToggleLevel: return &g_optParryLevel;
	case ParryFlashMenuAction::ToggleRock: return &g_optParryRock;
	case ParryFlashMenuAction::ToggleTongue: return &g_optParryTongue;
	case ParryFlashMenuAction::ToggleBoomer: return &g_optParryBoomer;
	case ParryFlashMenuAction::ToggleWitch: return &g_optParryWitch;
	case ParryFlashMenuAction::ToggleSkeet: return &g_optParrySkeet;
	case ParryFlashMenuAction::ToggleMeleeSkeet: return &g_optParryMeleeSkeet;
	}
	return nullptr;
}

bool ClientFeatureHubMenuKey(int digit) {
	if (g_menuPage == kMenuPageSilentSi) {
		if (digit == 0) {
			MenuNavigate(kMenuPageClientConvenience);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const SilentSiMenuItem* item = MenuRowAt(kSilentSiMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case SilentSiMenuAction::Toggle:
			SilentSiToggle();
			Log("menu: clientSilentSi=%d", g_silentSiSettings.enabled ? 1 : 0);
			break;
		case SilentSiMenuAction::ToggleProximity:
			SilentSiToggleProximity();
			Log("menu: clientSilentSiProximity=%d", g_silentSiSettings.proximity ? 1 : 0);
			break;
		case SilentSiMenuAction::CycleSource:
			return MenuSelectChoice(digit);
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageBotNames) {
		if (digit == 0) {
			MenuNavigate(kMenuPageClientConvenience);
			BotNameDismissMenuStatus();
			EngClientCmd("play buttons/button11");
			return true;
		}
		const BotNamesMenuItem* item = MenuRowAt(kBotNamesMenuItems, g_menuSub, digit);
		if (!item) return true;
		if (item->action == BotNamesMenuAction::Toggle) {
			BotNameSaveEnabled(!g_optClientBotNames);
			Log("menu: clientBotNames=%d", g_optClientBotNames ? 1 : 0);
		} else {
			BotNameBeginEdit(BotNamesRoleIndex(item->action));
			MenuNavigate(kMenuPageBotNameEdit);
		}
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageBotNameEdit) {
		if (digit == 0) {
			MenuNavigate(kMenuPageBotNames);
			BotNameDismissMenuStatus();
			EngClientCmd("play buttons/button11");
			return true;
		}
		const BotNameEditMenuItem* item = MenuRowAt(kBotNameEditMenuItems, 0, digit);
		if (!item) return true;
		if (item->action == BotNameEditMenuAction::ApplyClipboard) {
			EngClientCmd(BotNameApplyClipboard()
				? "play buttons/button14" : "play buttons/button10");
			return true;
		}
		if (item->action == BotNameEditMenuAction::ResetName) {
			BotNameResetEditedName();
			EngClientCmd("play buttons/button14");
			return true;
		}
		return true;
	}

	if (g_menuPage == kMenuPageParryFlash) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ParryFlashMenuItem* item = MenuRowAt(kParryFlashMenuItems, g_menuSub, digit);
		if (!item) return true;
		if (item->action == ParryFlashMenuAction::CycleSound) return MenuSelectChoice(digit);
		if (item->action == ParryFlashMenuAction::CycleFlashDuration) return MenuSelectChoice(digit);
		bool* value = ParryFlashMenuValue(item->action);
		if (!value) return true;
		*value = !*value;
		if (item->action == ParryFlashMenuAction::ToggleMaster && !g_optParry) {
			ScriptExtrasClearParry();
			ClientUxClearScreenFadeKind(3);
		}
		if (item->action == ParryFlashMenuAction::ToggleWhiteFlash && !g_optParryWhiteFlash)
			ClientUxClearScreenFadeKind(3);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageThrowLand) {
		if (digit == 0) {
			MenuNavigate(kMenuPageWorldHud, ThrowLandParentSubpage());
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ThrowLandMenuItem* item = MenuRowAt(kThrowLandMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ThrowLandMenuAction::ToggleEnabled:
			ThrowLandToggleEnabled();
			break;
		case ThrowLandMenuAction::CycleStyle:
		case ThrowLandMenuAction::CycleRefreshRate:
		case ThrowLandMenuAction::CycleShowMode:
			return MenuSelectChoice(digit);
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	return false;
}

bool ClientFeatureHubMenuAdjust(int dir) {
	const int digit = MenuChoiceDigit();
	if (!digit) return false;
	if (g_menuPage == kMenuPageSilentSi) {
		const auto* item = MenuRowAt(kSilentSiMenuItems, g_menuSub, digit);
		if (!item || item->action != SilentSiMenuAction::CycleSource) return false;
		SilentSiCycleSource();
		Log("menu: clientSilentSiSource=%d", g_silentSiSettings.source);
	} else if (g_menuPage == kMenuPageThrowLand) {
		const auto* item = MenuRowAt(kThrowLandMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case ThrowLandMenuAction::CycleStyle:
			ThrowLandCycleStyle(dir);
			break;
		case ThrowLandMenuAction::CycleRefreshRate:
			ThrowLandCycleRefreshHz(dir);
			break;
		case ThrowLandMenuAction::CycleShowMode:
			ThrowLandToggleShowMode();
			break;
		default: return false;
		}
	} else if (g_menuPage == kMenuPageParryFlash) {
		const auto* item = MenuRowAt(kParryFlashMenuItems, g_menuSub, digit);
		if (!item) return false;
		if (item->action == ParryFlashMenuAction::CycleSound) ParrySoundCycle(dir);
		else if (item->action == ParryFlashMenuAction::CycleFlashDuration)
			g_parryFlashDurationTenths = MenuCycleWrap(g_parryFlashDurationTenths, 1, 6, dir);
		else return false;
	} else return false;
	SaveSettings();
	return true;
}

void ClientFeatureHubMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	switch (g_menuPage) {
	case kMenuPageSilentSi: {
		swprintf_s(buf, 192, UiText(UiId::Text_41862396, L"无声特感补声设置  v%s"), SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		for (int i = MenuRowBegin(kSilentSiMenuItems, g_menuSub); i < MenuRowEnd(kSilentSiMenuItems, g_menuSub); ++i) {
			const int digit = MenuRowDigit(i);
			MenuRowStyle rowColor = ui.cText;
			switch (kSilentSiMenuItems[i].action) {
			case SilentSiMenuAction::Toggle:
				swprintf_s(buf, 192, UiText(UiId::Text_b08abdc8, L"[1] 大幅降低无声特感发生的概率 %s"), MenuOnOff(g_silentSiSettings.enabled));
				rowColor = MenuToggleStyle(g_silentSiSettings.enabled);
				break;
			case SilentSiMenuAction::ToggleProximity:
				swprintf_s(buf, 192, UiText(UiId::Text_6439f545, L"[2] 近距离再次补发提示音 %s"), MenuOnOff(g_silentSiSettings.proximity));
				rowColor = MenuToggleStyle(g_silentSiSettings.proximity);
				break;
			case SilentSiMenuAction::CycleSource:
				swprintf_s(buf, 192, UiText(UiId::Text_6592ddcd, L"[3] 补发音效来源 【%s】"), SilentSiSourceName());
				break;
			default:
				buf[0] = L'\0';
				rowColor = ui.cMuted;
				break;
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, kSilentSiMenuItems[i].action != SilentSiMenuAction::CycleSource ? rowColor
				: MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust), buf);
			y += lh;
			switch (kSilentSiMenuItems[i].action) {
			case SilentSiMenuAction::Toggle:
				y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_8f78b21a, L"    特感出生时以独立声道无条件补发一次提示音。"), MenuHintGap());
				y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_58535746, L"    开启后自动播放一次音效检查。"), MenuHintGap());
				break;
			case SilentSiMenuAction::ToggleProximity:
				y = SurfWrapDesign(y, ui.cHint,
					UiText(UiId::Text_c49176e4, L"    特感进入约 300 码范围时再补发一次，并带方向感；不需要此效果可单独关闭。"), MenuHintGap());
				break;
			case SilentSiMenuAction::CycleSource:
				y = SurfWrapDesign(y, ui.cHint, SilentSiSourceHint(), MenuHintGap());
				break;
			default:
				break;
			}
		}
		y = SurfWrapDesign(y, RGB(255, 220, 80),
			UiText(UiId::Text_2c23d766, L"    主功能关闭时，本页的其它设置不会产生任何影响。"), MenuHintGap());
		ui.Footer();
		break;
	}
	case kMenuPageBotNames: {
		swprintf_s(buf, 192, UiText(UiId::Text_69facb04, L"修改人机名字  v%s"), SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		y = SurfWrapDesign(y, ui.cHint,
			UiText(UiId::Text_9b00c02b, L"使用方法：进入角色页面从剪贴板应用，或直接使用页面内显示的控制台指令。"), MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
			UiText(UiId::Text_4a822f28, L"只覆盖生还者 BOT 的角色名称；真人占用同一角色时仍显示真人自己的玩家名。"), MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
			UiText(UiId::Text_ed20fcec, L"控制台总开关：skeeto_bot_names 1 或 0。关闭后由游戏或其它 Mod 提供名字。"), MenuHintGap());
		for (int i = MenuRowBegin(kBotNamesMenuItems, g_menuSub); i < MenuRowEnd(kBotNamesMenuItems, g_menuSub); ++i) {
			const int digit = MenuRowDigit(i);
			MenuRowStyle rowColor = ui.cText;
			switch (kBotNamesMenuItems[i].action) {
			case BotNamesMenuAction::Toggle:
				swprintf_s(buf, 192, UiText(UiId::Text_9c1650df, L"[1] 启用修改人机名字 %s"), MenuOnOff(g_optClientBotNames));
				rowColor = MenuToggleStyle(g_optClientBotNames);
				break;
			default: {
				const int role = BotNamesRoleIndex(kBotNamesMenuItems[i].action);
				swprintf_s(buf, 192, UiText(UiId::Text_6930b354, L"[%d] %s 【进入设置】"), digit, kBotNameDefs[role].role);
				break;
			}
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, rowColor, buf);
			y += lh;
		}
		y = SurfWrapDesign(y + 4, ui.cHint,
			UiText(UiId::Text_740206ff, L"名字最多 23 个字符，支持中文、英文和空格。未设置时跟随游戏或其它 Mod。"), MenuHintGap());
		ui.Footer();
		break;
	}
	case kMenuPageBotNameEdit: {
		const BotNameEditView edit = BotNameCurrentEdit();
		swprintf_s(buf, 192, UiText(UiId::Text_f386ef15, L"修改 %s 的人机名字  v%s"), edit.definition.role, SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const wchar_t* current = edit.name[0]
			? edit.name : UiText(UiId::Text_6f7a0baa, L"跟随原版或其它 Mod");
		swprintf_s(buf, 192, UiText(UiId::Text_974fb9b3, L"当前设置：%s"), current);
		y = SurfWrapDesign(y, ui.cText, buf, MenuHintGap());
		for (int i = 0; i < (int)_countof(kBotNameEditMenuItems); ++i) {
			switch (kBotNameEditMenuItems[i].action) {
			case BotNameEditMenuAction::ApplyClipboard:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_56aad20a, L"[1] 从剪贴板应用新名字"), _TRUNCATE);
				break;
			case BotNameEditMenuAction::ResetName:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_8845d13c, L"[2] 恢复该角色默认名字"), _TRUNCATE);
				break;
			default:
				continue;
			}
			MenuRenumberItem(buf, _countof(buf), i + 1);
			ui.Line(y, ui.cText, buf); y += MenuDesignLineH();
		}
		y = SurfWrapDesign(y + 6, RGB(180, 220, 255),
			UiText(UiId::Text_a2bf9333, L"方法一：从剪贴板应用"), MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
			UiText(UiId::Text_73e71ea5, L"    先复制写好的名字，再回到此页按 [1]。只在按键时读取一次剪贴板。"), MenuHintGap());
		y = SurfWrapDesign(y + 4, RGB(180, 220, 255),
			UiText(UiId::Text_3b8101ce, L"方法二：使用控制台指令"), MenuHintGap());
		swprintf_s(buf, 192, UiText(UiId::Text_9dde028a, L"    skeeto_bot_name_%hs \"新名字\""),
			edit.definition.setting);
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		swprintf_s(buf, 192, UiText(UiId::Text_459035be, L"    恢复原版：skeeto_bot_name_%hs reset"),
			edit.definition.setting);
		y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
			UiText(UiId::Text_d6446b86, L"支持中文、英文和空格，最多 23 个字符。控制台输入含空格时必须使用双引号。"), MenuHintGap());
		y = SurfWrapDesign(y + 4, RGB(255, 220, 80),
			UiText(UiId::Text_5f638137, L"原版队友血条会缓存名字：局内修改后需重新进入或加载一次地图才会更新；Skeeto HUD 会立即更新。"), MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
			UiText(UiId::Text_e9d93fbe, L"名字会保存到设置；关闭总开关仅停止替换，不会删除已保存名字。"), MenuHintGap());
		if (edit.status[0])
			y = SurfWrapDesign(y + 6, RGB(255, 220, 80), edit.status, MenuHintGap());
		ui.Footer();
		break;
	}
	case kMenuPageParryFlash: {
		const int pages = MenuRowPages(kParryFlashMenuItems);
		swprintf_s(buf, 192, UiText(UiId::ScriptParryTitle, L"弹反短闪 (%d/%d)  v%s"),
			g_menuSub + 1, pages, SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		y = SurfWrapDesign(y, ui.cHint, UiText(UiId::ScriptParryHint,
			L"    成功时短闪白屏（白光开关默认开，时长默认0.2秒，可关闭并在0.1到0.6秒间调节），并播放 sound\\skeeto\\parry\\ 中的一首音效。可固定选择，也可随机播放。支持松散文件和已挂载 VPK，格式为 WAV、MP3。自己开的本地服会把游戏速度降到一成，约 0.6 秒后恢复，大厅本地联机里的其他玩家也会一起变慢；进别人的服务器不改变游戏速度。总开关默认关闭。"), MenuHintGap());
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const ParryFlashMenuItem* item = MenuRowAt(kParryFlashMenuItems, g_menuSub, digit);
			if (!item) break;
			if (item->action == ParryFlashMenuAction::CycleSound) {
				wchar_t soundW[96]{};
				if (ParrySoundHasSelection())
					MultiByteToWideChar(CP_UTF8, 0, ParrySoundDisplayName(), -1, soundW, 96);
				swprintf_s(buf, 192, UiText(item->labelId, item->label),
					soundW[0] ? soundW : UiText(UiId::ScriptParrySoundRandom, L"随机"));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
				y += lh;
				continue;
			}
			if (item->action == ParryFlashMenuAction::CycleFlashDuration) {
				swprintf_s(buf, 192, UiText(item->labelId, item->label), g_parryFlashDurationTenths);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
				y += lh;
				continue;
			}
			bool* value = ParryFlashMenuValue(item->action);
			const bool enabled = value && *value;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, MenuToggleStyle(enabled), buf);
			y += lh;
		}
		if (ParrySoundListEmpty())
			y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::ScriptParrySoundEmpty,
				L"    sound\\skeeto\\parry\\ 里还没有 WAV 或 MP3。"), MenuHintGap());
		ui.Footer(); ui.PageNav(pages);
		break;
	}
	case kMenuPageThrowLand: {
		swprintf_s(buf, 192, UiText(UiId::ThrowLandTitle, L"投掷物轨迹与落点  v%s"), SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf); ui.Rule();
		int y = SurfWrapDesign(48, ui.cHint, UiText(UiId::Text_62a83e9f,
			L"    预览燃烧瓶/土制炸弹/胆汁的轨迹与落点；默认按住左键时显示"), MenuHintGap());
		y += MenuDesignLineH();
		const auto& style = kThrowLandStyles[g_throwLand.style];
		for (int i = MenuRowBegin(kThrowLandMenuItems, g_menuSub); i < MenuRowEnd(kThrowLandMenuItems, g_menuSub); ++i) {
			MenuRowStyle rowColor = ui.cText;
			switch (kThrowLandMenuItems[i].action) {
			case ThrowLandMenuAction::ToggleEnabled:
				swprintf_s(buf, 192, UiText(UiId::Text_e1b9d99e, L"[1] 投掷物落点预览 %s"), MenuOnOff(g_throwLand.enabled));
				rowColor = MenuToggleStyle(g_throwLand.enabled);
				break;
			case ThrowLandMenuAction::CycleStyle:
				swprintf_s(buf, 192, UiText(UiId::ThrowLandStyleRow, L"[2] 轨迹样式 【%s】"), UiText(style.name.id, style.name.chinese));
				break;
			case ThrowLandMenuAction::CycleRefreshRate: {
				wchar_t rate[64]{};
				if (g_throwLand.hz) swprintf_s(rate, _countof(rate), L"%d Hz", g_throwLand.hz);
				else wcsncpy_s(rate, _countof(rate), UiText(UiId::ThrowLandRefreshDefault, L"默认"), _TRUNCATE);
				swprintf_s(buf, _countof(buf), UiText(UiId::ThrowLandRefreshRow, L"[3] 预测刷新频率 【%s】"), rate);
				break;
			}
			case ThrowLandMenuAction::CycleShowMode:
				swprintf_s(buf, _countof(buf), UiText(UiId::ThrowLandShowModeRow, L"[4] 显示模式 【%s】"),
					g_throwLand.onAttack ? UiText(UiId::ThrowLandShowOnAttack, L"按住左键时显示")
					: UiText(UiId::ThrowLandShowWhileHeld, L"手持投掷物时显示"));
				break;
			default:
				buf[0] = L'\0'; rowColor = ui.cMuted;
				break;
			}
			MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
			ui.Line(y, kThrowLandMenuItems[i].action == ThrowLandMenuAction::ToggleEnabled ? rowColor
				: MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust), buf); y += MenuDesignLineH();
			if (kThrowLandMenuItems[i].action == ThrowLandMenuAction::CycleStyle)
				y = SurfWrapDesign(y, ui.cMuted, UiText(style.hint.id, style.hint.chinese), MenuHintGap());
			if (kThrowLandMenuItems[i].action == ThrowLandMenuAction::CycleRefreshRate)
				y = SurfWrapDesign(y, ui.cHint, UiText(UiId::ThrowLandRefreshHint,
					L"    默认：动态 20 Hz，稳定瞄准约 7 Hz。指定频率对两者均生效，受游戏帧率限制；调高更流畅，也增加碰撞计算开销。"), MenuHintGap());
		}
		ui.Footer();
		break;
	}
	}
}
