#pragma once
#include "skeeto_menu_page.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <Windows.h>

#include "skeeto_client_visual_settings.h"
#include "skeeto_clientux_settings.h"
#include "skeeto_hub_menu_externs.h"
#include "skeeto_client_feature_menu_externs.h"
#include "skeeto_script_extras_externs.h"
enum class SilentSiMenuAction : unsigned char { Toggle, ToggleProximity, CycleSource };
struct SilentSiMenuItem { SilentSiMenuAction action; };
inline constexpr SilentSiMenuItem kSilentSiMenuItems[] = {
	{SilentSiMenuAction::Toggle}, {SilentSiMenuAction::ToggleProximity}, {SilentSiMenuAction::CycleSource},
};
static_assert(_countof(kSilentSiMenuItems) == 3 && _countof(kSilentSiMenuItems) <= kMenuItemsPerPage,
	"silent SI settings must stay within one numbered page");

inline const wchar_t* SilentSiSourceName() {
	return g_optClientSilentSiSource == 1 ? UiText(UiId::Text_eb05cb72, L"原版出场音乐")
		: UiText(UiId::Text_0e079f78, L"原版 alert");
}
inline const wchar_t* SilentSiSourceHint() {
	return g_optClientSilentSiSource == 1
		? UiText(UiId::Text_7968000d, L"    用原版每种特感的出场音乐（sound/music/bacteria）替代 alert。文件本身是单声道，方向感来自 [2] 的近距离补声；需要先开启游戏音乐音量。")
		: UiText(UiId::Text_6f8bd946, L"    原版特感的 alert 提示音。按 [3] 切换来源。");
}

enum class StaggerHudMenuAction : unsigned char { Toggle, CycleStyle };
struct StaggerHudMenuItem { StaggerHudMenuAction action; };
inline constexpr StaggerHudMenuItem kStaggerHudMenuItems[] = {
	{StaggerHudMenuAction::Toggle}, {StaggerHudMenuAction::CycleStyle},
};
static_assert(_countof(kStaggerHudMenuItems) == 2 && _countof(kStaggerHudMenuItems) <= kMenuItemsPerPage,
	"stagger HUD settings must stay within one numbered page");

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
static_assert(_countof(kWorldTankPredictMenuItems) == 5
	&& _countof(kWorldTankPredictMenuItems) <= kMenuItemsPerPage,
	"Tank attack prediction settings must stay within one numbered page");


enum class BotNamesMenuAction : unsigned char {
	Toggle, OpenEditRole0, OpenEditRole1, OpenEditRole2, OpenEditRole3, OpenEditRole4, OpenEditRole5, OpenEditRole6, OpenEditRole7,
};
struct BotNamesMenuItem { BotNamesMenuAction action; };
inline constexpr BotNamesMenuItem kBotNamesMenuItems[] = {
	{BotNamesMenuAction::Toggle}, {BotNamesMenuAction::OpenEditRole0}, {BotNamesMenuAction::OpenEditRole1},
	{BotNamesMenuAction::OpenEditRole2}, {BotNamesMenuAction::OpenEditRole3}, {BotNamesMenuAction::OpenEditRole4},
	{BotNamesMenuAction::OpenEditRole5}, {BotNamesMenuAction::OpenEditRole6}, {BotNamesMenuAction::OpenEditRole7},
};
static_assert(_countof(kBotNamesMenuItems) == 9 && _countof(kBotNamesMenuItems) <= kMenuItemsPerPage,
	"bot names menu must stay within one numbered page");

enum class SpotlightVisionMenuAction : unsigned char {
	Toggle, SelectBrightness, SelectRadius, SelectColorR, SelectColorG, SelectColorB,
	PresetNatural, PresetWarm, PresetCool,
};
struct SpotlightVisionMenuItem { SpotlightVisionMenuAction action; };
inline constexpr SpotlightVisionMenuItem kSpotlightVisionMenuItems[] = {
	{SpotlightVisionMenuAction::Toggle}, {SpotlightVisionMenuAction::SelectBrightness},
	{SpotlightVisionMenuAction::SelectRadius}, {SpotlightVisionMenuAction::SelectColorR},
	{SpotlightVisionMenuAction::SelectColorG}, {SpotlightVisionMenuAction::SelectColorB},
	{SpotlightVisionMenuAction::PresetNatural}, {SpotlightVisionMenuAction::PresetWarm},
	{SpotlightVisionMenuAction::PresetCool},
};
static_assert(_countof(kSpotlightVisionMenuItems) == 9 && _countof(kSpotlightVisionMenuItems) <= kMenuItemsPerPage,
	"spotlight vision settings must stay within one numbered page");


enum class ThrowLandMenuAction : unsigned char { ToggleEnabled, CycleStyle, CycleRefreshRate, CycleShowMode };
struct ThrowLandMenuItem { ThrowLandMenuAction action; };
inline constexpr ThrowLandMenuItem kThrowLandMenuItems[] = {
	{ThrowLandMenuAction::ToggleEnabled}, {ThrowLandMenuAction::CycleStyle},
	{ThrowLandMenuAction::CycleRefreshRate}, {ThrowLandMenuAction::CycleShowMode},
};
enum class ParryFlashMenuAction : unsigned char {
	CycleSound,
	ToggleMaster,
	ToggleWhiteFlash,
	CycleFlashDuration,
	ToggleHunter,
	ToggleJockey,
	ToggleLevel,
	ToggleRock,
	ToggleTongue,
	ToggleBoomer,
	ToggleWitch,
	ToggleSkeet,
	ToggleMeleeSkeet,
};
struct ParryFlashMenuItem {
	ParryFlashMenuAction action;
	UiId labelId;
	const wchar_t* label;
};
inline constexpr ParryFlashMenuItem kParryFlashMenuItems[] = {
	{ParryFlashMenuAction::ToggleMaster, UiId::ScriptParryMaster, L"[1] 弹反短闪，即PARRY %s"},
	{ParryFlashMenuAction::CycleSound, UiId::ScriptParrySound, L"[2] 提示音 【%s】"},
	{ParryFlashMenuAction::ToggleWhiteFlash, UiId::ScriptParryWhiteFlash, L"[3] 白光显示 %s"},
	{ParryFlashMenuAction::CycleFlashDuration, UiId::ScriptParryFlashDuration, L"[4] 白光时长【0.%d 秒】"},
	{ParryFlashMenuAction::ToggleHunter, UiId::ScriptParryHunter, L"[5] Hunter 空中推开 %s"},
	{ParryFlashMenuAction::ToggleJockey, UiId::ScriptParryJockey, L"[6] Jockey 推开 %s"},
	{ParryFlashMenuAction::ToggleLevel, UiId::ScriptParryLevel, L"[7] Charger 平地近战 %s"},
	{ParryFlashMenuAction::ToggleRock, UiId::ScriptParryRock, L"[8] 打碎 Tank 石头 %s"},
	{ParryFlashMenuAction::ToggleTongue, UiId::ScriptParryTongue, L"[9] 砍断舌头 %s"},
	{ParryFlashMenuAction::ToggleBoomer, UiId::ScriptParryBoomer, L"[1] 击杀 Boomer %s"},
	{ParryFlashMenuAction::ToggleWitch, UiId::ScriptParryWitch, L"[2] 击杀 Witch %s"},
	{ParryFlashMenuAction::ToggleSkeet, UiId::ScriptParrySkeet, L"[3] 空中击杀（含爆头） %s"},
	{ParryFlashMenuAction::ToggleMeleeSkeet, UiId::ScriptParryMeleeSkeet, L"[4] 近战空中击杀 %s"},
};
inline constexpr int ParryFlashMenuItemCount() {
	return static_cast<int>(sizeof(kParryFlashMenuItems) / sizeof(kParryFlashMenuItems[0]));
}
inline constexpr int ParryFlashMenuPageCount() {
	return (ParryFlashMenuItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}
inline constexpr bool ParryFlashMenuItemsValid() {
	return ParryFlashMenuItemCount() == 13 && ParryFlashMenuPageCount() == 2
		&& kParryFlashMenuItems[0].action == ParryFlashMenuAction::ToggleMaster
		&& kParryFlashMenuItems[1].action == ParryFlashMenuAction::CycleSound
		&& kParryFlashMenuItems[2].action == ParryFlashMenuAction::ToggleWhiteFlash
		&& kParryFlashMenuItems[3].action == ParryFlashMenuAction::CycleFlashDuration
		&& kParryFlashMenuItems[12].action == ParryFlashMenuAction::ToggleMeleeSkeet;
}
static_assert(ParryFlashMenuItemsValid(), "parry flash menu order or pagination needs review");
inline const ParryFlashMenuItem* ParryFlashMenuItemAt(int subpage, int digit) {
	if (subpage < 0 || digit < 1 || digit > kMenuItemsPerPage) return nullptr;
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return index >= 0 && index < ParryFlashMenuItemCount() ? &kParryFlashMenuItems[index] : nullptr;
}
inline bool* ParryFlashMenuValue(ParryFlashMenuAction action) {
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

bool ClientFeatureHubMenuKey(int digit);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col>
void ClientFeatureHubMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cSection, COLORREF cAdjust, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageSilentSi && g_menuPage != kMenuPageBotNames && g_menuPage != kMenuPageBotNameEdit
		&& g_menuPage != kMenuPageParryFlash && g_menuPage != kMenuPageThrowLand)
		return;
	wchar_t buf[192]{};
	if (g_menuPage == kMenuPageSilentSi) {

swprintf_s(buf, 192, UiText(UiId::Text_41862396, L"无声特感补声设置  v%s"), SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const int lh = MenuDesignLineH();
for (int i = 0; i < SinglePageMenuItemCount(kSilentSiMenuItems); ++i) {
	const int digit = i + 1;
	COLORREF rowColor = cText;
	switch (kSilentSiMenuItems[i].action) {
	case SilentSiMenuAction::Toggle:
		swprintf_s(buf, 192, UiText(UiId::Text_b08abdc8, L"[1] 大幅降低无声特感发生的概率 %s"), onoff(g_optClientSilentSi));
		rowColor = col(g_optClientSilentSi);
		break;
	case SilentSiMenuAction::ToggleProximity:
		swprintf_s(buf, 192, UiText(UiId::Text_6439f545, L"[2] 近距离再次补发提示音 %s"), onoff(g_optClientSilentSiProximity));
		rowColor = col(g_optClientSilentSiProximity);
		break;
	case SilentSiMenuAction::CycleSource:
		swprintf_s(buf, 192, UiText(UiId::Text_6592ddcd, L"[3] 补发音效来源 【%s】"), SilentSiSourceName());
		break;
	default:
		buf[0] = L'\0';
		rowColor = cMuted;
		break;
	}
	MenuRenumberItem(buf, _countof(buf), digit);
	line(y, rowColor, buf);
	y += lh;
	switch (kSilentSiMenuItems[i].action) {
	case SilentSiMenuAction::Toggle:
		y = SurfWrapDesign(y, cHint, UiText(UiId::Text_8f78b21a, L"    特感出生时以独立声道无条件补发一次提示音。"), MenuHintGap());
		y = SurfWrapDesign(y, cHint, UiText(UiId::Text_58535746, L"    开启后自动播放一次音效检查。"), MenuHintGap());
		break;
	case SilentSiMenuAction::ToggleProximity:
		y = SurfWrapDesign(y, cHint,
			UiText(UiId::Text_c49176e4, L"    特感进入约 300 码范围时再补发一次，并带方向感；不需要此效果可单独关闭。"), MenuHintGap());
		break;
	case SilentSiMenuAction::CycleSource:
		y = SurfWrapDesign(y, cHint, SilentSiSourceHint(), MenuHintGap());
		break;
	default:
		break;
	}
}
y = SurfWrapDesign(y, RGB(255, 220, 80),
	UiText(UiId::Text_2c23d766, L"    主功能关闭时，本页的其它设置不会产生任何影响。"), MenuHintGap());
footerNav();

	}
	else if (g_menuPage == kMenuPageBotNames) {

swprintf_s(buf, 192, UiText(UiId::Text_69facb04, L"修改人机名字  v%s"), SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const int lh = MenuDesignLineH();
y = SurfWrapDesign(y, cHint,
	UiText(UiId::Text_9b00c02b, L"使用方法：进入角色页面从剪贴板应用，或直接使用页面内显示的控制台指令。"), MenuHintGap());
y = SurfWrapDesign(y, cHint,
	UiText(UiId::Text_4a822f28, L"只覆盖生还者 BOT 的角色名称；真人占用同一角色时仍显示真人自己的玩家名。"), MenuHintGap());
y = SurfWrapDesign(y, cHint,
	UiText(UiId::Text_ed20fcec, L"控制台总开关：skeeto_bot_names 1 或 0。关闭后由游戏或其它 Mod 提供名字。"), MenuHintGap());
for (int i = 0; i < SinglePageMenuItemCount(kBotNamesMenuItems); ++i) {
	const int digit = i + 1;
	COLORREF rowColor = cText;
	switch (kBotNamesMenuItems[i].action) {
	case BotNamesMenuAction::Toggle:
		swprintf_s(buf, 192, UiText(UiId::Text_9c1650df, L"[1] 启用修改人机名字 %s"), onoff(g_optClientBotNames));
		rowColor = col(g_optClientBotNames);
		break;
	case BotNamesMenuAction::OpenEditRole0:
	case BotNamesMenuAction::OpenEditRole1:
	case BotNamesMenuAction::OpenEditRole2:
	case BotNamesMenuAction::OpenEditRole3:
	case BotNamesMenuAction::OpenEditRole4:
	case BotNamesMenuAction::OpenEditRole5:
	case BotNamesMenuAction::OpenEditRole6:
	case BotNamesMenuAction::OpenEditRole7: {
		const int role = (int)kBotNamesMenuItems[i].action - (int)BotNamesMenuAction::OpenEditRole0;
		swprintf_s(buf, 192, UiText(UiId::Text_6930b354, L"[%d] %s 【进入设置】"), digit, kBotNameDefs[role].role);
		break;
	}
	default:
		buf[0] = L'\0';
		rowColor = cMuted;
		break;
	}
	MenuRenumberItem(buf, _countof(buf), digit);
	line(y, rowColor, buf);
	y += lh;
}
y = SurfWrapDesign(y + 4, cHint,
	UiText(UiId::Text_740206ff, L"名字最多 23 个字符，支持中文、英文和空格。未设置时跟随游戏或其它 Mod。"), MenuHintGap());
footerNav();

	}
	else if (g_menuPage == kMenuPageParryFlash) {

const int pages = ParryFlashMenuPageCount();
swprintf_s(buf, 192, UiText(UiId::ScriptParryTitle, L"弹反短闪 (%d/%d)  v%s"),
	g_menuSub + 1, pages, SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const int lh = MenuDesignLineH();
y = SurfWrapDesign(y, cHint, UiText(UiId::ScriptParryHint,
	L"    成功时短闪白屏（白光开关默认开，时长默认0.2秒，可关闭并在0.1到0.6秒间调节），并播放 sound\\skeeto\\parry\\ 中的一首音效。可固定选择，也可随机播放。支持松散文件和已挂载 VPK，格式为 WAV、MP3。自己开的本地服会把游戏速度降到一成，约 0.6 秒后恢复，大厅本地联机里的其他玩家也会一起变慢；进别人的服务器不改变游戏速度。总开关默认关闭。"), MenuHintGap());
for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
	const ParryFlashMenuItem* item = ParryFlashMenuItemAt(g_menuSub, digit);
	if (!item) break;
	if (item->action == ParryFlashMenuAction::CycleSound) {
		wchar_t soundW[96]{};
		if (g_parrySoundSelected[0])
			MultiByteToWideChar(CP_UTF8, 0, ParrySoundMenuDisplayName(), -1, soundW, 96);
		swprintf_s(buf, 192, UiText(item->labelId, item->label),
			soundW[0] ? soundW : UiText(UiId::ScriptParrySoundRandom, L"随机"));
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, cText, buf);
		y += lh;
		continue;
	}
	if (item->action == ParryFlashMenuAction::CycleFlashDuration) {
		swprintf_s(buf, 192, UiText(item->labelId, item->label), g_parryFlashDurationTenths);
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, cText, buf);
		y += lh;
		continue;
	}
	bool* value = ParryFlashMenuValue(item->action);
	const bool enabled = value && *value;
	swprintf_s(buf, 192, UiText(item->labelId, item->label), onoff(enabled));
	MenuRenumberItem(buf, _countof(buf), digit);
	line(y, col(enabled), buf);
	y += lh;
}
if (g_parrySoundScanned && g_parrySoundCount <= 0)
	y = SurfWrapDesign(y, cMuted, UiText(UiId::ScriptParrySoundEmpty,
		L"    sound\\skeeto\\parry\\ 里还没有 WAV 或 MP3。"), MenuHintGap());
footerNav(); pageNav(pages);

	}
	else if (g_menuPage == kMenuPageThrowLand) {

swprintf_s(buf, 192, UiText(UiId::ThrowLandTitle, L"投掷物轨迹与落点  v%s"), SKEETO_VERSION_W);
line(10, cTitle, buf); rule();
int y = SurfWrapDesign(48, cHint, UiText(UiId::Text_62a83e9f,
	L"    预览燃烧瓶/土制炸弹/胆汁的轨迹与落点；默认按住左键时显示"), MenuHintGap());
y += MenuDesignLineH();
for (int i = 0; i < SinglePageMenuItemCount(kThrowLandMenuItems); ++i) {
	COLORREF rowColor = cText;
	switch (kThrowLandMenuItems[i].action) {
	case ThrowLandMenuAction::ToggleEnabled:
		swprintf_s(buf, 192, UiText(UiId::Text_e1b9d99e, L"[1] 投掷物落点预览 %s"), onoff(g_optClientThrowLand));
		rowColor = col(g_optClientThrowLand);
		break;
	case ThrowLandMenuAction::CycleStyle:
		swprintf_s(buf, 192, UiText(UiId::ThrowLandStyleRow, L"[2] 轨迹样式 【%s】"), ThrowLandStyleName());
		break;
	case ThrowLandMenuAction::CycleRefreshRate: {
		wchar_t rate[64]{};
		if (g_throwLandHz) swprintf_s(rate, _countof(rate), L"%d Hz", g_throwLandHz);
		else wcsncpy_s(rate, _countof(rate), UiText(UiId::ThrowLandRefreshDefault, L"默认"), _TRUNCATE);
		swprintf_s(buf, _countof(buf), UiText(UiId::ThrowLandRefreshRow, L"[3] 预测刷新频率 【%s】"), rate);
		break;
	}
	case ThrowLandMenuAction::CycleShowMode:
		swprintf_s(buf, _countof(buf), UiText(UiId::ThrowLandShowModeRow, L"[4] 显示模式 【%s】"),
			g_throwLandOnAttack ? UiText(UiId::ThrowLandShowOnAttack, L"按住左键时显示")
			: UiText(UiId::ThrowLandShowWhileHeld, L"手持投掷物时显示"));
		break;
	default:
		buf[0] = L'\0'; rowColor = cMuted;
		break;
	}
	MenuRenumberItem(buf, _countof(buf), i + 1);
	line(y, rowColor, buf); y += MenuDesignLineH();
	if (kThrowLandMenuItems[i].action == ThrowLandMenuAction::CycleStyle)
		y = SurfWrapDesign(y, cMuted, ThrowLandStyleHint(), MenuHintGap());
	if (kThrowLandMenuItems[i].action == ThrowLandMenuAction::CycleRefreshRate)
		y = SurfWrapDesign(y, cHint, UiText(UiId::ThrowLandRefreshHint,
			L"    默认：动态 20 Hz，稳定瞄准约 7 Hz。指定频率对两者均生效，受游戏帧率限制；调高更流畅，也增加碰撞计算开销。"), MenuHintGap());
}
footerNav();

	}

	if (g_menuPage == kMenuPageBotNameEdit) {

if (g_botNameMenuRole < 0 || g_botNameMenuRole >= kBotNameCount) g_botNameMenuRole = 0;
swprintf_s(buf, 192, UiText(UiId::Text_f386ef15, L"修改 %s 的人机名字  v%s"), kBotNameDefs[g_botNameMenuRole].role, SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const wchar_t* current = g_clientBotNames[g_botNameMenuRole][0]
	? g_clientBotNames[g_botNameMenuRole] : UiText(UiId::Text_6f7a0baa, L"跟随原版或其它 Mod");
swprintf_s(buf, 192, UiText(UiId::Text_974fb9b3, L"当前设置：%s"), current);
y = SurfWrapDesign(y, cText, buf, MenuHintGap());
line(y, cText, UiText(UiId::Text_56aad20a, L"[1] 从剪贴板应用新名字")); y += MenuDesignLineH();
line(y, cText, UiText(UiId::Text_8845d13c, L"[2] 恢复该角色默认名字")); y += MenuDesignLineH();
y = SurfWrapDesign(y + 6, RGB(180, 220, 255),
	UiText(UiId::Text_a2bf9333, L"方法一：从剪贴板应用"), MenuHintGap());
y = SurfWrapDesign(y, cHint,
	UiText(UiId::Text_73e71ea5, L"    先复制写好的名字，再回到此页按 [1]。只在按键时读取一次剪贴板。"), MenuHintGap());
y = SurfWrapDesign(y + 4, RGB(180, 220, 255),
	UiText(UiId::Text_3b8101ce, L"方法二：使用控制台指令"), MenuHintGap());
swprintf_s(buf, 192, UiText(UiId::Text_9dde028a, L"    skeeto_bot_name_%hs \"新名字\""),
	kBotNameDefs[g_botNameMenuRole].setting);
y = SurfWrapDesign(y, cHint, buf, MenuHintGap());
swprintf_s(buf, 192, UiText(UiId::Text_459035be, L"    恢复原版：skeeto_bot_name_%hs reset"),
	kBotNameDefs[g_botNameMenuRole].setting);
y = SurfWrapDesign(y, cHint, buf, MenuHintGap());
y = SurfWrapDesign(y, cHint,
	UiText(UiId::Text_d6446b86, L"支持中文、英文和空格，最多 23 个字符。控制台输入含空格时必须使用双引号。"), MenuHintGap());
y = SurfWrapDesign(y + 4, RGB(255, 220, 80),
	UiText(UiId::Text_5f638137, L"原版队友血条会缓存名字：局内修改后需重新进入或加载一次地图才会更新；Skeeto HUD 会立即更新。"), MenuHintGap());
y = SurfWrapDesign(y, cHint,
	UiText(UiId::Text_e9d93fbe, L"名字会保存到设置；关闭总开关仅停止替换，不会删除已保存名字。"), MenuHintGap());
if (g_botNameMenuStatus[0])
	y = SurfWrapDesign(y + 6, RGB(255, 220, 80), g_botNameMenuStatus, MenuHintGap());
footerNav();

	}
}
