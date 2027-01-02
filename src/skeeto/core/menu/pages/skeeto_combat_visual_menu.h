#pragma once
#include "menu/shell/skeeto_menu_page.h"
#include "shared/ui_ids/combat.generated.h"

enum class CombatVisualMenuAction : unsigned char {
	OpenCampaignOutline,
	ToggleNoCorpseSi,
	ToggleNoCorpseCi,
	OpenSurvivorGlow,
	OpenSpotlight,
	OpenForceCvar,
	ToggleFirstPersonTracers,
	OpenSafeMusic,
	ToggleNativeWorldNames,
	ToggleLaserOutline,
	OpenInteractScan,
	OpenGunFeel,
	OpenFreeCam,
	ToggleSteady,
	OpenExplosionFlash,
};
struct CombatVisualMenuItem {
	UiToken labelId;
	const wchar_t* labelFallback;
	UiToken hintId;
	const wchar_t* hintFallback;
	UiToken warningId;
	const wchar_t* warningFallback;
	CombatVisualMenuAction action;
	int targetPage;
};
inline constexpr CombatVisualMenuItem kCombatVisualMenuItems[] = {
	{UiId::CampaignOutlineEntry, L"[1] 战役危险描边 【进入设置】", UiToken{}, L"", UiToken{}, L"", CombatVisualMenuAction::OpenCampaignOutline, kMenuPageCampaignOutline},
	{UiId::Text_2e52ac0c, L"[2] 关闭特感布偶/尸体 %s", UiId::Text_64defcc3, L"    特感/Tank 死亡后不产生任何渐隐的布偶效果，杀怪体验更清爽。Skeeto 的此功能不依赖 -lv 启动项。", UiToken{}, L"", CombatVisualMenuAction::ToggleNoCorpseSi, -1},
	{UiId::Text_cf0f9d87, L"[3] 关闭普感布偶/尸体 %s", UiId::Text_66afe91b, L"    清理普感和 Witch 死后的布偶，与普感粒子消散互斥。不依赖 -lv。", UiToken{}, L"", CombatVisualMenuAction::ToggleNoCorpseCi, -1},
	{UiId::Text_bc8f7842, L"[4] 描边颜色与渲染 【进入设置】", UiId::Text_0c2d6649, L"    分别设置八名角色的原版队友描边颜色，并可启用常驻显示", UiToken{}, L"", CombatVisualMenuAction::OpenSurvivorGlow, kMenuPageSurvivorGlow},
	{UiId::Text_12c753c0, L"[5] 聚光灯夜视 【进入设置】 %s", UiId::Text_c6035f8f, L"    在玩家周围生成柔和动态光源，照亮附近黑暗区域", UiId::Text_a495bd8e, L"    现版本采用全向动态光源实现，动态光源的性能不好，只建议高配电脑使用此选项。", CombatVisualMenuAction::OpenSpotlight, kMenuPageSpotlightVision},
	{UiId::Text_5e4f927c, L"[6] 强制 Cvar 修改 【进入设置】", UiId::Text_cbc7ff8c, L"    仅在子菜单中启用的项目写入对应客户端 Cvar；默认全部关闭。", UiToken{}, L"", CombatVisualMenuAction::OpenForceCvar, kMenuPageForceCvar},
	{UiId::Text_a48a3e64, L"[7] 关闭枪械曳光弹 %s", UiId::Text_ce0ce477, L"    开启此项才关闭原版默认显示的第一人称枪械曳光；关闭选项时恢复原值。", UiToken{}, L"", CombatVisualMenuAction::ToggleFirstPersonTracers, -1},
	{UiId::SafeMusicEntry, L"[8] 安全屋结算音乐 【进入设置】", UiToken{}, L"", UiToken{}, L"", CombatVisualMenuAction::OpenSafeMusic, kMenuPageSafeMusic},
	{UiId::NativeWorldNamesRow, L"[9] 原版人物ID常驻 %s", UiId::NativeWorldNamesHint, L"    保留原版样式，忽略遮挡、距离和准星范围；最多 8 名幸存者，写实不可用。自绘人物ID生效时优先显示自绘版本。", UiToken{}, L"", CombatVisualMenuAction::ToggleNativeWorldNames, -1},
	{UiId::LaserSightOutline, L"[1] 激光红点常驻描边 %s", UiId::LaserSightOutlineHint, L"    只描边原版模型的地上激光红点，隔墙可见。已拾取或装上武器的不描。只有存活的本地生还者能看到。默认关闭。可绑定 skeeto_laser_outline。", UiToken{}, L"", CombatVisualMenuAction::ToggleLaserOutline, -1},
	{UiId::InteractScanEntry, L"[2] 可交互物品扫描 【进入设置】", UiId::InteractScanEntryHint, L"    按下绑定键后，短暂描边周围可交互的按钮、门、脚本机关、医疗柜、终点装置、机枪和关卡搬运物。默认关闭。绑定 skeeto_interact_scan。音效与特效跟物资扫描开关一致。", UiToken{}, L"", CombatVisualMenuAction::OpenInteractScan, kMenuPageInteractScan},
	{UiId::ScriptGunFeelEntry, L"[3] 枪声听感增强，即Gunshot Feel 【进入设置】", UiId::ScriptGunFeelEntryHint, L"    保留原版开火声，再叠一层明显变调的额外枪声。冲击更高，低频更沉，短尾会再跟一声，亮瞬态更尖。与「优化听声辨位」互斥。", UiToken{}, L"", CombatVisualMenuAction::OpenGunFeel, kMenuPageGunFeel},
	{UiId::FreeCamEntry, L"[4] 自由镜头，即Free Camera 【进入设置】", UiId::FreeCamHint, L"    镜头与身体脱钩：WASD 飞行，Space 上升，Ctrl/Shift 下降，鼠标转向。实验性纯客户端视角，默认关。键盘/鼠标里绑定 skeeto_freecam。", UiToken{}, L"", CombatVisualMenuAction::OpenFreeCam, kMenuPageFreeCam},
	{UiId::SceneSteady, L"[5] 彻底关闭屏幕抖动 %s", UiId::SceneSteadyHint, L"    抑制开火、受击、爆炸和地图震动，关闭走路时的视角起伏。只影响画面，弹道和散布不变。", UiToken{}, L"", CombatVisualMenuAction::ToggleSteady, -1},
	{UiId::ExplosionFlashEntry, L"[6] 爆炸闪光强度 【进入设置】", UiId::ExplosionFlashHint, L"    分别调节六种爆炸的闪光，保留烟雾、碎片和土制炸弹指示灯。", UiToken{}, L"", CombatVisualMenuAction::OpenExplosionFlash, kMenuPageExplosionFlash},
};

inline constexpr int CombatVisualMenuItemCount() {
	return static_cast<int>(sizeof(kCombatVisualMenuItems) / sizeof(kCombatVisualMenuItems[0]));
}
inline constexpr int CombatVisualMenuPageCount() {
	return MenuPageCountForItems(CombatVisualMenuItemCount());
}
inline const CombatVisualMenuItem* CombatVisualMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kCombatVisualMenuItems, subpage, digit);
}
static_assert(CombatVisualMenuItemCount() == 15
	&& CombatVisualMenuPageCount() == 2, "combat visual menu order/targets need review");

bool CombatVisualMenuKey(int digit);

enum class FreeCamMenuAction : unsigned char {
	Toggle, HideVm, Speed, Flip,
};
struct FreeCamMenuItem { UiToken id; const wchar_t* text; FreeCamMenuAction action; };
inline constexpr FreeCamMenuItem kFreeCamMenuItems[] = {
	{UiId::FreeCamToggle, L"[1] 自由镜头 %s", FreeCamMenuAction::Toggle},
	{UiId::FreeCamHideVm, L"[2] 隐藏第一人称武器 %s", FreeCamMenuAction::HideVm},
	{UiId::FreeCamSpeed, L"[3] 飞行速度 【%d】  - / + 调节", FreeCamMenuAction::Speed},
	{UiId::FreeCamFlip, L"[4] 立即切换自由镜头", FreeCamMenuAction::Flip},
};

struct ExplosionFlashMenuItem { UiToken id; const wchar_t* text; int source; };
inline constexpr ExplosionFlashMenuItem kExplosionFlashMenuItems[] = {
    {UiId::ExplosionFlashLauncher, L"[1] 榴弹发射器 【%d%%】", 0},
    {UiId::ExplosionFlashPipe, L"[2] 土制炸弹 【%d%%】", 1},
    {UiId::ExplosionFlashPropane, L"[3] 丙烷罐 【%d%%】", 2},
    {UiId::ExplosionFlashOxygen, L"[4] 氧气瓶 【%d%%】", 3},
    {UiId::ExplosionFlashBarrel, L"[5] 爆炸油桶 【%d%%】", 4},
    {UiId::ExplosionFlashGas, L"[6] 汽油桶 【%d%%】", 5},
};
bool ExplosionFlashKey(int digit);
bool ExplosionFlashAdjust(int direction);

struct MenuPagePaint;
void ExplosionFlashPaint(MenuPagePaint& ui);
void CombatVisualMenuPaint(MenuPagePaint& ui);
void FreeCamMenuPaint(MenuPagePaint& ui);

bool FreeCamMenuKey(int digit);
bool FreeCamMenuAdjust(int direction);
