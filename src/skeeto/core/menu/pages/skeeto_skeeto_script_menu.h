#pragma once
#include "menu/shell/skeeto_menu_page.h"
#include "shared/ui_ids/script.generated.h"

enum class SkeetoScriptMenuAction : unsigned char {
	ToggleLowHealthCue,
	ToggleHealFade,
	ToggleEmptyMagSound,
	ToggleLowAmmoSound,
	ToggleShellImpact,
	ToggleClankReload,
	OpenHoldSemi,
	OpenShotgunReload,
	OpenViewRoll,
	OpenDissolve,
	OpenAcidOutline,
	OpenTongueCut,
	OpenLastMusic,
	OpenTpsAim,
	OpenCampaignCompletion,
	OpenBackItems,
	ToggleIncapRoll,
	ToggleLadderStep,
	ToggleJockeyLeap,
	ToggleScorch,
	ToggleGunReverb,
	OpenParry,
	OpenSupplyScan,
	OpenAlarmCarGlow,
	OpenClientPerf,
	OpenFpb,
};
struct SkeetoScriptMenuItem {
	UiToken labelId;
	const wchar_t* label;
	SkeetoScriptMenuAction action;
	int targetPage;
};
// English labels use the mod name after ，即. Keep the row number, settings marker and format arguments.
static constexpr SkeetoScriptMenuItem kSkeetoScriptMenuItems[] = {
	{UiId::Text_cff3a6c6, L"[1] 低血量红屏提示，即Low Health Visual Cue %s", SkeetoScriptMenuAction::ToggleLowHealthCue, -1},
	{UiId::Text_7f0aa63f, L"[2] 吃药绿屏提示，即Healing Green Fade Effect %s", SkeetoScriptMenuAction::ToggleHealFade, -1},
	{UiId::Text_e900b7d0, L"[3] 空仓射击提示音，即Empty Magazine Sound Cue %s", SkeetoScriptMenuAction::ToggleEmptyMagSound, -1},
	{UiId::Text_cc74dbf1, L"[4] 低弹药射击提示音，即Low Ammo Sound Cue %s", SkeetoScriptMenuAction::ToggleLowAmmoSound, -1},
	{UiId::Text_a6c06d8b, L"[5] 弹壳落地音效，即Shell Impact Sounds %s", SkeetoScriptMenuAction::ToggleShellImpact, -1},
	{UiId::Text_d5a4a145, L"[6] 换弹弹匣落地音，即Clank! %s", SkeetoScriptMenuAction::ToggleClankReload, -1},
	{UiId::TextHoldSemiFire, L"[7] 半自动武器按住连发，即Automatic Guns 【进入设置】 %s", SkeetoScriptMenuAction::OpenHoldSemi, kMenuPageHoldSemiSetup},
	{UiId::TextShotgunReload, L"[8] 霰弹枪自动换弹，即Shotgun Auto Reload 【进入设置】 %s", SkeetoScriptMenuAction::OpenShotgunReload, kMenuPageShotgunReload},
	{UiId::Text_efbf530a, L"[9] 视角倾斜，即Black Mesa View Tilt 【进入设置】 %s", SkeetoScriptMenuAction::OpenViewRoll, kMenuPageViewRollSetup},
	{UiId::DissolveEntry, L"[1] 感染者尸体粒子消散，即Dissolve Infected 【进入设置】 %s", SkeetoScriptMenuAction::OpenDissolve, kMenuPageDissolveSetup},
	{UiId::AcidOutlineEntry, L"[2] 口水酸液范围估算轮廓，即Spitter Acid Range Outline 【进入设置】 %s", SkeetoScriptMenuAction::OpenAcidOutline, kMenuPageAcidOutlineSetup},
	{UiId::TongueCutEntry, L"[3] 砍舌提示 HUD，即Tongue Cut Trainer 【进入设置】 %s", SkeetoScriptMenuAction::OpenTongueCut, kMenuPageTongueCutHud},
	{UiId::LastMusicEntry, L"[4] 检测到场上只剩一人自动播放雨爱 【进入设置】", SkeetoScriptMenuAction::OpenLastMusic, kMenuPageLastMusic},
	{UiId::TpsAimEntry, L"[5] 第三人称弹道修正，即Third Person Aim Fix 【进入设置】", SkeetoScriptMenuAction::OpenTpsAim, kMenuPageTpsAim},
	{UiId::ProgressMenuName, L"[6] 战役完成度显示，即Campaign Completion Display 【进入设置】", SkeetoScriptMenuAction::OpenCampaignCompletion, kMenuPageRouteProgressHud},
	{UiId::HideBackItems, L"[7] 隐藏角色挂载模型，即Hide items on the back 【进入设置】", SkeetoScriptMenuAction::OpenBackItems, kMenuPageBackItems},
	{UiId::ScriptIncapRoll, L"[8] 倒地视角倾斜，即Accurate View Roll on Incap %s", SkeetoScriptMenuAction::ToggleIncapRoll, -1},
	{UiId::ScriptLadderStep, L"[9] 第一人称爬梯脚步，即First Person Ladder Steps %s", SkeetoScriptMenuAction::ToggleLadderStep, -1},
	{UiId::ScriptJockeyLeap, L"[1] Jockey 起跳提示音，即Jockey Leap Audio Cue %s", SkeetoScriptMenuAction::ToggleJockeyLeap, -1},
	{UiId::ScorchDecals, L"[2] 燃烧瓶地面焦痕，即Molotov Scorch Marks %s", SkeetoScriptMenuAction::ToggleScorch, -1},
	{UiId::ScriptGunReverb, L"[3] 枪声房间混响，即Dynamic Gun Reverb %s", SkeetoScriptMenuAction::ToggleGunReverb, -1},
	{UiId::ScriptParryEntry, L"[4] 弹反短闪，即PARRY 【进入设置】", SkeetoScriptMenuAction::OpenParry, kMenuPageParryFlash},
	{UiId::SupplyScanEntry, L"[5] 物资扫描，即Survivor Sense 【进入设置】", SkeetoScriptMenuAction::OpenSupplyScan, kMenuPageSupplyScan},
	{UiId::AlarmCarGlowEntry, L"[6] 警报车武装描边，即Alarm Car Glow 【进入设置】", SkeetoScriptMenuAction::OpenAlarmCarGlow, kMenuPageAlarmCarGlow},
	{UiId::ClientPerfEntry, L"[7] 客户端性能预设，即Client Perf Presets 【进入设置】", SkeetoScriptMenuAction::OpenClientPerf, kMenuPageClientPerf},
	{UiId::FpbEntry, L"[8] 更好的第一人称身体，即Lux's Survivor Legs script(Advanced) 【进入设置】", SkeetoScriptMenuAction::OpenFpb, kMenuPageFpb},
};
static constexpr int SkeetoScriptMenuItemCount() {
	return static_cast<int>(sizeof(kSkeetoScriptMenuItems) / sizeof(kSkeetoScriptMenuItems[0]));
}
static constexpr int SkeetoScriptMenuPageCount() {
	return (SkeetoScriptMenuItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}
static constexpr bool SkeetoScriptMenuItemsValid() {
	for (int i = 0; i < SkeetoScriptMenuItemCount(); ++i) {
		const SkeetoScriptMenuItem& item = kSkeetoScriptMenuItems[i];
		const bool opensPage = item.action == SkeetoScriptMenuAction::OpenHoldSemi
			|| item.action == SkeetoScriptMenuAction::OpenShotgunReload
			|| item.action == SkeetoScriptMenuAction::OpenViewRoll
			|| item.action == SkeetoScriptMenuAction::OpenDissolve
			|| item.action == SkeetoScriptMenuAction::OpenAcidOutline
			|| item.action == SkeetoScriptMenuAction::OpenTongueCut
			|| item.action == SkeetoScriptMenuAction::OpenLastMusic
			|| item.action == SkeetoScriptMenuAction::OpenTpsAim
			|| item.action == SkeetoScriptMenuAction::OpenCampaignCompletion
			|| item.action == SkeetoScriptMenuAction::OpenBackItems
			|| item.action == SkeetoScriptMenuAction::OpenParry
			|| item.action == SkeetoScriptMenuAction::OpenSupplyScan
			|| item.action == SkeetoScriptMenuAction::OpenAlarmCarGlow
			|| item.action == SkeetoScriptMenuAction::OpenClientPerf
			|| item.action == SkeetoScriptMenuAction::OpenFpb;
		if (opensPage != (item.targetPage >= 0)) return false;
	}
	return SkeetoScriptMenuItemCount() == 26 && SkeetoScriptMenuPageCount() == 3;
}
static_assert(SkeetoScriptMenuItemsValid(), "SkeetoScript menu order, targets, or pagination need review");
static const SkeetoScriptMenuItem* SkeetoScriptMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kSkeetoScriptMenuItems, subpage, digit);
}
static const wchar_t* SkeetoScriptMenuLabel(int subpage, int digit) {
	const SkeetoScriptMenuItem* item = SkeetoScriptMenuItemAt(subpage, digit);
	return item ? UiText(item->labelId, item->label) : L"";
}

bool SkeetoScriptHubMenuKey(int digit);

struct MenuPagePaint;
void SkeetoScriptHubMenuPaint(MenuPagePaint& ui);
