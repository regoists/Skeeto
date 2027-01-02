#pragma once
#include "shared/ui_ids/client.generated.h"

enum class SilentSiMenuAction : unsigned char { Toggle, ToggleProximity, CycleSource };
struct SilentSiMenuItem { SilentSiMenuAction action; };
inline constexpr SilentSiMenuItem kSilentSiMenuItems[] = {
	{SilentSiMenuAction::Toggle}, {SilentSiMenuAction::ToggleProximity}, {SilentSiMenuAction::CycleSource},
};

enum class BotNamesMenuAction : unsigned char {
	Toggle, OpenEditRole0, OpenEditRole1, OpenEditRole2, OpenEditRole3, OpenEditRole4, OpenEditRole5, OpenEditRole6, OpenEditRole7,
};
struct BotNamesMenuItem { BotNamesMenuAction action; };
inline constexpr BotNamesMenuItem kBotNamesMenuItems[] = {
	{BotNamesMenuAction::Toggle}, {BotNamesMenuAction::OpenEditRole0}, {BotNamesMenuAction::OpenEditRole1},
	{BotNamesMenuAction::OpenEditRole2}, {BotNamesMenuAction::OpenEditRole3}, {BotNamesMenuAction::OpenEditRole4},
	{BotNamesMenuAction::OpenEditRole5}, {BotNamesMenuAction::OpenEditRole6}, {BotNamesMenuAction::OpenEditRole7},
};

enum class BotNameEditMenuAction : unsigned char { ApplyClipboard, ResetName };
struct BotNameEditMenuItem { BotNameEditMenuAction action; };
inline constexpr BotNameEditMenuItem kBotNameEditMenuItems[] = {
	{BotNameEditMenuAction::ApplyClipboard}, {BotNameEditMenuAction::ResetName},
};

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
	UiToken labelId;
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

bool ClientFeatureHubMenuKey(int digit);
bool ClientFeatureHubMenuAdjust(int dir);

struct MenuPagePaint;
void ClientFeatureHubMenuPaint(MenuPagePaint& ui);
