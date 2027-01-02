#pragma once
#include "menu/shell/skeeto_menu_page.h"
#include "shared/ui_ids/client.generated.h"

struct MenuPagePaint;

enum class ClientConvenienceMenuAction : unsigned char {
	ToggleIdlePersonRestore,
	OpenBotNames,
	ToggleIdleFlashlight,
	ToggleIdleViewRestore,
	ToggleIdleWeaponRestore,
	ToggleAutoClearDatacache,
	ClearDatacacheNow,
	OpenCfgOverride,
	OpenSilentSi,
	OpenWModelScale,
};
struct ClientConvenienceMenuItem {
	ClientConvenienceMenuAction action;
	UiToken labelId;
	const wchar_t* label;
};
static constexpr ClientConvenienceMenuItem kClientConvenienceMenuItems[] = {
	{ClientConvenienceMenuAction::OpenBotNames, UiId::Text_d9904fa8, L"[1] 修改人机名字 【进入设置】"},
	{ClientConvenienceMenuAction::ToggleIdleFlashlight, UiId::Text_50c7d3b1, L"[2] 闲置后恢复手电开关状态 %s"},
	{ClientConvenienceMenuAction::ToggleIdleViewRestore, UiId::Text_21c5a885, L"[3] 闲置接管后恢复视角 %s"},
	{ClientConvenienceMenuAction::ToggleIdleWeaponRestore, UiId::Text_05ec9bec, L"[4] 闲置接管后恢复武器槽 %s"},
	{ClientConvenienceMenuAction::ToggleAutoClearDatacache, UiId::Text_e6066de5, L"[5] 自动清理 datacache %s"},
	{ClientConvenienceMenuAction::ClearDatacacheNow, UiId::MemoryClearNow, L"[6] 手动清理 datacache"},
	{ClientConvenienceMenuAction::OpenCfgOverride, UiId::Text_49462b02, L"[7] Config Override 过关之后自动执行CFG文件 【进入设置】 %s"},
	{ClientConvenienceMenuAction::OpenSilentSi, UiId::Text_9506889d, L"[8] 大幅降低无声特感发生的概率 【进入设置】 %s"},
	{ClientConvenienceMenuAction::ToggleIdlePersonRestore, UiId::IdlePersonRestoreName, L"[9] 闲置接管后恢复人称 %s"},
	{ClientConvenienceMenuAction::OpenWModelScale, UiId::WModelScaleEntry, L"[1] W模缩放 【进入设置】"},
};
static const ClientConvenienceMenuItem* ClientConvenienceMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kClientConvenienceMenuItems, subpage, digit);
}

enum class ForceCvarMenuAction : unsigned char {
	ToggleNoGroundCorpses,
	ToggleDirectorHud,
	ToggleFog,
	ToggleFarZ,
	ToggleFlashlight,
	ResetFlashlightBrightness,
	ToggleNoModelDecals,
	OpenColorCorrection,
	ToggleWeather,
	ToggleFullbright,
};
struct ForceCvarMenuItem {
	ForceCvarMenuAction action;
	UiToken labelId;
	const wchar_t* label;
	UiToken hintId;
	const wchar_t* hint;
};
static constexpr ForceCvarMenuItem kForceCvarMenuItems[] = {
	{ForceCvarMenuAction::ToggleDirectorHud, UiId::Text_5cd1df2e, L"[1] 开启原版导演 HUD %s", UiId::Text_8593a627, L"    游戏自带的导演压力显示；与自定义导演 HUD 相互独立。"},
	{ForceCvarMenuAction::ToggleFog, UiId::Text_af837010, L"[2] 强制去除地图迷雾 %s", UiId::Text_acccc3f4, L"    强制关闭地图迷雾；过关不重置，且不会使水面贴图消失。"},
	{ForceCvarMenuAction::ToggleFarZ, UiId::Text_00e614ec, L"[3] 强制拉满渲染距离 %s", UiId::Text_d7fd2bcf, L"    强制拉满可视距离。"},
	{ForceCvarMenuAction::ToggleFlashlight, UiId::Text_2c2cf271, L"[4] 强制静态放大手电筒、关闭枪火与后座 %s", UiId::Text_cfc13436, L"    同时写入阴影渲染距离上限，缓解部分场景阴影范围异常。"},
	{ForceCvarMenuAction::ResetFlashlightBrightness, UiId::Text_c81711cd, L"[5] 手电筒亮度调节 【%.2f】", UiId::Text_3c12a683, L"    随上方功能生效；按 - / + 调节，按 [5] 恢复 0.25。"},
	{ForceCvarMenuAction::ToggleNoModelDecals, UiId::Text_2122c59c, L"[6] 禁止生成贴花 %s", UiId::Text_c57ab6e4, L"    防止顶点上限弹窗闪退。"},
	{ForceCvarMenuAction::OpenColorCorrection, UiId::Text_7d38ffd0, L"[7] 强制移除地图狗屎滤镜 【进入设置】", UiId::Text_6935c8f1, L"    进入子菜单分别管理地图偏色滤镜和地图实体色彩校正。"},
	{ForceCvarMenuAction::ToggleWeather, UiId::Text_eeed8351, L"[8] 强制关闭天气系统 %s", UiId::Text_44a5b7d7, L"    关闭地图雨雪粒子；关闭选项后恢复启用前的值。"},
	{ForceCvarMenuAction::ToggleFullbright, UiId::Text_d6b53c68, L"[9] 强制地图全亮 %s", UiId::Text_594951d9, L"    强制使用全亮渲染；部分服务器或地图可能限制该效果。"},
	{ForceCvarMenuAction::ToggleNoGroundCorpses, UiId::NoGroundCorpses, L"[1] 禁止产生地面尸体 %s", UiId::NoGroundCorpsesHint, L"    写入 cl_ragdoll_maxcount 0，不关闭布偶生成；尸体保留时间由引擎处理。关闭恢复原值。"},
};
static const ForceCvarMenuItem* ForceCvarMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kForceCvarMenuItems, subpage, digit);
}

enum class WModelScaleMenuAction : unsigned char {
	ToggleEnabled,
	Si,
	Common,
};
struct WModelScaleMenuItem {
	WModelScaleMenuAction action;
	UiToken labelId;
	const wchar_t* label;
};
static constexpr WModelScaleMenuItem kWModelScaleMenuItems[] = {
	{WModelScaleMenuAction::ToggleEnabled, UiId::WModelScaleToggle, L"[1] W模缩放 %s"},
	{WModelScaleMenuAction::Si, UiId::WModelScaleSi, L"[2] 特感缩放 %.2f  -/+ 调节"},
	{WModelScaleMenuAction::Common, UiId::WModelScaleCommon, L"[3] 普感缩放 %.2f  -/+ 调节"},
};
static const WModelScaleMenuItem* WModelScaleMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kWModelScaleMenuItems, subpage, digit);
}
bool ClientConvenienceMenuKey(int digit);

void ClientConvenienceMenuPaint(MenuPagePaint& ui);

bool ForceCvarMenuKey(int digit);
bool ForceCvarMenuAdjust(int direction);
bool WModelScaleMenuKey(int digit);
bool WModelScaleMenuAdjust(int direction);

void ForceCvarMenuPaint(MenuPagePaint& ui);

void WModelScaleMenuPaint(MenuPagePaint& ui);
