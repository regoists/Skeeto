"""Run the production TAB avatar cache with deterministic Steam and Surface fixtures."""
import os
from pathlib import Path
import subprocess
import tempfile

from test_chapstats_pages import ROOT


CORE = ROOT / "src/skeeto/core"
FIXTURE = r"""
#include "bus/skeeto_host.h"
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
static int requests = 0, uploads = 0, textureIds = 0, boardReads = 0, epoch = 1;
static bool pending = true, loading = false, inGame = true;
static int currentImage = 91;
static int boardCount = 1;

bool EngInGame() { return inGame; }
bool EngDrawingLoading() { return loading; }
bool EngPlayerInfo(int slot, PlayerInfo* info) {
    if (slot != 1) return false;
    uint32_t account = 77;
    memcpy(info->pad1 + 36, &account, sizeof(account));
    return true;
}

static int BoardAccounts(uint32_t* accounts, int capacity) {
    ++boardReads;
    assert(capacity >= boardCount);
    for (int i = 0; i < boardCount; ++i) accounts[i] = static_cast<uint32_t>(77 + i);
    return boardCount;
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
    puts("PASS avatar poll cadence, deduplication, delayed images, budgets and Surface epoch reupload");
}
"""


def main():
    vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    installation = subprocess.check_output(
        [str(vswhere), "-latest", "-products", "*", "-requires",
         "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
        text=True,
    ).strip()
    with tempfile.TemporaryDirectory(prefix="skeeto-tab-avatar-") as temp:
        folder = Path(temp)
        (folder / "fixture.cpp").write_text(FIXTURE, encoding="utf-8")
        (folder / "run.bat").write_text(
            f'@echo off\ncall "{installation}\\VC\\Auxiliary\\Build\\vcvarsall.bat" x86 >nul\n'
            f'cl /nologo /EHsc /std:c++17 /utf-8 /I"{CORE}" fixture.cpp /Fe:fixture.exe\n'
            'if errorlevel 1 exit /b 1\nfixture.exe\nexit /b %errorlevel%\n',
            encoding="utf-8",
        )
        subprocess.run(["cmd", "/d", "/c", "run.bat"], cwd=folder, check=True)


if __name__ == "__main__":
    main()
