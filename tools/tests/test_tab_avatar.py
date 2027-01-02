"""Run the production TAB avatar cache with deterministic Steam and Surface fixtures."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture
import tempfile

from test_support.harness import ROOT


CORE = ROOT / "src/skeeto/core"
FIXTURE = r"""
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static DWORD clockAt = 1000;
#define GetTickCount() clockAt
#include "tab/skeeto_tab_avatar.cpp"
#undef GetTickCount

void* g_engine = reinterpret_cast<void*>(1);
void* g_surf = reinterpret_cast<void*>(1);
static int requests = 0, uploads = 0, textureIds = 0, boardReads = 0, playerReads = 0, epoch = 1;
static bool pending = true, loading = false, inGame = true;
static int currentImage = 91;
static int boardCount = 1;
static uint32_t hudAccount = 0;
static int liveHandle = 0x3001;
static bool liveBot = false;

bool EngInGame() { return inGame; }
bool EngDrawingLoading() { return loading; }
bool EngPlayerInfo(int slot, PlayerInfo* info) {
    ++playerReads;
    if (slot != 1) return false;
    uint32_t account = 77;
    memcpy(info->pad1 + 36, &account, sizeof(account));
    info->userid = 12;
    info->pad1[72] = liveBot ? 1 : 0;
    return true;
}
void* EntGet(int slot) { return slot == 1 ? reinterpret_cast<void*>(1) : nullptr; }
int EntGetRefHandle(void* entity) { return entity ? liveHandle : 0; }
void* EntFromHandleStrict(int handle) { return handle == liveHandle ? EntGet(1) : nullptr; }

static int BoardAccounts(uint32_t* accounts, int capacity) {
    ++boardReads;
    assert(capacity >= boardCount);
    for (int i = 0; i < boardCount; ++i) accounts[i] = static_cast<uint32_t>(77 + i);
    return boardCount;
}

static int HudAccounts(uint32_t* accounts, int capacity) {
    assert(capacity >= 1);
    accounts[0] = hudAccount;
    return 1;
}

static void* SteamInterface() { return reinterpret_cast<void*>(1); }
static bool Request(void*, uint64_t steamId, bool nameOnly) {
    assert(!nameOnly && (steamId >> 32) == 0x01100001u);
    ++requests;
    return pending;
}
static int Avatar(void*, uint64_t) { return currentImage; }
static bool Size(void*, int, uint32_t* w, uint32_t* h) { *w = *h = 32; return true; }
static bool Rgba(void*, int, unsigned char* data, int size) {
    assert(size == 32 * 32 * 4);
    memset(data, 9, size);
    return true;
}
static int __fastcall CreateTexture(void*, void*, bool procedural) {
    assert(procedural);
    return textureIds++;
}
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
    return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&CreateTexture), g_surf};
}
int SurfUiFontEpoch() { return epoch; }
void SurfSetTextureRGBA(int id, const unsigned char* rgba, int w, int h, int filter) {
    assert(id >= 0 && rgba[0] == 9 && w == 32 && h == 32 && filter == 1);
    ++uploads;
}

int main() {
    g_tabSteamFns.friends = g_tabSteamFns.utils = SteamInterface;
    g_tabSteamFns.req = Request;
    g_tabSteamFns.medium = Avatar;
    g_tabSteamFns.size = Size;
    g_tabSteamFns.rgba = Rgba;
    g_tabSteamFns.ready = true;

    assert(!TabAvatarPrefetch(false, BoardAccounts) && !boardReads);
    assert(TabAvatarPrefetch(true, BoardAccounts));
    assert(requests == 1 && boardReads == 1 && uploads == 0 && TabAvatarTex(77) == -1);
    pending = false;
    clockAt += 99;
    assert(!TabAvatarPrefetch(true, BoardAccounts));
    clockAt += 1;
    assert(TabAvatarPrefetch(true, BoardAccounts));
    assert(requests == 2 && uploads == 1 && textureIds == 1 && TabAvatarTex(77) == 0);

    clockAt += 2000;
    assert(TabAvatarPrefetch(true, BoardAccounts));
    assert(uploads == 1 && requests == 3);
    loading = true;
    ++epoch;
    assert(TabAvatarTex(77) == -1);
    TabAvatarUploadTick(2);
    assert(uploads == 1);
    loading = false;
    TabAvatarUploadTick(2);
    assert(uploads == 2 && textureIds == 1 && TabAvatarTex(77) == 0);

    currentImage = 0;
    clockAt += 2000;
    assert(TabAvatarPrefetch(true, BoardAccounts));
    assert(uploads == 2 && TabAvatarTex(77) == 0);
    currentImage = 92;
    boardCount = 12;
    int beforeRequests = requests;
    int beforeUploads = uploads;
    clockAt += 100;
    assert(TabAvatarPrefetch(true, BoardAccounts));
    assert(requests == beforeRequests + 6 && uploads == beforeUploads + 2);
    assert(TabAvatarTex(77) == 0);
    // A recycled texture must not show the previous player's pixels while
    // a newly joined player's own RGBA is waiting for the upload budget.
    g_tbAv[0] = {};
    g_tbAv[0].acct = 999;
    g_tbAv[0].texPlus1 = 1;
    g_tbAv[0].state = kTabAvRgba;
    assert(TabAvatarTex(999) == -1);

    PlayerInfo player{};
    const uint32_t lateAccount = 241;
    memcpy(player.pad1 + 36, &lateAccount, sizeof(lateAccount));
    assert(TabAvatarPlayerAccount(player) == lateAccount);
    player.pad1[72] = 1;
    assert(TabAvatarPlayerAccount(player) == 0);

    const int previousBoardReads = boardReads, previousPlayerReads = playerReads;
    hudAccount = lateAccount;
    pending = true;
    clockAt += 100;
    assert(TabAvatarPrefetch(false, BoardAccounts, HudAccounts));
    assert(TabAvatarTex(hudAccount) == -1);
    pending = false;
    for (int i = 0; i < 3 && TabAvatarTex(hudAccount) < 0; ++i) {
        clockAt += 100;
        assert(TabAvatarPrefetch(false, BoardAccounts, HudAccounts));
    }
    assert(TabAvatarTex(hudAccount) >= 0);
    assert(boardReads == previousBoardReads && playerReads == previousPlayerReads);

    clockAt += 100;
    assert(TabAvatarPrefetch(false, BoardAccounts, nullptr, true));
    assert(TabAvatarStockPlayerTex(1) == TabAvatarTex(77) && TabAvatarStockPlayerTex(1) >= 0);
    assert(TabAvatarStockPlayerTex(0) == -1 && TabAvatarStockPlayerTex(33) == -1);
    liveHandle = 0x4001;
    assert(TabAvatarStockPlayerTex(1) == -1);
    liveBot = true;
    clockAt += 100;
    assert(TabAvatarPrefetch(false, BoardAccounts, nullptr, true));
    assert(TabAvatarStockPlayerTex(1) == -1);
    liveBot = false;
    clockAt += 100;
    assert(TabAvatarPrefetch(false, BoardAccounts, nullptr, true));
    assert(TabAvatarStockPlayerTex(1) >= 0);
    TabAvatarClearStockPlayers();
    assert(TabAvatarStockPlayerTex(1) == -1);
    assert(boardReads == previousBoardReads);
    puts("PASS avatar budgets, texture reuse, UI epoch, late joins and native HUD slot identity");
}
"""


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-tab-avatar-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", FIXTURE)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=CPP17, includes=[CORE], libs=[])
        check_fixture(exe)

if __name__ == "__main__":
    main()
