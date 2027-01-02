#include "menu/pages/skeeto_skeeto_script_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "clientux/system/skeeto_tongue_cut.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "clientux/system/skeeto_hold_to_fire.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/scan/skeeto_acid_outline.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "clientux/system/skeeto_screenfade_externs.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "settings/skeeto_listen_local_settings.h"
#include "clientux/music/skeeto_last_music.h"
#include "clientux/system/skeeto_screenfade.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "clientux/system/skeeto_script_extras_externs.h"
#include "clientux/system/skeeto_script_extras.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool SkeetoScriptHubMenuKey(int digit) {
	if (g_menuPage != kMenuPageSkeetoScript) return false;

if (digit == 0) {
	MenuNavigate(kMenuPageRoot);
	EngClientCmd("play buttons/button11");
	return true;
}
const SkeetoScriptMenuItem* item = SkeetoScriptMenuItemAt(g_menuSub, digit);
if (!item) return true;
if (item->action == SkeetoScriptMenuAction::OpenDissolve
	|| item->action == SkeetoScriptMenuAction::OpenAcidOutline
	|| item->action == SkeetoScriptMenuAction::OpenTongueCut) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenLastMusic) {
	MenuNavigate(item->targetPage);
	LastMusicBeginMenu();
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenTpsAim) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenCampaignCompletion) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14"); return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleLowHealthCue) {
	g_optClientLowHealthCue = !g_optClientLowHealthCue;
	if (!g_optClientLowHealthCue) {
		ClientUxClearScreenFadeKind(1);
		ClientUxResetHealthCueArms();
	}
	Log("menu: clientLowHealthCue=%d", g_optClientLowHealthCue ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleHealFade) {
	g_optClientHealFade = !g_optClientHealFade;
	if (!g_optClientHealFade)
		ClientUxClearScreenFadeKind(2);
	Log("menu: clientHealFade=%d", g_optClientHealFade ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleEmptyMagSound) {
	g_optClientEmptyMagSound = !g_optClientEmptyMagSound;
	Log("menu: clientEmptyMagSound=%d", g_optClientEmptyMagSound ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleLowAmmoSound) {
	g_optClientLowAmmoSound = !g_optClientLowAmmoSound;
	Log("menu: clientLowAmmoSound=%d", g_optClientLowAmmoSound ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleShellImpact) {
	g_optClientShellImpact = !g_optClientShellImpact;
	if (!g_optClientShellImpact) ClientUxClearDelayedSfxKind(1);
	Log("menu: clientShellImpact=%d", g_optClientShellImpact ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleClankReload) {
	g_optClientClankReload = !g_optClientClankReload;
	if (!g_optClientClankReload) ClientUxClearDelayedSfxKind(2);
	Log("menu: clientClankReload=%d", g_optClientClankReload ? 1 : 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenHoldSemi) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenShotgunReload) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenViewRoll) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenBackItems) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleIncapRoll) {
	g_optIncapRoll = !g_optIncapRoll;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleLadderStep) {
	g_optLadderStep = !g_optLadderStep;
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleJockeyLeap) {
	g_optJockeyLeap = !g_optJockeyLeap;
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleScorch) {
	g_optScorch = !g_optScorch;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::ToggleGunReverb) {
	AudioToggleGunReverb();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenParry) {
	ParrySoundRefreshList();
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenSupplyScan) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenAlarmCarGlow) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenClientPerf) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
if (item->action == SkeetoScriptMenuAction::OpenFpb) {
	MenuNavigate(item->targetPage);
	EngClientCmd("play buttons/button14");
	return true;
}
return true;
}

void SkeetoScriptHubMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSkeetoScript) return;
	wchar_t buf[192]{};
	const int subN = MenuPageSubCount(kMenuPageSkeetoScript);
	swprintf_s(buf, 192, UiText(UiId::ScriptPageTitle, L"Vscript功能客户端化 (%d/%d)  v%s"), g_menuSub + 1, subN,
	    SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	if (g_menuSub == 1) {
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(1, 1), MenuOnOff(DissAnyWanted()));
		MenuRenumberItem(buf, _countof(buf), 1);
		ui.Line(y, ui.cText, buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::DissolveHintClient,
		        L"    纯客户端效果，联机服务器内也会生效。可分别开关特感/Tank 与普感/Witch。"),
		    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(1, 2), MenuOnOff(g_optClientAcidOutline));
		MenuRenumberItem(buf, _countof(buf), 2);
		ui.Line(y, ui.cText, buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::AcidOutlineHint,
		        L"    纯客户端：按 insect_swarm 火焰节点估算地面范围（不改伤害）。与「酸液残留」倒计时独立。"),
		    MenuHintGap());
		if (ClientUxDissolveBackendFailed())
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::DissolveHintBackend,
			        L"    当前游戏版本没能打开客户端溶解接口。开关会保留，但不会生成效果。"),
			    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(1, 3), MenuOnOff(g_optClientTongueCutHud));
		MenuRenumberItem(buf, _countof(buf), 3);
		ui.Line(y, ui.cText, buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::TongueCutHint,
		        L"    Smoker 舌头锁定自己时提示时机：手持小刀/砍刀/消防斧/武士刀/撬棍提示「砍！」，其它武器提示「躲！」。"),
		    MenuHintGap());
		wcsncpy_s(buf, _countof(buf), SkeetoScriptMenuLabel(1, 4), _TRUNCATE);
		MenuRenumberItem(buf, _countof(buf), 4);
		ui.Line(y, ui.cText, buf);
		y += lh;
		wcsncpy_s(buf, _countof(buf), SkeetoScriptMenuLabel(1, 5), _TRUNCATE);
		MenuRenumberItem(buf, _countof(buf), 5);
		ui.Line(y, ui.cText, buf);
		y += lh;
		wcsncpy_s(buf, _countof(buf), SkeetoScriptMenuLabel(1, 6), _TRUNCATE);
		MenuRenumberItem(buf, _countof(buf), 6);
		ui.Line(y, ui.cText, buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::ProgressMenuDesc,
		        L"    按参考路线估算个人路程，25 / 50 / 75 / 90% 各提示一次，显示 5 秒。可单独关闭提示音。"),
		    MenuHintGap());
		wcsncpy_s(buf, _countof(buf), SkeetoScriptMenuLabel(1, 7), _TRUNCATE);
		MenuRenumberItem(buf, _countof(buf), 7);
		ui.Line(y, ui.cText, buf);
		y += lh;
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(1, 8), MenuOnOff(g_optIncapRoll));
		MenuRenumberItem(buf, _countof(buf), 8);
		ui.Line(y, MenuToggleStyle(g_optIncapRoll), buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::ScriptIncapRollHint, L"    修正玩家倒地时不正确的摄像机视角以符合实际情况。"),
		    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(1, 9), MenuOnOff(g_optLadderStep));
		MenuRenumberItem(buf, _countof(buf), 9);
		ui.Line(y, MenuToggleStyle(g_optLadderStep), buf);
		y += lh;
	} else if (g_menuSub > 1) {
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const SkeetoScriptMenuItem* item = SkeetoScriptMenuItemAt(g_menuSub, digit);
			if (!item) break;
			bool enabled = false;
			const wchar_t* hint = UiText(UiId::ScriptParryEntryHint, L"");
			if (item->action == SkeetoScriptMenuAction::ToggleJockeyLeap) {
				enabled = g_optJockeyLeap;
				hint = UiText(UiId::ScriptJockeyLeapHint, L"    Jockey 起跳时播放提示音。");
			} else if (item->action == SkeetoScriptMenuAction::ToggleScorch) {
				enabled = g_optScorch;
				hint = UiText(UiId::ScorchDecalsHint, L"    开启后被燃烧瓶灼烧后的地面会显示烧焦的痕迹。");
			} else if (item->action == SkeetoScriptMenuAction::ToggleGunReverb) {
				enabled = g_optGunReverb;
				hint = UiText(UiId::ScriptGunReverbHint,
				    L"    按所在空间播放枪声混响。音效为 sound\\skeeto\\reverb\\room1.wav 到 room4.wav，支持松散文件和已挂载 VPK。与「关闭空间混响」互斥。");
			} else if (item->action == SkeetoScriptMenuAction::OpenParry) {
				hint = UiText(UiId::ScriptParryEntryHint,
				    L"    弹反、打碎石头或指定击杀成功时短闪白屏（白光可关闭并调节时长）并播放提示音。音效放在 sound\\skeeto\\parry\\。自己开的本地服还会短暂停慢游戏速度。");
			} else if (item->action == SkeetoScriptMenuAction::OpenSupplyScan) {
				hint = UiText(UiId::SupplyScanEntryHint,
				    L"    按下绑定按键后，半径内的可拾取物资立刻按种类穿墙描边，持续到设定的时间。扫描波只是向外扩开的提示，不决定哪些物资会亮。控制台绑定：bind <按键> skeeto_supply_scan。");
			} else if (item->action == SkeetoScriptMenuAction::OpenAlarmCarGlow) {
				hint = UiText(UiId::AlarmCarGlowEntryHint, L"    只提示仍可触发的警报车；不改触发距离。默认关。");
			} else if (item->action == SkeetoScriptMenuAction::OpenClientPerf) {
				hint = UiText(UiId::ClientPerfEntryHint,
				    L"    按组写入 ConVar；关闭还原本组。不含加载提速已管的 mod_load_*。收益因机而异，默认关。");
			} else if (item->action == SkeetoScriptMenuAction::OpenFpb) {
				hint = UiText(UiId::FpbEntryHint,
				    L"    第一人称显示本机身体；可藏头/手臂并调节位置。仅本机渲染，默认关。");
			}
			const bool opens = item->action == SkeetoScriptMenuAction::OpenParry ||
			                   item->action == SkeetoScriptMenuAction::OpenSupplyScan ||
			                   item->action == SkeetoScriptMenuAction::OpenAlarmCarGlow ||
			                   item->action == SkeetoScriptMenuAction::OpenClientPerf ||
			                   item->action == SkeetoScriptMenuAction::OpenFpb;
			if (opens)
				wcsncpy_s(buf, _countof(buf), UiText(item->labelId, item->label), _TRUNCATE);
			else
				swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, opens ? ui.cText : MenuToggleStyle(enabled), buf);
			y += lh;
			y = SurfWrapDesign(y, ui.cHint, hint, MenuHintGap());
		}
	} else {
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_96e9439f,
		        L"此页将一些依赖nut脚本（Vscript）的功能转化为服务器内可用的客户端功能（Skeetoscript），改善视听与操作体验。"),
		    MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_2171be0a, L"因为无法照搬原有逻辑，skt从结果反推客户端实现，效果上可能无法完全还原。"),
		    MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_4517a787, L"此页选项在联机服务器内也会生效。"),
		    MenuHintGap());
		y += 4;
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 1), MenuOnOff(g_optClientLowHealthCue));
		MenuRenumberItem(buf, _countof(buf), 1);
		ui.Line(y, MenuToggleStyle(g_optClientLowHealthCue), buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_88e5060f,
		        L"    站立时血量首次降到 39% 闪一次；倒地后余量 ≤72 也会闪（仅倒地，回血后可再触发）"),
		    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 2), MenuOnOff(g_optClientHealFade));
		MenuRenumberItem(buf, _countof(buf), 2);
		ui.Line(y, MenuToggleStyle(g_optClientHealFade), buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_1039ff3e, L"    吃止痛药 / 打肾上腺素时闪一次绿屏"),
		    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 3), MenuOnOff(g_optClientEmptyMagSound));
		MenuRenumberItem(buf, _countof(buf), 3);
		ui.Line(y, MenuToggleStyle(g_optClientEmptyMagSound), buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_74c4147f, L"    弹匣打空或空仓扣扳机时播放 dryfire 音效（需 sound/emsc/* 素材）"),
		    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 4), MenuOnOff(g_optClientLowAmmoSound));
		MenuRenumberItem(buf, _countof(buf), 4);
		ui.Line(y, MenuToggleStyle(g_optClientLowAmmoSound), buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_ee6756d8,
		        L"    主武器弹匣余量低于 20% 时，每次射击播放机械点击声（需 sound/lasc/click 素材）"),
		    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 5), MenuOnOff(g_optClientShellImpact));
		MenuRenumberItem(buf, _countof(buf), 5);
		ui.Line(y, MenuToggleStyle(g_optClientShellImpact), buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_46a57202,
		        L"    射击后延迟播放弹壳落地声（需 sound/sis/* 素材；对应工坊 Shell Impact Sounds）"),
		    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 6), MenuOnOff(g_optClientClankReload));
		MenuRenumberItem(buf, _countof(buf), 6);
		ui.Line(y, MenuToggleStyle(g_optClientClankReload), buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_cdf4601a,
		        L"    换弹时按武器类型延迟播放弹匣落地声（需 weapons/spent_mags/* 素材；对应工坊 Clank!）"),
		    MenuHintGap());
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 7), MenuOnOff(g_holdToFire.enabled));
		MenuRenumberItem(buf, _countof(buf), 7);
		ui.Line(y, ui.cText, buf);
		y += lh;
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 8), MenuOnOff(g_holdToFire.ReloadEnabled()));
		MenuRenumberItem(buf, _countof(buf), 8);
		ui.Line(y, ui.cText, buf);
		y += lh;
		if (g_holdToFire.enabled) {
			// Live stage for this row, read in game without a log.
			swprintf_s(buf, 192, UiText(UiId::TextHoldSemiStatus, L"    当前状态：%s"), HoldSemiStatusText());
			y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
		}
		swprintf_s(buf, 192, SkeetoScriptMenuLabel(0, 9), MenuOnOff(g_optLocalViewRoll));
		MenuRenumberItem(buf, _countof(buf), 9);
		ui.Line(y, ui.cText, buf);
		y += lh;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_9d21937e,
		        L"    左右移动时视角轻微倾斜（sv_rollangle / sv_rollspeed；对应工坊 Black Mesa View Tilt）"),
		    MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::Text_04349a9b, L"    客户端视觉效果；本地服和联机服务器均可用，换图后会自动重设"),
		    MenuHintGap());
		y = SurfWrapDesign(y, ui.cHint, UiText(UiId::DissolvePageNext, L"    下一页：感染者尸体粒子消散。"),
		    MenuHintGap());
	}
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	if (!g_menuLayoutDry && subN > 1) {
		const wchar_t* tip = g_menuSub == 0
		                         ? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
		                         : (g_menuSub + 1 < subN ? UiText(UiId::ScriptPageBoth, L"← 上一页 / → 下一页")
		                                                 : UiText(UiId::Text_465c2dbc, L"← 上一页（←键）"));
		const unsigned long useFont = MenuOutlineTipFont();
		const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
		const int tipX = MenuSx(14);
		const int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
		int drawX = tipX;
		const int tipW = SurfTextWFont(useFont, tip);
		if (drawX + tipW > tipMaxR) drawX = tipMaxR - tipW;
		if (drawX < tipX) drawX = tipX;
		SurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
	}
	ui.Footer();
}
