// Exercise real widget registration, scan, publication and drawing. No Steam
// module, real friends or game surface participate in this fixture.
#define NOMINMAX
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include "shared/skeeto_ui_text.cpp"
#include "ui_main/skeeto_mainui_layout.h"
#include "ui_main/skeeto_mainui_hits.h"
#include "ui_main/skeeto_mainui_paint_state.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "ui_main/skeeto_mainui_dispatch.h"
#include "ui_main/skeeto_mainui_services.h"
#include "ui_main/skeeto_mainui_skin.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_interfaces.h"

static DWORD clockMs = 100;
static int modules, contexts, counts, indices, games, names, images, uploads;
static int roster = 20;
static bool installed, withoutUtils;
enum class Failure { None, Context, Count, Index, MissingPortrait, PortraitException };
static Failure failure;
static int attempts[32];
static HMODULE Module(const wchar_t* name) {
    assert(!wcscmp(name, L"steam_api.dll"));
    ++modules;
    return installed ? (HMODULE)&modules : nullptr;
}
static FARPROC Lookup(HMODULE, const char*);
#define GetTickCount() clockMs
#define GetModuleHandleW Module
#define GetProcAddress Lookup
#include "ui_main/skeeto_mainui_widgets_pump.cpp"
#undef GetProcAddress
#undef GetModuleHandleW
#undef GetTickCount

static void* Friends() {
    ++contexts;
    return failure == Failure::Context ? nullptr : &contexts;
}
static void* User() { return &installed; }
static uint64_t SteamId(void* user) { assert(user == &installed); return 7; }
static void* Utils() { return &images; }
static int Count(void* f, int flags) {
    assert(f == &contexts && flags == 4);
    ++counts;
    return failure == Failure::Count ? -1 : roster;
}
static uint64_t Index(void* f, int i, int flags) {
    assert(f == &contexts && flags == 4 && i >= 0 && i < 4096);
    ++indices;
    if (failure == Failure::Index) RaiseException(0xe8000001, 0, 0, nullptr);
    return i == 1 ? 0 : i + 1;
}
static bool Game(void* f, uint64_t sid, MainUiFriendGame* game) {
    assert(f == &contexts && sid);
    ++games;
    game->game = 0x1000000u | (sid == 3 ? 620u : 550u);
    return sid != 4;
}
static const char* Name(void* f, uint64_t sid) {
    assert(f == &contexts);
    ++names;
    static char name[32];
    sprintf_s(name, "Friend\t%llu", sid);
    return sid == 5 ? nullptr : name;
}
static int Avatar(void* f, uint64_t sid) {
    assert(f == &contexts);
    ++images;
    assert(sid < _countof(attempts));
    ++attempts[sid];
    if (sid == 1 && failure == Failure::MissingPortrait) return 0;
    if (sid == 1 && failure == Failure::PortraitException) RaiseException(0xe8000002, 0, 0, nullptr);
    return int(sid);
}
static bool Size(void* utils, int image, uint32_t* w, uint32_t* h) {
    assert(utils == &images && image > 0);
    *w = *h = 2;
    return true;
}
static bool Rgba(void* utils, int image, unsigned char* pixels, int bytes) {
    assert(utils == &images && image > 0 && bytes == 16);
    memset(pixels, image, bytes);
    return true;
}
static FARPROC Lookup(HMODULE api, const char* symbol) {
    assert(api == (HMODULE)&modules);
    if (!strcmp(symbol, "SteamAPI_SteamFriends_v017")) return (FARPROC)Friends;
    if (!strcmp(symbol, "SteamAPI_SteamUtils_v010")) return withoutUtils ? nullptr : (FARPROC)Utils;
    if (!strcmp(symbol, "SteamAPI_SteamUser_v021")) return (FARPROC)User;
    if (!strcmp(symbol, "SteamAPI_ISteamUser_GetSteamID")) return (FARPROC)SteamId;
    if (!strcmp(symbol, "SteamAPI_ISteamFriends_GetFriendCount")) return (FARPROC)Count;
    if (!strcmp(symbol, "SteamAPI_ISteamFriends_GetFriendByIndex")) return (FARPROC)Index;
    if (!strcmp(symbol, "SteamAPI_ISteamFriends_GetFriendGamePlayed")) return (FARPROC)Game;
    if (!strcmp(symbol, "SteamAPI_ISteamFriends_GetFriendPersonaName")) return (FARPROC)Name;
    if (!strcmp(symbol, "SteamAPI_ISteamFriends_GetSmallFriendAvatar")) return (FARPROC)Avatar;
    if (!strcmp(symbol, "SteamAPI_ISteamUtils_GetImageSize")) return (FARPROC)Size;
    if (!strcmp(symbol, "SteamAPI_ISteamUtils_GetImageRGBA")) return (FARPROC)Rgba;
    return nullptr;
}

char g_mainUiAvatarUri[kMainUiAvatarUriChars]{};
std::atomic_bool g_mainUiInputReady{true}, g_mainUiUnderlay{false};
int g_mainUiPressed = -1, g_mainUiFocus = -1;
int g_mainUiSw = 1360, g_mainUiSh = 768, g_mainUiPanel, g_mainUiFlyout = -1;
const MainUiNotice& g_mainUiNotice = MainUiNoNotice;
int g_sktFontEpoch = 1, g_mainUiFontPx[4];
unsigned long g_mainUiFonts[4];
bool g_mainUiShowHints, g_mainUiShowVersion, g_mainUiShowGameName, g_mainUiShowLogo;
bool g_mainUiShowAccentLine, g_mainUiTextAutoScale;
static MainUiHitList hits;
MainUiAppliedLayout g_mainUiAppliedLayout{};
static int textures;
void* g_surf = &textures;
static int __fastcall Create(void* s, void*, bool dynamic) {
    assert(s == g_surf && dynamic);
    return textures++;
}
void* VGet(void* s, int slot) {
    assert(s == g_surf);
    if (slot == kVmtSurfSetFontGlyphSet) return nullptr;
    assert(slot == kVmtSurfCreateNewTextureID);
    return (void*)Create;
}
bool IsExec(void* fn) { return fn != nullptr; }
void SurfSetTextureRGBA(int id, const unsigned char* pixels, int w, int h, int filter) {
    assert(id >= 0 && pixels && w == 2 && h == 2 && filter == 1);
    ++uploads;
}
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) {}
void SurfDrawTextured(int, int, int, int, int id) { assert(id >= 0 && id < textures); }
unsigned long SurfMakeGameFontRaw(int tall, int, int, const char*) { return tall; }
bool SurfApplyGlyphFace(void*, bool(__thiscall*)(void*, unsigned long, const char*, int, int, int, int, int, int, int),
                        unsigned long, int, int, int, const char*) { return false; }
namespace skmain {
bool Active() { return false; }
bool Masthead(Box, int) { return false; }
void Panel(Box) {}
COLORREF Accent() { return 0; }
}
static int lines;
static wchar_t title[128], status[128];
static void MainUiText(unsigned long, int, int, COLORREF, const wchar_t* text, int, unsigned = 0) {
    if (!lines) wcscpy_s(title, text);
    if (lines == 1) wcscpy_s(status, text);
    ++lines;
}
static COLORREF MainUiSlotColor(int) { return 0; }
static const wchar_t* MainUiNoticeText() { return L""; }
#define SKEETO_VERSION_W L"test"
#include "ui_main/skeeto_mainui_widgets.h"

static void Draw(bool registration = false) {
    lines = 0;
    if (registration) hits.Clear();
    auto& slot = g_mainUiAppliedLayout.slots[0];
    slot.id = 94;
    slot.action = 937;
    slot.parent = -1;
    slot.font = 1018;
    slot.visible = 1;
    g_mainUiAppliedLayout.count = 1;
    MainUiDrawFriends(slot, 40, 70, 280, 160, registration ? &hits : nullptr);
}

static void ScanAndDisplay() {
    const auto& list = g_mainUiFriends;
    Draw(true);
    assert(hits.count == 1 && !lines);
    g_mainUiUnderlay = true;
    Draw();
    g_mainUiUnderlay = false;
    g_mainUiInputReady = false;
    Draw();
    g_mainUiInputReady = true;
    g_mainUiPressed = 10000;
    Draw();
    assert(!modules && !contexts);
    g_mainUiPressed = -1;
    Draw();
    assert(modules == 1 && !contexts && !list.available);
    installed = true;
    clockMs += 29999;
    Draw();
    assert(modules == 1);
    ++clockMs;
    Draw();
    assert(modules == 2 && counts == 1 && indices == 16 && !list.count);
    const unsigned revision = list.revision;
    clockMs += 49;
    Draw();
    assert(indices == 16 && list.revision == revision);
    ++clockMs;
    Draw();
    assert(indices == 20 && games == 19 && names == 16 && images == 1 && uploads == 1);
    assert(list.revision == revision + 1 && list.available && list.total == 17 && list.count == 16);
    assert(!wcscmp(list.names[0], L"Friend 1") && !wcscmp(list.names[1], L"Steam 好友"));
    assert(wcsstr(title, L": 17") && lines == 7);
    const int before = contexts;
    Draw(true);
    assert(hits.count == 7 && !lines && contexts == before);
    for (int i = 0; i < hits.count; ++i) assert(MainUiFriendHitAllowed(hits.rows[i].action));
    const int first = hits.rows[2].action;
    MainUiFriendsNext(94);
    Draw(true);
    assert(hits.rows[2].action == first + 5 && contexts == before);

    roster = 5000;
    clockMs += 5000;
    for (int i = 1; i <= 256; ++i) {
        MainUiFriendsSample();
        assert(indices == 20 + 16 * i);
        if (i < 256) assert(list.total == 17 && list.revision == revision + 1);
        clockMs += 50;
    }
    assert(list.total == 4093 && list.count == 16 && names == 32 && list.revision == revision + 2);
    clockMs += 5000;
    MainUiFriendsSample();
    MainUiFriendsStop();
    MainUiFriendsStop();
    assert(!list.count && !list.total && list.revision == revision + 3);
    assert(!MainUiFriendHitAllowed(first) && MainUiFriendAvatar(0) == -1);
    roster = 0;
    Draw();
    assert(list.available && !list.count && !list.total && list.revision == revision + 4);
}

static void PortraitRecovery(Failure fault, DWORD cooldown) {
    MainUiFriendsStop();
    ++g_sktFontEpoch;
    roster = 7;  // Four visible friends: IDs 1, 5, 6, 7.
    failure = fault;
    memset(attempts, 0, sizeof(attempts));
    const DWORD start = clockMs;
    const int before = uploads;
    for (int i = 0; i <= 10; ++i) {
        clockMs = start + 100u * i;
        Draw();
    }
    assert(g_mainUiFriends.count == 4);
    assert(attempts[1] == 1 && attempts[5] == 1 && attempts[6] == 1 && attempts[7] == 1);
    assert(uploads == before + 3);
    failure = Failure::None;
    clockMs = start + cooldown - 1;
    Draw();
    assert(attempts[1] == 1);
    ++clockMs;
    Draw();
    assert(attempts[1] == 2 && uploads == before + 4);
    clockMs += 100;
}

static void ServiceRecovery(Failure fault, DWORD retry) {
    const auto& list = g_mainUiFriends;
    const auto prior = list.revision;
    clockMs += 5000;
    if (fault == Failure::Index) {
        roster = 40;
        Draw();
        assert(list.count == 4 && list.revision == prior); // Partial scan hidden.
        clockMs += 50;
    }
    failure = fault;
    const int before = images;
    Draw();
    assert(!list.count && !list.total && !list.available && list.revision == prior + 1);
    assert(wcsstr(title, L": 0") && !wcscmp(status, L"Steam 好友状态暂不可用"));
    Draw(true);
    assert(hits.count == 1 && !MainUiFriendHitAllowed(10000 + 94 * 32));
    const int calls = contexts;
    failure = Failure::None;
    roster = 7;
    clockMs += retry - 1;
    Draw();
    assert(contexts == calls && !list.count && images == before);
    ++clockMs;
    Draw();
    assert(list.count == 4 && list.total == 4 && list.available && list.revision == prior + 2);
}

static void ClockBoundaries() {
    MainUiFriendsStop();
    const int before = contexts;
    g_mainUiInputReady = false;
    Draw();
    assert(contexts == before && !g_mainUiFriends.available);
    g_mainUiInputReady = true;
    roster = 17;
    clockMs = 0;
    MainUiFriendsSample();
    MainUiFriendsSample();
    assert(contexts == before + 1 && !g_mainUiFriends.count);
    clockMs = 50;
    MainUiFriendsSample();
    assert(g_mainUiFriends.count == 14);
    MainUiFriendsStop();
    ++g_sktFontEpoch;
    const int portraits = images;
    clockMs = 0;
    roster = 7;
    Draw();
    assert(images == portraits + 1);
    clockMs = 99;
    Draw();
    assert(images == portraits + 1);
    clockMs = 100;
    Draw();
    assert(images == portraits + 2);
}

static void ReportIdentity() {
    const int before = images;
    MainUiCareerReport report{};
    strcpy_s(g_mainUiAvatarUri, "stale");
    MainUiFillReportIdentity(&report);
    assert(!strcmp(report.steamId, "7") && !strcmp(report.personaName, "Friend 7"));
    if (withoutUtils) {
        assert(images == before && !g_mainUiAvatarUri[0]);
    } else {
        assert(images == before + 1 && strstr(g_mainUiAvatarUri, "data:image/bmp;base64,") == g_mainUiAvatarUri);
    }
}

int main(int argc, char** argv) {
    if (argc > 1) {
        assert(!strcmp(argv[1], "without-utils"));
        installed = withoutUtils = true;
        ReportIdentity();
        return 0;
    }
    ScanAndDisplay();
    clockMs = 0x80000100u;
    PortraitRecovery(Failure::MissingPortrait, 2000u);
    PortraitRecovery(Failure::PortraitException, 30000u);
    ServiceRecovery(Failure::Context, 5000u);
    ServiceRecovery(Failure::Count, 5000u);
    ServiceRecovery(Failure::Index, 30000u);
    ClockBoundaries();
    ReportIdentity();
}
