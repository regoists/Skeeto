#pragma once
#include "menu/shell/skeeto_menu_pages.h"
#include "hud/world/skeeto_si_head_mark.h"
#include "shared/ui_ids/client.generated.h"
#include "shared/ui_ids/common.generated.h"

enum class WorldHudMenuAction : unsigned char {
	ToggleHideAll,
	TogglePerspective,
	OpenPage,
	ToggleTeamHud,
	ToggleWitchKill,
	ToggleTankKill,
	ToggleRescue,
	ToggleMeleeSkeet,
	ToggleLevel,
	ToggleSkeet,
	ToggleTongueCut,
	ToggleMeleeCrown,
	ToggleCrown,
	ToggleActionProgress,
	ToggleBileMark,
	ToggleTankSlayer,
	ToggleWitchStartle,
	ToggleBlackWhite,
	ToggleFriendlyFire,
	ToggleFriendlyFireDamage,
	ToggleTankRockPath,
	ToggleRockSkeet,
	ToggleCorpseMark,
	ToggleDownedMark,
};
struct WorldHudMenuItem {
	UiToken nameId;
	const wchar_t* name;
	UiToken descId;
	const wchar_t* desc;
	WorldHudMenuAction action;
	int targetPage;
};
inline constexpr WorldHudMenuItem kWorldHudMenu[] = {
	{UiId::Text_4d197a17, L"关闭所有 Skeeto 世界 HUD", UiId::Text_49a6b371, L"    不改变各世界 HUD 的开关状态；控制台指令：skeeto_world_hud_toggle", WorldHudMenuAction::ToggleHideAll, -1},
	{UiId::WorldHudPerspective, L"世界 HUD 距离衰减", UiId::WorldHudPerspectiveHint, L"    头顶血条和标记近大远小，远处文字保留可读下限。屏幕面板和三维轨迹保持原有比例。", WorldHudMenuAction::TogglePerspective, -1},
	{UiId::Text_be3a68e7, L"特感血条", UiId::Text_0652ed96, L"    受到自己伤害后显示，死亡立即消失", WorldHudMenuAction::OpenPage, kMenuPageInfectedHp},
	{UiId::Text_691e55bd, L"伤害数字", UiId::Text_1ebb416d, L"    只对特感/Tank，在模型外侧显示", WorldHudMenuAction::OpenPage, kMenuPageClientDmgNum},
	{UiId::Text_708a91b2, L"队友头顶血条", UiId::Text_6dbf7f91, L"    常驻显示远端队友当前可用血量，不显示最大值；写实模式禁用", WorldHudMenuAction::ToggleTeamHud, -1},
	{UiId::Text_b3384f73, L"特感硬直 / 踉跄提示", UiId::Text_fae72e36, L"    进入子菜单，可选择黄色竖条或倒三角沙漏倒计时", WorldHudMenuAction::OpenPage, kMenuPageStaggerHud},
	{UiId::Text_97dbf93d, L"Witch 击杀提示", UiId::Text_2bac349b, L"    Witch 死亡后，在本次伤害贡献最高的队友头顶显示约 5 秒金色奖杯（不画在自己头上）", WorldHudMenuAction::ToggleWitchKill, -1},
	{UiId::Text_11de06e3, L"Tank 击杀提示", UiId::Text_ded4bbd3, L"    Tank 死亡后，在本次伤害贡献最高的队友头顶显示约 5 秒金色奖杯（不画在自己头上）", WorldHudMenuAction::ToggleTankKill, -1},
	{UiId::Text_538a25d3, L"关键保护 / 解控", UiId::Text_be4836aa, L"    队友救起自己或解除自己被控时，在施救者头顶显示约 2 秒盾牌十字", WorldHudMenuAction::ToggleRescue, -1},
	{UiId::Text_664cfd96, L"刀爆空中 Hunter / Jockey", UiId::Text_911c7619, L"    复用 Melee Skeet 判定，在死亡位置显示约 2 秒刀爆图标", WorldHudMenuAction::ToggleMeleeSkeet, kMenuPageWorldNoticeMeleeSkeet},
	{UiId::Text_6290192b, L"刀杀冲锋 Charger（Level）", UiId::Text_fa517d34, L"    复用特殊击杀 Level 判定，在死亡位置显示约 2 秒刀牛图标", WorldHudMenuAction::ToggleLevel, kMenuPageWorldNoticeLevel},
	{UiId::Text_c35c7800, L"枪空爆 Hunter / Jockey（Skeet）", UiId::Text_dc1d5738, L"    普通/爆头 Skeet 均计入，在死亡位置显示约 2 秒空爆图标", WorldHudMenuAction::ToggleSkeet, kMenuPageWorldNoticeSkeet},
	{UiId::Text_45ba8f75, L"砍断 Smoker 舌头", UiId::Text_7b4b0f7f, L"    自己近战切断舌头时，在 Smoker 头顶显示约 2 秒断舌图标", WorldHudMenuAction::ToggleTongueCut, kMenuPageWorldNoticeTongueCut},
	{UiId::Text_89906160, L"近战击杀 Witch（Melee Crown）", UiId::Text_bbbfa274, L"    自己近战击杀 Witch 时，在死亡位置显示约 2 秒近战击杀图标", WorldHudMenuAction::ToggleMeleeCrown, kMenuPageWorldNoticeMeleeCrown},
	{UiId::Text_e995489f, L"枪杀 Witch（Crown / Perfect）", UiId::Text_bdf01aec, L"    自己非近战击杀 Witch；一枪秒杀会显示独立 Perfect 样式", WorldHudMenuAction::ToggleCrown, kMenuPageWorldNoticeCrown},
	{UiId::Text_d3c0f75f, L"队友互动进度条", UiId::Text_df8ac56d, L"    医疗包、救援及通用长按 E 期间，在操作者头顶显示精确进度", WorldHudMenuAction::ToggleActionProgress, kMenuPageWorldInteraction},
	{UiId::Text_c3c9f09e, L"队友胆汁感染标记", UiId::Text_01330eae, L"    队友被 Boomer 胆汁命中后显示，感染解除时立即消失", WorldHudMenuAction::ToggleBileMark, -1},
	{UiId::Text_502222e0, L"击杀 Tank（Tank Slayer）", UiId::Text_7f5c6152, L"    自己击杀 Tank 后，在死亡位置显示约 2.6 秒重装猎杀徽章", WorldHudMenuAction::ToggleTankSlayer, kMenuPageWorldNoticeTankSlayer},
	{UiId::Text_b7ee4fe2, L"队友惊扰女巫警示图标", UiId::Text_c96e2a1e, L"    队友首次惊扰女巫时，在其头顶显示约 5 秒三角爪痕警示；自己惊扰不显示", WorldHudMenuAction::ToggleWitchStartle, -1},
	{UiId::Text_20ebe881, L"队友黑白状态提示", UiId::Text_74f7643d, L"    队友进入黑白状态（二倒被救起）时，在其血条旁常驻显示裂心心电图标记，恢复后消失", WorldHudMenuAction::ToggleBlackWhite, kMenuPageWorldNoticeBlackWhite},
	{UiId::TeamWorldNames, L"无条件显示人物ID", UiId::TeamWorldNamesDesc, L"    常驻显示其他幸存者名字，忽略遮挡、距离和准星范围；写实模式禁用", WorldHudMenuAction::OpenPage, kMenuPageWorldNamesColor},
	{UiId::WorldFriendlyFireOption, L"队友黑枪警示", UiId::WorldFriendlyFireOptionDesc, L"    队友黑枪打中自己时，在攻击者头顶显示原有红色警示图标约 2 秒。", WorldHudMenuAction::ToggleFriendlyFire, -1},
	{UiId::WorldFriendlyFireDamageNum, L"队友黑枪伤害数字", UiId::WorldFriendlyFireDamageNumDesc, L"    自己误伤队友时，在队友头顶显示放大的黄色/红色伤害数字；15 点及以上为重度。默认关。", WorldHudMenuAction::ToggleFriendlyFireDamage, -1},
	{UiId::ThrowLandEntry, L"投掷物落点预览", UiId::Text_62a83e9f, L"    预览燃烧瓶/土制炸弹/胆汁的轨迹与落点；默认按住左键时显示", WorldHudMenuAction::OpenPage, kMenuPageThrowLand},
	{UiId::TankPredictEntry, L"Tank 行为预测", UiId::TankPredictEntryDesc, L"    跟随 Tank 画出拳计时、朝向、攻击范围和看向目标；估算值，不是命中判定", WorldHudMenuAction::OpenPage, kMenuPageWorldTankPredict},
	{UiId::TankRockPath, L"Tank 石头轨迹", UiId::TankRockPathHint, L"    实线是已飞过的轨迹，虚线为短程估算；支持专服", WorldHudMenuAction::ToggleTankRockPath, -1},
	{UiId::WorldNoticeRockSkeet, L"爆石（Rock Skeet）", UiId::WorldNoticeRockSkeetDesc, L"    自己打碎飞行中的 Tank 石头时显示约 2 秒；枪和近战均可触发", WorldHudMenuAction::ToggleRockSkeet, kMenuPageWorldNoticeRockSkeet},
	{UiId::CorpseMark, L"队友尸体标记", UiId::CorpseMarkHint, L"    队友死亡后，在尸体位置显示躺姿图标和「xxx睡着了」，并给尸体描边。默认关闭。", WorldHudMenuAction::ToggleCorpseMark, -1},
	{UiId::DownedMark, L"倒地队友位置", UiId::DownedMarkHint, L"    在倒地队友位置显示跪姿图标和「xxx：哥哥我摔倒了」。默认关闭。", WorldHudMenuAction::ToggleDownedMark, -1},
	{UiId::SiHeadMark, L"特感头部标记", UiId::SiHeadMarkHint, L"    进入设置后可按特感分别开关。Tank 默认关闭。隔墙不显示。", WorldHudMenuAction::OpenPage, kMenuPageSiHeadMark},
};

enum class InfectedHpMenuAction : unsigned char { Toggle, ToggleCompact };
struct InfectedHpMenuItem { InfectedHpMenuAction action; };
inline constexpr InfectedHpMenuItem kInfectedHpMenuItems[] = {
	{InfectedHpMenuAction::Toggle}, {InfectedHpMenuAction::ToggleCompact},
};

enum class SiHeadMarkMenuAction : unsigned char { ToggleMaster, CycleColor, ToggleKind };
struct SiHeadMarkMenuItem {
	UiToken nameId;
	const wchar_t* name;
	UiToken descId;
	const wchar_t* desc;
	SiHeadMarkMenuAction action;
	SiHeadMarkKind kind = kSiHeadMarkKindCount;
};
inline constexpr SiHeadMarkMenuItem kSiHeadMarkMenuItems[] = {
	{UiId::SiHeadMarkMaster, L"特感头部标记", UiId::SiHeadMarkMasterHint, L"    打开后，下面各项分别控制对应特感。默认关闭。", SiHeadMarkMenuAction::ToggleMaster},
	{UiId::SiHeadMarkColor, L"标记颜色", UiToken{}, L"", SiHeadMarkMenuAction::CycleColor},
	{UiId::SiHeadMarkSmoker, L"Smoker", UiId::SiHeadMarkKindHint, L"    标记该特感看得见的头部和颈部。", SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkSmoker},
	{UiId::SiHeadMarkBoomer, L"Boomer", UiId::SiHeadMarkKindHint, L"    标记该特感看得见的头部和颈部。", SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkBoomer},
	{UiId::SiHeadMarkHunter, L"Hunter", UiId::SiHeadMarkKindHint, L"    标记该特感看得见的头部和颈部。", SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkHunter},
	{UiId::SiHeadMarkSpitter, L"Spitter", UiId::SiHeadMarkKindHint, L"    标记该特感看得见的头部和颈部。", SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkSpitter},
	{UiId::SiHeadMarkJockey, L"Jockey", UiId::SiHeadMarkKindHint, L"    标记该特感看得见的头部。", SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkJockey},
	{UiId::SiHeadMarkCharger, L"Charger", UiId::SiHeadMarkKindHint, L"    标记该特感看得见的头部。", SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkCharger},
	{UiId::SiHeadMarkWitch, L"Witch", UiId::SiHeadMarkKindHint, L"    标记看得见的 Witch 头部和颈部。", SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkWitch},
	{UiId::SiHeadMarkTank, L"Tank", UiId::SiHeadMarkTankHint, L"    标记看得见的 Tank 头部和颈部。默认关闭。", SiHeadMarkMenuAction::ToggleKind, kSiHeadMarkTank},
};

enum class StaggerHudMenuAction : unsigned char { Toggle, CycleStyle };
struct StaggerHudMenuItem { StaggerHudMenuAction action; };
inline constexpr StaggerHudMenuItem kStaggerHudMenuItems[] = {
	{StaggerHudMenuAction::Toggle}, {StaggerHudMenuAction::CycleStyle},
};

enum class WorldTankPredictMenuAction : unsigned char {
	ToggleMaster, ToggleTimer, ToggleFacing, ToggleRange, ToggleTarget
};
struct WorldTankPredictMenuItem { WorldTankPredictMenuAction action; };
inline constexpr WorldTankPredictMenuItem kWorldTankPredictMenuItems[] = {
	{WorldTankPredictMenuAction::ToggleMaster},
	{WorldTankPredictMenuAction::ToggleTimer},
	{WorldTankPredictMenuAction::ToggleFacing},
	{WorldTankPredictMenuAction::ToggleRange},
	{WorldTankPredictMenuAction::ToggleTarget},
};

bool WorldHudPagesMenuKey(int digit);
bool WorldHudPagesMenuAdjust(int dir);

struct MenuPagePaint;
void WorldHudHubMenuPaint(MenuPagePaint& ui);
void WorldNoticeSettingsPaint(MenuPagePaint& ui);
void InfectedHpMenuPaint(MenuPagePaint& ui);
void StaggerHudMenuPaint(MenuPagePaint& ui);
void WorldTankPredictMenuPaint(MenuPagePaint& ui);
void SiHeadMarkMenuPaint(MenuPagePaint& ui);
