"""Exercise survivor BOT display names with a reusable client slot."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, block, compile_run


PRELUDE = r"""
#include "clientux/system/skeeto_bot_names.h"
#include "bus/skeeto_game_window.h"
#include "bus/helpers/skeeto_player_info.h"
#include "shared/ui_ids/client.generated.h"
#include "shared/skeeto_ui_text.cpp"
#include <atomic>
#include <cassert>
#include <cstring>
#include <cwchar>
#include <string>

static bool g_botNameEdited = false;

// Keep all clipboard calls in memory, including format/window failures.
static int saves, windows, opens, closes, locks, unlocks;
static bool unicodeText = true, busy, lockFails;
static wchar_t clip[] = L"  教练  ";
static SIZE_T clipBytes = sizeof(clip);
void SaveSettings() { ++saves; }
HWND ResolveGameWindow(GameWindowLookup lookup) {
    assert(lookup == GameWindowLookup::Verified);
    ++windows;
    return nullptr;
}
static bool OpenTestClipboard(HWND owner) {
    assert(!owner);
    ++opens;
    return !busy;
}
static const wchar_t* LockText(HANDLE data) {
    assert(data == clip);
    ++locks;
    return lockFails ? nullptr : clip;
}
#define IsClipboardFormatAvailable(format) ((format) == CF_UNICODETEXT && unicodeText)
#define OpenClipboard OpenTestClipboard
#define GetClipboardData(format) ((format) == CF_UNICODETEXT ? (HANDLE)clip : nullptr)
#define GlobalSize(data) clipBytes
#define GlobalLock LockText
#define GlobalUnlock(data) (++unlocks)
#define CloseClipboard() (++closes)
int g_offTeam = 4, g_offSurvivorCharacter = 8;
static bool features = true;
static PlayerInfo occupant{};
static bool g_botNameRuntimeActive, ready = true, loading;
static std::atomic_uint32_t g_botNameLocalizeHitMask{};
static uint32_t g_botNameReportedHitMask;
static int reloads;
void* g_engine = &occupant;
bool EngInGame() { return true; }
bool EngDrawingLoading() { return loading; }
void EngClientCmdUnrestricted(const char* cmd) {
    assert(!strcmp(cmd, "hud_reloadscheme"));
    ++reloads;
}
bool BotNameEnsureLocalizeHook() { return ready; }
void BotNameRuntimeStop() { g_botNameRuntimeActive = false; }
void Log(const char*, ...) {}
static int team = 2, rawRole = 2, resolvedRole = 2;
static int userLookups, pawnReads;

bool SkeetoFeaturesOn() { return features; }
int EngPlayerForUserID(int uid) {
    ++userLookups;
    // Deliberately retain the stale mapping during takeover.
    return uid == 51 || uid == 52 ? 3 : 0;
}
bool EngPlayerInfo(int ent, PlayerInfo* out) {
    if (ent != 3) return false;
    *out = occupant;
    return true;
}
void* EntGet(int ent) {
    ++pawnReads;
    return ent == 3 ? &occupant : nullptr;
}
bool EntRead(void* pawn, int offset, int* out) {
    if (pawn != &occupant) return false;
    assert(offset == g_offTeam || offset == g_offSurvivorCharacter);
    *out = offset == g_offTeam ? team : rawRole;
    return true;
}
int TeamHudResolveAvatarProp(void* pawn, int raw, const PlayerInfo* info) {
    assert(pawn == &occupant && team == 2 && raw == rawRole);
    assert(PlayerInfoIsBot(*info) && info->userid == occupant.userid);
    return resolvedRole;
}
"""


CASES = r"""
static void CheckEdit() {
    for (int role = 0; role < kBotNameCount; ++role) {
        BotNameBeginEdit(role);
        assert(&BotNameCurrentEdit().definition == &kBotNameDefs[role]);
    }
    BotNameBeginEdit(7);
    assert(!BotNameCurrentEdit().status[0] && !BotNameCurrentEdit().name[0]);
    assert(BotNameApplyClipboard() && saves == 1 && !BotNameHasCustomValue());
    assert(!wcscmp(BotNameCurrentEdit().name, L"教练") && BotNameCurrentEdit().status[0]);
    assert(windows == 1 && opens == 1 && closes == 1 && locks == 1 && unlocks == 1);
    BotNameSaveEnabled(true);
    BotNameDismissMenuStatus();
    assert(BotNameHasCustomValue() && saves == 2 && !BotNameCurrentEdit().status[0]);
    assert(!wcscmp(BotNameCurrentEdit().name, L"教练"));

    unicodeText = false;
    assert(!BotNameApplyClipboard() && windows == 1 && opens == 1);
    assert(BotNameCurrentEdit().status[0]);
    unicodeText = busy = true;
    assert(!BotNameApplyClipboard() && windows == 2 && opens == 2 && closes == 1);
    busy = false;
    lockFails = true;
    assert(!BotNameApplyClipboard() && closes == 2 && locks == 2 && unlocks == 1);
    lockFails = false;
    clipBytes -= sizeof(wchar_t); // Missing terminator within GlobalSize.
    assert(!BotNameApplyClipboard() && closes == 3 && locks == 3 && unlocks == 2);
    assert(saves == 2 && !wcscmp(BotNameCurrentEdit().name, L"教练"));
    clipBytes = sizeof(clip);

    BotNameBeginEdit(0);
    assert(!BotNameCurrentEdit().status[0] && !BotNameCurrentEdit().name[0]);
    BotNameResetEditedName();
    assert(saves == 3 && BotNameCurrentEdit().status[0] && BotNameHasCustomValue());
    BotNameBeginEdit(7);
    assert(!wcscmp(BotNameCurrentEdit().name, L"教练"));
    BotNameResetEditedName();
    assert(saves == 4 && !BotNameCurrentEdit().name[0] && !BotNameHasCustomValue());
    BotNameLoadUtf8Value(7, "test");
    assert(BotNameHasCustomValue());
    g_botNameLocalizeHitMask = g_botNameReportedHitMask = 0xff;
    BotNameResetSettings();
    assert(!BotNameHasCustomValue() && !BotNameCurrentEdit().name[0] && saves == 4);
    assert(!g_botNameLocalizeHitMask && !g_botNameReportedHitMask);
    assert(&BotNameCurrentEdit().definition == &kBotNameDefs[7] && BotNameCurrentEdit().status[0]);
}

int main() {
    occupant.userid = 51;
    occupant.pad1[72] = 1;
    strcpy_s(occupant.name, "Coach");
    BotNameLoadUtf8Value(2, u8" 教练 \r\n");
    assert(BotNameAssignUtf8Value(6, u8"弗朗西斯"));
    wchar_t name[32] = L"original";
    const int cap = _countof(name);

    for (int i = 0; i < 2; ++i) {
        g_optClientBotNames = i != 0;
        features = !g_optClientBotNames;
        assert(!BotNameCopyForRole(2, occupant, name, cap));
        assert(!BotNameCopyDisplay(3, occupant, name, cap));
        assert(!BotNameCopyDisplayForUser(51, name, cap));
        assert(!wcscmp(name, L"original") && !userLookups && !pawnReads);
    }
    features = true;
    assert(!BotNameCopyForRole(-1, occupant, name, cap));
    assert(!BotNameCopyForRole(kBotNameCount, occupant, name, cap));
    assert(!BotNameCopyForRole(4, occupant, name, cap));
    assert(!BotNameCopyDisplayForUser(99, name, cap));
    assert(!wcscmp(name, L"original"));
    assert(BotNameCopyForRole(2, occupant, name, cap) && !wcscmp(name, L"教练"));
    assert(BotNameCopyDisplay(3, occupant, name, cap) && !wcscmp(name, L"教练"));
    resolvedRole = 6; // first-game portrait, same raw character index
    assert(BotNameCopyDisplayForUser(51, name, cap) && !wcscmp(name, L"弗朗西斯"));
    assert(!strcmp(occupant.name, "Coach"));

    wcscpy_s(name, L"fallback");
    team = 3;
    assert(!BotNameCopyDisplayForUser(51, name, cap));
    team = 1;
    assert(!BotNameCopyDisplay(3, occupant, name, cap));
    team = 2;
    occupant.userid = 52;
    occupant.pad1[72] = 0;
    assert(!BotNameCopyForRole(6, occupant, name, cap));
    assert(!BotNameCopyDisplay(3, occupant, name, cap));
    assert(!BotNameCopyDisplayForUser(52, name, cap));
    occupant.pad1[72] = 1;
    assert(!BotNameCopyDisplayForUser(51, name, cap)); // same slot, new BOT
    assert(!wcscmp(name, L"fallback"));
    assert(BotNameCopyDisplayForUser(52, name, cap) && !wcscmp(name, L"弗朗西斯"));
    BotNameResetValue(6);
    assert(!BotNameCopyDisplayForUser(52, name, cap) && !wcscmp(name, L"弗朗西斯"));

    const std::wstring prefix(kBotNameMaxUnits - 2, L'名');
    const std::wstring full = prefix + L"\U0001F680";
    assert(BotNameAssignWideValue(6, full.c_str()));
    assert(!BotNameAssignWideValue(6, (full + L"x").c_str()));
    assert(!BotNameAssignWideValue(6, (prefix + wchar_t(0xD83D)).c_str()));
    assert(BotNameCopyDisplayForUser(52, name, cap) && full == name);
    assert(BotNameCopyForRole(6, occupant, name, kBotNameMaxUnits) && prefix == name);
    assert(BotNameAssignUtf8Value(6, u8"\U0001F680"));
    assert(!BotNameCopyForRole(6, occupant, name, 2) && prefix == name);
    assert(BotNameCopyForRole(6, occupant, name, 3) && !wcscmp(name, L"\U0001F680"));
    BotNameRuntimePump();
    assert(g_botNameRuntimeActive && reloads == 0);
    assert(BotNameAssignWideValue(6, L"新名字"));
    assert(BotNameAssignWideValue(2, L"新教练"));
    BotNameRuntimePump();
    assert(BotNameAssignWideValue(2, L"新教练"));
    BotNameRuntimePump();
    assert(reloads == 1); // one refresh for two edits, none for an unchanged label
    g_optClientBotNames = false;
    BotNameRuntimePump();
    assert(reloads == 2 && !g_botNameRuntimeActive);
    ready = false;
    g_optClientBotNames = true;
    BotNameRuntimePump();
    assert(reloads == 2 && !g_botNameRuntimeActive);
    ready = true;
    BotNameRuntimePump();
    assert(reloads == 3 && g_botNameRuntimeActive);
    features = false;
    BotNameRuntimePump();
    assert(!g_botNameRuntimeActive && reloads == 3);
    features = true;
    BotNameRuntimePump();
    assert(g_botNameRuntimeActive && reloads == 3);
    loading = true;
    BotNameResetValue(2);
    BotNameRuntimePump();
    assert(reloads == 3);
    loading = false;
    BotNameResetValue(6);
    BotNameRuntimePump();
    assert(reloads == 4 && !g_botNameRuntimeActive);
    g_optClientBotNames = false;
    CheckEdit();
}
"""


def main():
    path = CORE / "clientux/system/skeeto_bot_names.cpp"
    source = path.read_text(encoding="utf-8-sig")
    names = ("BotNameCopySanitized", "BotNameAssignWideValue", "BotNameAssignUtf8Value",
             "BotNameResetValue", "BotNameLoadUtf8Value", "BotNameCopyForRole",
             "BotNameCopyDisplay", "BotNameCopyDisplayForUser", "BotNameHasCustomValue", "BotNameRuntimePump")
    names += ("BotNameResetSettings", "BotNameSaveEnabled", "BotNameCurrentEdit",
              "BotNameDismissMenuStatus", "BotNameBeginEdit", "BotNameResetEditedName",
              "BotNameApplyClipboard")
    state = source[source.index("const BotNameDef kBotNameDefs"):source.index("static std::atomic_uint32_t")]
    functions = "\n".join(block(source, rf"^(?:static )?(?:void|bool|BotNameEditView) {name}\(", label=path)
                          for name in names)
    with TemporaryDirectory(prefix="skeeto-bot-names-") as temp:
        compile_run(PRELUDE + state + functions + CASES, Path(temp))
    print("PASS bot names: feature gates, roles, teams, takeover, stale user IDs, UTF-16 bounds and edit/clipboard lifecycle")


if __name__ == "__main__":
    main()
