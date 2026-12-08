"""Exercise the TAB survivor-name decision with stale idle IDs and reused slots."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import ROOT, block
from test_support.harness import compile_run


BOUNDARIES = r"""
#include <Windows.h>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include "platform/skeeto_player_resource.h"

struct PlayerInfo { int userid; char name[32]; unsigned char pad1[80]; };
struct TabBoardRow { bool bot; uint32_t acct; wchar_t name[40]; };
enum class UiId { Text_07846cc7 };
static bool ownerExists = true;
static bool resourceConnected = true;
static bool resourceAvailable = true;
static int botOwner = 14;
static PlayerInfo owner{14, "Idle player", {}};

const wchar_t* UiText(UiId, const wchar_t* text) { return text; }
bool PlayerInfoIsBot(const PlayerInfo&) { return false; }
int EngPlayerForUserID(int uid) { return ownerExists && uid == 14 ? 4 : 0; }
bool EngPlayerInfo(int ent, PlayerInfo* out) {
    if (ent != 4) return false;
    *out = owner;
    return true;
}
bool TabPrRead(void* pr, TabPrField field, int slot, int* out) {
    assert(field == TabPrField::Connected && slot == 4);
    if (!pr || !resourceAvailable) return false;
    *out = resourceConnected;
    return true;
}
int TabBoardIdleHumanUid(void*) { return botOwner; }
"""

CASES = r"""
int main() {
    const PlayerInfo bot{11, "Bot", {}};
    constexpr auto botName = L"Custom bot";
    const uint32_t steamAccount = 104;
    memcpy(owner.pad1 + 36, &steamAccount, sizeof(steamAccount));

    const auto check = [&](void* pr, const wchar_t* name, int uid, uint32_t account) {
        TabBoardRow row{true};
        assert(TabBoardSurvivorName(row, bot, botName, nullptr, pr) == uid);
        assert(!wcscmp(row.name, name) && row.acct == account);
    };

    int resource = 0;
    check(&resource, L"闲置：Idle player", 14, steamAccount);
    resourceConnected = false;
    check(&resource, botName, 0, 0);  // The engine can still report the old name.
    resourceConnected = true;
    owner.userid = 21;
    check(&resource, botName, 0, 0);  // A new player reused the old slot.
    owner.userid = 14;
    ownerExists = false;
    check(&resource, botName, 0, 0);  // The bot still stores the old idle userid.
    ownerExists = true;
    resourceAvailable = false;
    check(&resource, L"闲置：Idle player", 14, steamAccount);
    botOwner = 0;
    check(&resource, botName, 0, 0);
}
"""

HUD_BOUNDARIES = r'''
static constexpr int kTeamHudMax = 4;
static unsigned now = 100;
static int liveHuman = 14;
static int SkeetoIdleHumanUserIdForBot(int) { return liveHuman; }
static void* TabPrFindResource() { static int resource; return &resource; }
#define GetTickCount() now
'''

HUD_CASES = r'''
int main() {
    auto& link = g_teamHudIdleLinks[0];
    link.botUserId = 11;
    link.playerUserId = 14;
    link.born = now;
    const auto display = [&]() { return TeamHudIdleNameForBot(5, 11); };
    assert(display() && !wcscmp(display(), L"Idle player"));
    resourceConnected = false; // old PlayerInfo and bot userid both still present
    assert(!display());
    resourceConnected = true;
    assert(display()); // replicated idle owner has genuinely returned
    ownerExists = false;
    assert(!display()); // old cached name must not outlive the player's identity
    ownerExists = true;
    owner.userid = 21;
    assert(!display()); // recycled client slot
    owner.userid = 14;
    resourceAvailable = false;
    assert(display()); // same fallback as TAB when resource is unavailable
}
'''

if __name__ == "__main__":
    board = (ROOT / "src/skeeto/core/tab/skeeto_tab_board.cpp").read_text(encoding="utf-8")
    functions = block(board, r"^static void TabBoardName\(") + "\n"
    functions += block(board, r"^static int TabBoardSurvivorName\(") + "\n"
    with tempfile.TemporaryDirectory(prefix="skeeto-tab-idle-") as temp:
        compile_run(BOUNDARIES + functions + CASES, Path(temp))
    hud = (ROOT / "src/skeeto/core/hud/team/skeeto_team_hud.cpp").read_text(encoding="utf-8")
    structs = hud[hud.index("struct TeamHudIdleLink {"):hud.index("int g_selfHudX")]
    hud_functions = structs + "\n" + block(hud, r"^const wchar_t\* TeamHudIdleNameForBot\(int ent, int userid\) \{")
    with tempfile.TemporaryDirectory(prefix="skeeto-world-idle-") as temp:
        compile_run(BOUNDARIES + HUD_BOUNDARIES + hud_functions + HUD_CASES, Path(temp))
    print("PASS TAB and world HUD idle names on disconnect, slot reuse, and active idle")
