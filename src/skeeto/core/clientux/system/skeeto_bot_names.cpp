#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_feature_gate.h"
#include "hud/team/skeeto_survivor_identity.h"
#include "clientux/system/skeeto_bot_names.h"
#include "bus/skeeto_game_window.h"
#include "bus/helpers/skeeto_memread.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/client.generated.h"
#include <cwchar>
#include <atomic>
#include <cstring>

// Client-only survivor BOT display names. Empty entries follow the effective
// game/mod localization. No network player name or server state is changed.
const BotNameDef kBotNameDefs[kBotNameCount] = {
	{ "nick",     L"Nick",     "L4D360UI_Gambler" },
	{ "rochelle", L"Rochelle", "L4D360UI_Producer" },
	{ "coach",    L"Coach",    "L4D360UI_Coach" },
	{ "ellis",    L"Ellis",    "L4D360UI_Mechanic" },
	{ "bill",     L"Bill",     "L4D360UI_NamVet" },
	{ "zoey",     L"Zoey",     "L4D360UI_TeenGirl" },
	{ "francis",  L"Francis",  "L4D360UI_Biker" },
	{ "louis",    L"Louis",    "L4D360UI_Manager" },
};
bool g_optClientBotNames = false;
static wchar_t g_clientBotNames[kBotNameCount][kBotNameMaxUnits + 1]{};
static char g_clientBotNamesUtf8[kBotNameCount][96]{};
static int g_botNameMenuRole = 0;
static wchar_t g_botNameMenuStatus[128]{};

static std::atomic_uint32_t g_botNameLocalizeHitMask{0};
static uint32_t g_botNameReportedHitMask = 0;
static void** g_botNameLocalizeVtable = nullptr;
using BotNameLocalizeFindFn = wchar_t*(__thiscall*)(void*, const char*);
static BotNameLocalizeFindFn g_origBotNameLocalizeFind = nullptr;
static DWORD g_botNameHookRetryAt = 0;
static bool g_botNameRuntimeActive = false;
static bool g_botNameEdited = false;

static bool BotNameCopySanitized(const wchar_t* src, wchar_t* out, int outN, bool allowEmpty) {
	if (!src || !out || outN <= 1) return false;
	out[0] = 0;
	size_t n = wcslen(src);
	while (n > 0 && (src[n - 1] == L' ' || src[n - 1] == 0x3000)) --n;
	size_t first = 0;
	while (first < n && (src[first] == L' ' || src[first] == 0x3000)) ++first;
	n -= first;
	if (!n) return allowEmpty;
	if (n > kBotNameMaxUnits || n >= (size_t)outN) return false;
	for (size_t i = 0; i < n; ++i) {
		const wchar_t ch = src[first + i];
		if (ch < 0x20 || ch == 0x7F) return false;
	}
	// Never accept a truncated or unpaired UTF-16 surrogate.
	for (size_t i = 0; i < n; ++i) {
		const wchar_t ch = src[first + i];
		if (ch >= 0xD800 && ch <= 0xDBFF) {
			if (i + 1 >= n || src[first + i + 1] < 0xDC00 || src[first + i + 1] > 0xDFFF)
				return false;
			++i;
		} else if (ch >= 0xDC00 && ch <= 0xDFFF) return false;
	}
	wmemcpy(out, src + first, n);
	out[n] = 0;
	return true;
}

bool BotNameRefreshUtf8(int role) {
	if (role < 0 || role >= kBotNameCount) return false;
	g_clientBotNamesUtf8[role][0] = 0;
	if (!g_clientBotNames[role][0]) return true;
	// 23 UTF-16 units require at most 92 UTF-8 bytes plus NUL. Conversion is
	// completed before publishing the value to any HUD/localization read path.
	return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
		g_clientBotNames[role], -1, g_clientBotNamesUtf8[role],
		(int)sizeof(g_clientBotNamesUtf8[role]), nullptr, nullptr) > 0;
}

static bool BotNameAssignWideValue(int role, const wchar_t* value) {
	if (role < 0 || role >= kBotNameCount || !value) return false;
	wchar_t clean[kBotNameMaxUnits + 1]{};
	if (!BotNameCopySanitized(value, clean, kBotNameMaxUnits + 1, false)) return false;
	char utf8[96]{};
	if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, clean, -1,
		utf8, (int)sizeof(utf8), nullptr, nullptr) <= 0) return false;
	if (!wcscmp(g_clientBotNames[role], clean)) return true;
	g_botNameEdited = true;
	wcscpy_s(g_clientBotNames[role], kBotNameMaxUnits + 1, clean);
	strcpy_s(g_clientBotNamesUtf8[role], sizeof(g_clientBotNamesUtf8[role]), utf8);
	return true;
}

bool BotNameAssignUtf8Value(int role, const char* value) {
	if (role < 0 || role >= kBotNameCount || !value || !value[0]) return false;
	wchar_t wide[64]{};
	if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value, -1,
		wide, (int)(sizeof(wide) / sizeof(wide[0]))) <= 0) return false;
	return BotNameAssignWideValue(role, wide);
}

void BotNameResetValue(int role) {
	if (role < 0 || role >= kBotNameCount) return;
	if (g_clientBotNames[role][0]) g_botNameEdited = true;
	g_clientBotNames[role][0] = 0;
	g_clientBotNamesUtf8[role][0] = 0;
}

void BotNameLoadUtf8Value(int role, const char* value) {
	if (role < 0 || role >= kBotNameCount || !value) return;
	char utf8[128]{};
	size_t n = strcspn(value, "\r\n");
	if (n >= sizeof(utf8)) return;
	memcpy(utf8, value, n);
	utf8[n] = 0;
	if (!utf8[0]) {
		BotNameResetValue(role);
		return;
	}
	BotNameAssignUtf8Value(role, utf8);
}

void BotNameToUtf8(int role, char* out, int outN) {
	if (!out || outN <= 0) return;
	out[0] = 0;
	if (role < 0 || role >= kBotNameCount || !g_clientBotNames[role][0]) return;
	if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, g_clientBotNames[role], -1,
		out, outN, nullptr, nullptr) <= 0)
		out[0] = 0;
}

static bool BotNameHasCustomValue() {
	if (!g_optClientBotNames) return false;
	for (int i = 0; i < kBotNameCount; ++i)
		if (g_clientBotNamesUtf8[i][0]) return true;
	return false;
}

bool BotNameCopyForRole(int role, const PlayerInfo& info, wchar_t* out, int cap) {
	if (!g_optClientBotNames || !PlayerInfoIsBot(info) || role < 0 || role >= kBotNameCount
		|| !out || cap < 2 || !g_clientBotNames[role][0] || !SkeetoFeaturesOn()) return false;
	const wchar_t* name = g_clientBotNames[role];
	int n = 0;
	while (n < cap - 1 && name[n]) ++n;
	if (n && IS_HIGH_SURROGATE(name[n - 1])) --n;
	if (!n) return false;
	wmemcpy(out, name, n);
	out[n] = 0;
	return true;
}

bool BotNameCopyDisplay(int ent, const PlayerInfo& info, wchar_t* out, int cap) {
	if (!g_optClientBotNames || !PlayerInfoIsBot(info) || ent <= 0 || !SkeetoFeaturesOn()) return false;
	void* pawn = EntGet(ent);
	int team = 0, raw = -1;
	if (!EntRead(pawn, g_offTeam, &team) || team != 2) return false;
	EntRead(pawn, g_offSurvivorCharacter, &raw);
	const int role = TeamHudResolveAvatarProp(pawn, raw, &info);
	return BotNameCopyForRole(role, info, out, cap);
}

bool BotNameCopyDisplayForUser(int userid, wchar_t* out, int cap) {
	if (!g_optClientBotNames || userid <= 0 || !SkeetoFeaturesOn()) return false;
	const int ent = EngPlayerForUserID(userid);
	PlayerInfo info{};
	return ent > 0 && EngPlayerInfo(ent, &info) && info.userid == userid
		&& BotNameCopyDisplay(ent, info, out, cap);
}

// L4D2 client.dll maps survivor characters to these localization tokens, then
// calls VGUI_Localize005::Find through vtable slot 2 for stock teammate panels.
// Intercepting the read is safer than mutating vgui2's owned localization table.
static constexpr int kBotNameLocalizeFindVmt = 2;

static int BotNameRoleFromLocalizeToken(const char* token) {
	if (!token || !token[0]) return -1;
	if (token[0] == '#') ++token;
	for (int i = 0; i < kBotNameCount; ++i)
		if (!_stricmp(token, kBotNameDefs[i].localizeToken)) return i;
	return -1;
}

static wchar_t* __fastcall Hooked_BotNameLocalizeFind(void* ecx, void*, const char* token) {
	wchar_t* original = g_origBotNameLocalizeFind
		? g_origBotNameLocalizeFind(ecx, token) : nullptr;
	if (!g_botNameRuntimeActive || !g_optClientBotNames || !SkeetoFeaturesOn()) return original;
	const int role = BotNameRoleFromLocalizeToken(token);
	if (role < 0 || !g_clientBotNames[role][0]) return original;
	// client.dll itself only takes this localization-token branch for survivor
	// BOT names. Human teammate panels take the network player-name branch.
	g_botNameLocalizeHitMask.fetch_or(1u << role, std::memory_order_relaxed);
	return g_clientBotNames[role];
}

static bool BotNameEnsureLocalizeHook() {
	if (g_botNameLocalizeVtable && g_origBotNameLocalizeFind
		&& PtrCommitted(g_botNameLocalizeVtable))
		return true; // installed, or another compatible module chained after us
	const DWORD now = GetTickCount();
	if (g_botNameHookRetryAt && (LONG)(now - g_botNameHookRetryAt) < 0)
		return false;
	g_botNameHookRetryAt = now + 1000u;
	void* localize = GetIface("vgui2.dll", "VGUI_Localize005");
	if (!localize || !IfaceAlive(localize)) return false;
	void** vt = *(void***)localize;
	if (!vt || !PtrCommitted(&vt[kBotNameLocalizeFindVmt])) return false;
	if (g_botNameLocalizeVtable || g_origBotNameLocalizeFind) return false;
	void* original = vt[kBotNameLocalizeFindVmt];
	if (!original || !IsExec(original) || original == (void*)&Hooked_BotNameLocalizeFind)
		return false;
	void* previous = nullptr;
	if (!VtProtectWrite(&vt[kBotNameLocalizeFindVmt],
		(void*)&Hooked_BotNameLocalizeFind, &previous)) return false;
	if (!previous || !IsExec(previous) || previous == (void*)&Hooked_BotNameLocalizeFind) {
		VtProtectWrite(&vt[kBotNameLocalizeFindVmt], original, nullptr);
		return false;
	}
	g_botNameLocalizeVtable = vt;
	g_origBotNameLocalizeFind = (BotNameLocalizeFindFn)previous;
	g_botNameHookRetryAt = 0;
	Log("bot names: VGUI_Localize005::Find hook installed orig=%p slot=%d",
		previous, kBotNameLocalizeFindVmt);
	return true;
}

void BotNameRuntimeStop() {
	g_botNameRuntimeActive = false;
	g_botNameLocalizeHitMask.store(0, std::memory_order_relaxed);
	g_botNameReportedHitMask = 0;
	g_botNameHookRetryAt = 0;
	bool restored = false;
	if (g_botNameLocalizeVtable && g_origBotNameLocalizeFind) {
		void** slot = &g_botNameLocalizeVtable[kBotNameLocalizeFindVmt];
		if (PtrCommitted(slot) && *slot == (void*)&Hooked_BotNameLocalizeFind)
			restored = VtProtectWrite(slot, (void*)g_origBotNameLocalizeFind, nullptr);
	}
	// If another platform chained after us, its original still points at our
	// transparent callback. Keep the trampoline valid instead of breaking it.
	if (restored || !g_botNameLocalizeVtable || !PtrCommitted(g_botNameLocalizeVtable)) {
		g_botNameLocalizeVtable = nullptr;
		g_origBotNameLocalizeFind = nullptr;
	}
	Log("bot names: runtime stopped restored=%d chained=%d", restored ? 1 : 0,
		g_origBotNameLocalizeFind ? 1 : 0);
}

void BotNameRuntimePump() {
	const bool configured = BotNameHasCustomValue();
	const bool wanted = configured && SkeetoFeaturesOn();
	if (wanted && !BotNameEnsureLocalizeHook()) return;
	static bool sampled = false, lastConfigured = false;
	const bool refresh = sampled && (g_botNameEdited || configured != lastConfigured);
	sampled = true;
	lastConfigured = configured;
	g_botNameEdited = false;
	if (!wanted && !g_botNameRuntimeActive) return;
	if (!wanted) BotNameRuntimeStop();
	else g_botNameRuntimeActive = true;

	// TeamDisplayPlayer caches the original network name and only re-reads
	// localization on a change or layout refresh. Queue one stock refresh
	// after the hook transition, never once per player or per paint.
	if (refresh && SkeetoFeaturesOn() && g_engine && EngInGame() && !EngDrawingLoading())
		EngClientCmdUnrestricted("hud_reloadscheme");
	if (!wanted) return;
	const uint32_t hits = g_botNameLocalizeHitMask.load(std::memory_order_relaxed);
	if (hits != g_botNameReportedHitMask) {
		g_botNameReportedHitMask = hits;
		Log("bot names: stock localization replacement hit mask=0x%02X", hits);
	}
}

void BotNameResetSettings() {
	memset(g_clientBotNames, 0, sizeof(g_clientBotNames));
	memset(g_clientBotNamesUtf8, 0, sizeof(g_clientBotNamesUtf8));
	g_botNameLocalizeHitMask.store(0, std::memory_order_relaxed);
	g_botNameReportedHitMask = 0;
}

void BotNameSaveEnabled(bool enabled) {
	g_optClientBotNames = enabled;
	SaveSettings();
}

BotNameEditView BotNameCurrentEdit() {
	return {kBotNameDefs[g_botNameMenuRole], g_clientBotNames[g_botNameMenuRole], g_botNameMenuStatus};
}

void BotNameDismissMenuStatus() {
	g_botNameMenuStatus[0] = 0;
}

void BotNameBeginEdit(int role) {
	g_botNameMenuRole = role >= 0 && role < kBotNameCount ? role : 0;
	BotNameDismissMenuStatus();
}

void BotNameResetEditedName() {
	const int role = g_botNameMenuRole;
	BotNameResetValue(role);
	SaveSettings();
	wcscpy_s(g_botNameMenuStatus, UiText(UiId::Text_8b985de7, L"已恢复：该角色现在跟随原版或其它 Mod 的名字。"));
	Log("bot names: reset role=%s", kBotNameDefs[role].setting);
}

bool BotNameApplyClipboard() {
	const int role = g_botNameMenuRole;
	BotNameDismissMenuStatus();
	if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) {
		wcscpy_s(g_botNameMenuStatus, UiText(UiId::Text_65749871, L"应用失败：剪贴板里没有 Unicode 文本。"));
		return false;
	}
	if (!OpenClipboard(ResolveGameWindow(GameWindowLookup::Verified))) {
		wcscpy_s(g_botNameMenuStatus, UiText(UiId::Text_b8a3b333, L"应用失败：剪贴板正被其它程序占用，请稍后重试。"));
		return false;
	}
	bool ok = false;
	HANDLE data = GetClipboardData(CF_UNICODETEXT);
	if (data) {
		const SIZE_T bytes = GlobalSize(data);
		const wchar_t* src = (const wchar_t*)GlobalLock(data);
		if (src && bytes >= sizeof(wchar_t)) {
			const size_t maxUnits = bytes / sizeof(wchar_t);
			size_t n = 0;
			while (n < maxUnits && src[n]) ++n;
			if (n < maxUnits && n < 64) {
				wchar_t temp[64]{};
				wmemcpy(temp, src, n);
				temp[n] = 0;
				ok = BotNameAssignWideValue(role, temp);
			}
		}
		if (src) GlobalUnlock(data);
	}
	CloseClipboard();
	if (!ok) {
		wcscpy_s(g_botNameMenuStatus,
			UiText(UiId::Text_05083e40, L"应用失败：名字不能为空或换行，且不能超过 23 个字符。"));
		return false;
	}
	SaveSettings();
	if (g_optClientBotNames)
		swprintf_s(g_botNameMenuStatus, UiText(UiId::Text_e4cd9534, L"已保存并启用：%s"), g_clientBotNames[role]);
	else
		swprintf_s(g_botNameMenuStatus, UiText(UiId::Text_7756922c, L"已保存：%s。总开关关闭，当前不会替换。"), g_clientBotNames[role]);
	Log("bot names: clipboard applied role=%s enabled=%d", kBotNameDefs[role].setting,
		g_optClientBotNames ? 1 : 0);
	return true;
}
