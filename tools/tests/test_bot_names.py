"""Exercise survivor BOT display names with a reusable client slot."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, block, compile_run


PRELUDE = r"""
#include "clientux/system/skeeto_bot_names.h"
#include "bus/helpers/skeeto_player_info.h"
#include "settings/skeeto_client_visual_settings.h"
#include <atomic>
#include <cassert>
#include <cstring>
#include <cwchar>
#include <string>

bool g_optClientBotNames = false;
static bool g_botNameEdited = false;
wchar_t g_clientBotNames[kBotNameCount][kBotNameMaxUnits + 1]{};
char g_clientBotNamesUtf8[kBotNameCount][96]{};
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
}
"""


def main():
    path = CORE / "clientux/system/skeeto_bot_names.cpp"
    source = path.read_text(encoding="utf-8-sig")
    names = ("BotNameCopySanitized", "BotNameAssignWideValue", "BotNameAssignUtf8Value",
             "BotNameResetValue", "BotNameLoadUtf8Value", "BotNameCopyForRole",
             "BotNameCopyDisplay", "BotNameCopyDisplayForUser", "BotNameHasCustomValue", "BotNameRuntimePump")
    functions = "\n".join(block(source, rf"^(?:static )?(?:void|bool) {name}\(", label=path)
                          for name in names)
    with TemporaryDirectory(prefix="skeeto-bot-names-") as temp:
        compile_run(PRELUDE + functions + CASES, Path(temp))
    print("PASS bot names: feature gates, roles, teams, takeover, stale user IDs and UTF-16 bounds")


if __name__ == "__main__":
    main()
