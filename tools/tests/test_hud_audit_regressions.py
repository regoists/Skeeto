"""Team HUD reset bounds, mate-alert identity and survivor world-mark caching."""
from __future__ import annotations

import re
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from skeeto_core_paths import locate
from test_support.harness import block, compile_run, required_match

HUD_H = locate("skeeto_team_roster.h").read_text(encoding="utf-8-sig")
TEAM = locate("skeeto_team_hud.cpp").read_text(encoding="utf-8-sig")
ALERT = locate("skeeto_mate_alert.cpp").read_text(encoding="utf-8-sig")


def constant(name: str) -> str:
    return required_match(HUD_H, rf"^constexpr int {name} = \d+;", label="skeeto_team_roster.h")


def production_unit(name: str) -> str:
    """The whole production TU, with its includes replaced by the fixture stubs."""
    return re.sub(r"^#include[^\n]*\n", "", locate(name).read_text(encoding="utf-8-sig"), flags=re.M)


RESET = r"""
#include <cassert>
%CONSTANTS%
// Guard words directly after each array catch a loop that runs past the card count.
struct Guarded { int x[kTeamHudCardMax]; int xGuard[16]; int y[kTeamHudCardMax]; int yGuard[16]; } g;
static int (&g_teamHudX)[kTeamHudCardMax] = g.x;
static int (&g_teamHudY)[kTeamHudCardMax] = g.y;
int g_selfHudX, g_selfHudY, g_teamHudScale = 100;
void TeamHudCardWH(int* w, int* h) { *w = 368; *h = 96; }
void TeamHudCardWHAtScale(int* w, int* h, int) { *w = 440; *h = 115; }
int TeamHudPx(int v) { return v; }
%BODY%
int main() {
    TeamHudResetPos();
    for (int v : g.xGuard) assert(v == 0);
    for (int v : g.yGuard) assert(v == 0);
    for (int i = 0; i < kTeamHudCardMax; ++i) {
        assert(g.x[i] == (i < 4 ? 16 : 392));
        assert(g.y[i] == 16 + (i % 4) * 108);
    }
}
"""

ALERTS = r"""
#include <Windows.h>
#include <cassert>
#include <cstring>
#include <cwchar>
%CONSTANTS%
struct TeamHudSlot { bool present, isLocal, dead, incap, third; int ent, userid, hp; wchar_t name[24]; };
TeamHudSlot g_teamHudSlots[kTeamHudMax]{};
bool g_optMateLastLife = true, g_optMateLowHp = true;
static DWORD fakeNow = 1000;
#define GetTickCount() fakeNow
static constexpr int kMateLast = 0, kMateLow = 1, kMateSave = 2;
static int lows, lasts;
#include <atomic>
std::atomic_bool g_run{true};
bool g_optClientBotNames = true, g_optMateSave = true;
bool SkeetoFeaturesOn() { return true; }
struct PlayerInfo { int userid; bool bot; const char* name; };
PlayerInfo occupant{};
bool EngPlayerInfo(int ent, PlayerInfo* out) { assert(ent == 2); *out = occupant; return occupant.userid > 0; }
bool PlayerInfoIsBot(const PlayerInfo& info) { return info.bot; }
void KillFeedCopyUtf8(wchar_t* dst, int n, const char* text) { swprintf_s(dst, n, L"%hs", text); }
int saves, botUid;
wchar_t rescueName[24];
static void MateAlertPush(int kind, const wchar_t* name, int uid = 0) {
    if (kind == kMateLow) ++lows;
    else if (kind == kMateLast) ++lasts;
    else { assert(kind == kMateSave); ++saves; botUid = uid; wcscpy_s(rescueName, name); }
}
%STATE%
%SAMPLE%
%RESCUE%
static TeamHudSlot Mate(int ent, int userid, int hp, bool third = false) {
    TeamHudSlot s{}; s.present = true; s.ent = ent; s.userid = userid; s.hp = hp; s.third = third;
    wcscpy_s(s.name, L"mate"); return s;
}
static void Run(DWORD ms) { fakeNow += ms; MateAlertSample(); }
int main() {
    g_teamHudSlots[0] = Mate(2, 20, 100);
    occupant = {20, true, "Coach"};
    MateAlertOnRescue(2);
    assert(saves == 1 && !botUid && !wcscmp(rescueName, L"mate"));
    occupant = {21, false, "Alice"};
    MateAlertOnRescue(2); MateAlertOnRescue(2);
    assert(saves == 2 && !botUid && !wcscmp(rescueName, L"Alice"));
    occupant = {22, true, "Rochelle"};
    MateAlertOnRescue(2);
    assert(saves == 3 && botUid == 22 && !wcscmp(rescueName, L"Rochelle"));
    g_teamHudSlots[1] = Mate(3, 30, 20);
    Run(0); Run(10000);
    assert(lows == 1);
    // Slot 0 leaves and the roster compacts: the same teammate must stay announced.
    g_teamHudSlots[0] = g_teamHudSlots[1]; g_teamHudSlots[1] = {};
    Run(100); Run(11000);
    assert(lows == 1);
    // A missing userid for one sample must not forget the teammate either.
    g_teamHudSlots[0].userid = 0; Run(100);
    g_teamHudSlots[0].userid = 30; Run(11000);
    assert(lows == 1);
    // A different player on the same entity index is a new identity.
    g_teamHudSlots[0] = Mate(3, 31, 20); Run(100); Run(10000);
    assert(lows == 2);
    // Recovering re-arms the alert.
    g_teamHudSlots[0].hp = 80; Run(100); g_teamHudSlots[0].hp = 20; Run(100); Run(10000);
    assert(lows == 3);
    // Last life fires once on the transition, even while cards move.
    g_teamHudSlots[0] = Mate(4, 40, 100); Run(100);
    g_teamHudSlots[1] = Mate(4, 40, 100, true); g_teamHudSlots[0] = Mate(1, 10, 100); Run(100);
    assert(lasts == 1);
    g_teamHudSlots[0] = g_teamHudSlots[1]; g_teamHudSlots[1] = {}; Run(100);
    assert(lasts == 1);
}
"""

STUBS = r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cwchar>
static DWORD fakeNow = 1000;
#define GetTickCount() fakeNow
static bool english;
enum class UiId { CorpseMarkText, DownedMarkText };
static const wchar_t* UiText(UiId, const wchar_t* zh) { return english ? L"%s down" : zh; }
struct PlayerInfo { char name[32]; };
struct ClientClass { const char* name; void* table; };
struct Pawn { int team = 2; uint8_t life = 0, incap = 0; int character = 0; };
static Pawn pawns[33];
static int g_offTeam = 1, g_offLifeState = 2, g_offSurvivorCharacter = 3, g_offIsIncapacitated = 4;
static int g_offOrigin = 5, g_offHanging = -1, g_offViewOffset = -1;
static void* g_engine = &pawns;
static int slotReads, nameReads, widthReads, fontEpoch = 1;
static char names[33][32];
static void* EntGet(int i) { if (i < 1 || i > 32) return nullptr; ++slotReads; return &pawns[i]; }
static bool EntRead(void* e, int off, int* out) {
    Pawn* p = (Pawn*)e; *out = off == g_offTeam ? p->team : p->character; return true;
}
static bool EntRead(void* e, int off, uint8_t* out) {
    Pawn* p = (Pawn*)e; *out = off == g_offLifeState ? p->life : p->incap; return true;
}
static bool EntRead(void*, int, float*) { return false; }
static bool EntReadBlock(void*, int, void* out, size_t n) { std::memset(out, 0, n); return true; }
static bool EntWrite(void*, int, int) { return true; }
static bool EntNetDormant(int) { return false; }
static int aliasEnt;
static bool BotNameCopyDisplay(int ent, const PlayerInfo&, wchar_t* out, int cap) {
    if (ent != aliasEnt) return false;
    wcscpy_s(out, cap, L"Custom");
    return true;
}
static bool EngPlayerInfo(int i, PlayerInfo* out) { ++nameReads; strcpy_s(out->name, names[i]); return true; }
static int EngLocal() { return 1; }
static bool EngInGame() { return true; }
static bool EngDrawingLoading() { return false; }
static int EntHighestIndex() { return 32; }
static bool HandleLookupUsable() { return true; }
static ClientClass* EntClientClass(int) { return nullptr; }
static int FindOffset(void*, const char*) { return -1; }
static void* EntFromHandleStrict(int) { return nullptr; }
static int CampaignOutlineHandle(void*) { return 0; }
static bool CampaignOutlineResolve() { return false; }
static int CampaignOutlineGlowTypeOffset() { return -1; }
static int CampaignOutlineGlowOffset() { return -1; }
static void CampaignOutlineWriteColor(void*, int) {}
static void CampaignOutlineInvokeSetGlowType(void*, int) {}
static bool MenuEnsureSurf() { return true; }
static bool SurfGetScreenSize(int* w, int* h) { *w = 1920; *h = 1080; return true; }
static unsigned long SurfAcquireWorldNamesFont(int, int* px) { *px = 18; return 7; }
static int SurfUiFontEpoch() { return fontEpoch; }
static int SurfTextWFont(unsigned long, const wchar_t* t) { ++widthReads; return (int)wcslen(t) * 10; }
static void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) {}
bool g_optWorldHudPerspective = false;
WORLD_HUD_SCALE_HEADER
bool WorldHudProject(const float*, float* x, float* y, int, int, WorldHudScale& scale) {
    *x = 900; *y = 500; scale.FromDepth(640); return true;
}
namespace survivor_mark_art {
MARK_LAYOUT
constexpr int Corpse = 0, Downed = 1;
struct Region { int w, h; };
struct Atlas { Region Select(int,float) const { return {}; } };
static const Atlas* Acquire(int) { return nullptr; }
static bool Blit(const Atlas&, Region, int,int,COLORREF,int) { return true; }
static int StackClearance() { return 40; }
}
static bool CorpseMarkEnabled() { return true; }
static bool DownedMarkEnabled() { return true; }
"""

CORPSE_CASES = r"""
static int Frame(DWORD ms) {
    fakeNow += ms; const int before = slotReads; CorpseMarkPump(true, 1); return slotReads - before;
}
int main() {
    float matrix[16]{};
    matrix[0] = matrix[5] = matrix[14] = 1.f;
    float point[] = {32.f, 0.f, 640.f};
    float x, y;
    WorldHudScale fixed;
    assert(ProjectWorldHudPoint(matrix, point, &x, &y, 1000, 600, &fixed));
    assert(fixed.Px(20) == 20);
    g_optWorldHudPerspective = true;
    WorldHudScale farScale;
    float x2, y2;
    assert(ProjectWorldHudPoint(matrix, point, &x2, &y2, 1000, 600, &farScale));
    assert(x == x2 && y == y2 && farScale.Px(-20) == -10 && farScale.NamePx(14) == 12);
    assert(farScale.Badge().Px(32) == 24 && fixed.Badge().Px(32) == 32);
    WorldHudScale nearScale;
    nearScale.FromDepth(160);
    assert(nearScale.Px(20) == 25);
    point[2] = -1;
    assert(!ProjectWorldHudPoint(matrix, point, &x, &y, 1000, 600, &nearScale));
    g_optWorldHudPerspective = false;
    // Nobody dead: after the first check, frames inside the interval cost only the local team read.
    Frame(0);
    for (int i = 0; i < 10; ++i) assert(Frame(10) == 1);
    assert(Frame(200) == 33);
    // A death event bypasses the throttle and starts discovery on the same frame.
    state.nextDiscover = fakeNow + 100000;
    CorpseMarkNoteDeath();
    Frame(1);
    assert(state.nextDiscover == fakeNow + kDiscoverMs);

    pawns[3].character = 2; strcpy_s(names[3], "Coach");
    Mark mark{}; mark.character = 2;
    RefreshText(mark);
    assert(nameReads == 1 && wcsstr(mark.text, L"Coach"));
    for (int i = 0; i < 50; ++i) { fakeNow += 10; RefreshText(mark); }
    assert(nameReads == 1);
    strcpy_s(names[3], "Renamed"); fakeNow += kNameRefreshMs; RefreshText(mark);
    assert(nameReads == 2 && wcsstr(mark.text, L"Renamed"));
    english = true; RefreshText(mark);
    assert(nameReads == 3 && wcsstr(mark.text, L"down"));
    aliasEnt = 3; fakeNow += kNameRefreshMs; RefreshText(mark);
    assert(wcsstr(mark.text, L"Custom"));
    mark.character = 4; RefreshText(mark);
    assert(wcsstr(mark.text, L"Bill"));

    state.active = true; state.count = 1; state.marks[0] = mark;
    CorpseMarkPaint(); CorpseMarkPaint();
    assert(widthReads == 1);
    ++fontEpoch; CorpseMarkPaint();
    assert(widthReads == 2);
}
"""

DOWNED_CASES = r"""
int main() {
    survivor_mark_art::Placed p[] = {{0, 2, 20, 22}, {0, 25, 20, 45}};
    assert(StackTop(p, 2, 0, -50, 20, 20, 160) == 48);
    assert(StackTop(p, 2, 24, -50, 20, 20, 160) == 2);
    assert(StackTop(p + 1, 1, 0, 26, 20, 20, 160) == 2);
    pawns[2].incap = 1; strcpy_s(names[2], "Ellis");
    DownedMarkPaint(); DownedMarkPaint(); DownedMarkPaint();
    assert(widthReads == 1);
    strcpy_s(names[2], "Zoey"); DownedMarkPaint(); DownedMarkPaint();
    assert(widthReads == 2);
    english = true; DownedMarkPaint(); DownedMarkPaint();
    assert(widthReads == 3);
    ++fontEpoch; DownedMarkPaint(); DownedMarkPaint();
    assert(widthReads == 4);
    pawns[5].incap = 1; strcpy_s(names[5], "Nick");
    DownedMarkPaint(); DownedMarkPaint();
    assert(widthReads == 5);
    aliasEnt = 2;
    wchar_t label[24]{};
    FillName(2, 0, label, 24);
    assert(!wcscmp(label, L"Custom"));
}
"""


if __name__ == "__main__":
    card = constant("kTeamHudCardMax")
    art = production_unit("skeeto_survivor_mark_art.h")
    STUBS = STUBS.replace("MARK_LAYOUT", block(art, "^struct Placed") + ";\n" + block(art, "^inline int StackTop"))
    cases = {
        "reset": RESET.replace("%CONSTANTS%", card + "\nconstexpr int kTeamHudScaleMax = 200;")
            .replace("%BODY%", block(TEAM, r"^void TeamHudResetPos\(")),
        "alerts": ALERTS.replace("%CONSTANTS%", constant("kTeamHudMax"))
            .replace("%STATE%", block(ALERT, r"^struct MateTrack") + ";\n"
                     + required_match(ALERT, r"^static MateTrack g_mateTrack\[[^\n]*;", label="mate alert"))
            .replace("%RESCUE%", block(ALERT, r"^void MateAlertOnRescue\("))
            .replace("%SAMPLE%", block(ALERT, r"^static void MateAlertSample\(")),
        "corpse": STUBS + production_unit("skeeto_corpse_mark.cpp") + CORPSE_CASES,
        "downed": STUBS + production_unit("skeeto_downed_mark.cpp") + DOWNED_CASES,
    }
    for name, source in cases.items():
        with tempfile.TemporaryDirectory(prefix=f"skeeto-hud-{name}-") as temp:
            compile_run(source.replace("WORLD_HUD_SCALE_HEADER", production_unit("skeeto_world_hud_scale.h")), Path(temp))
        print(f"PASS {name}")
