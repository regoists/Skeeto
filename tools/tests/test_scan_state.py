"""Replay the real pulse pumps and HUD row selection against a bounded fake world."""
import _fixture_paths
import tempfile
from pathlib import Path

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


def read(path):
    return (CORE / path).read_text(encoding="utf-8-sig")


def menu_toggle(page, action):
    source = read(f"menu/pages/skeeto_{page}_scan_menu.cpp")
    case = f"case {action}MenuAction::Toggle:"
    start = source.index(case) + len(case)
    return f"void Toggle{action}() {{" + source[start:source.index("break;", start)] + "}"


def fixture():
    source = read("clientux/scan/skeeto_clientux_scan.cpp")
    options = read("settings/skeeto_scan_outline_settings.cpp")
    hud = read("hud/satellite/skeeto_supply_scan_hud.cpp")
    pieces = [
        HEAD,
        options[options.index("bool g_optCampaignTankPropOutline"):options.index("void ScanOutlineSettingsResetDefaults")],
        source[source.index("static constexpr int kSupplyScanGlowRange"):source.index("static int SupplyScanKindByClass")],
        ENGINE,
        block(source, r"^static bool ScanWorldReady\("),
        block(source, r"^static void SupplyScanDropSlot\("),
        block(source, r"^static void SupplyScanClear\("),
        block(source, r"^static void InteractScanClear\(bool restore\) \{"),
        block(source, r"^static void CampaignOutlineClear\("),
        source[source.index("void CampaignOutlinePump()"):source.index("if (!g_optCampaignTankPropOutline")] + "}",
        source[source.index("void InteractScanRequest()"):source.index("void CampaignOutlinePump()")],
        source[source.index("void SupplyScanRequest()"):source.index("void CampaignOutlineInvokeSetGlowType(")],
        block(read("bus/commands/skeeto_skcmd_nav.cpp"), r"^void SkCmd_SupplyScan\("),
        block(read("bus/commands/skeeto_skcmd_client.cpp"), r"^void SkCmd_InteractScan\("),
        menu_toggle("interact", "InteractScan"),
        menu_toggle("supply", "SupplyScan"),
        menu_toggle("supply", "SupplyScanHud"),
        hud[hud.index("void SupplyScanHudPaint()"):hud.index("if (shown <= 0)")],
        DRIVER,
    ]
    return "\n".join(pieces)


HEAD = r'''
#define NOMINMAX
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <type_traits>
#include "clientux/scan/skeeto_clientux_scan.h"
#include "clientux/scan/skeeto_alarm_car_glow.h"
#include "clientux/scan/skeeto_clientux_scan_kinds.h"
#include "clientux/scan/skeeto_scan_glow.h"
#include "clientux/scan/skeeto_outline_slots.h"

static_assert(std::is_same_v<decltype(g_supplyScanHud), const SupplyScanSummary&>);
static_assert(AlarmCarGlowNormRange(1250) == 1000 && AlarmCarGlowNormRange(1251) == 1500);
static_assert(AlarmCarGlowNormRange(999) == 1000 && AlarmCarGlowNormRange(3100) == 3000);
'''

ENGINE = r'''
DWORD nowMs = 1000;
#define GetTickCount() nowMs
DWORD SkeetoAnimationMs() { return nowMs; }
std::atomic<unsigned> g_campaignMapEpoch{0};
std::atomic_bool g_campaignRoundReset{false};
bool g_engine = true, loading = false, enabled = true, glow = true;
int g_campaignLaserModelKey, g_campaignOwnedCount, g_campaignSetGlowType;
int visits, reads, sounds, grids, restores, forgets;
int highest = 45, team = 2;
constexpr int g_offTeam = 1, g_offLifeState = 2, kInteractSkip = 0;
bool EngInGame() { ++visits; return true; }
bool EngDrawingLoading() { return loading; }
bool SkeetoFeaturesOn() { return enabled; }
bool HandleLookupUsable() { return true; }
bool CampaignOutlineResolve() { return true; }
void CampaignOutlineClearGroups(bool) {}
void AlarmCarGlowClear(bool) {}
int EngLocal() { return 1; }
struct ClientClass { const char* name = "item"; int index; } item;
ClientClass* EntClientClass(int id) { item.index = id; return &item; }
int EntHighestIndex() { return highest; }
int entities[2048];
void* EntGet(int index) { return &entities[index]; }
void* EntFromHandleStrict(int handle) { return EntGet(handle); }
int CampaignOutlineHandle(void* entity) { return int(static_cast<int*>(entity) - entities); }
template<typename T> bool EntRead(void*, int off, T* out) {
    ++reads;
    *out = T(off == g_offTeam ? team : 0);
    return true;
}
bool EntReadBlock(void*, int, void*, size_t) { return true; }
bool LocalEyePos(float*) { return true; }
int AcidOutlineColorRgb(int color) { return color; }
void InteractScanBind() { g_interactScanBound = true; }
int InteractScanKindOf(const char*) { return 1; }
bool InteractScanEligible(void*, ClientClass*, int) { return true; }
void SupplyScanBindClasses() {}
int SupplyScanGroupOf(ClientClass* cc) { return (cc->index - 33) % 13; }
int SupplyScanKindByWeaponId(int) { return -1; }
int SupplyScanMeleeKind(void*) { return -1; }
bool SupplyScanKindEnabled(int kind) { return kind >= 0; }
int SupplyScanWeaponOwnerOff(ClientClass*) { return -1; }
bool SupplyScanWorldItem(void*, int, int) { return true; }
namespace scan_glow {
    bool Prepare(uintptr_t) { return glow; }
    bool Acquire(CampaignOutlineSlot& slot, void*, int handle, int, int, int) {
        slot.handle = handle;
        return true;
    }
    bool Refresh(CampaignOutlineSlot&, void*, int, int) { return true; }
    void Release(CampaignOutlineSlot& slot, bool restore) {
        assert(slot.handle);
        slot = {};
        if (restore) ++restores; else ++forgets;
    }
}
enum class SfxEmitBus { ClientUx };
void EngEmitLocalSfxBus(const char*, float, SfxEmitBus) { ++sounds; }
void SupplyScanDrawGrid(void*, DWORD, DWORD, int) { ++grids; }
constexpr int kMenuPageSupplyScanHud = 1;
bool previewRequested, drew;
int shownRows, hiddenRows, displayedTotal, firstKind, lastKind;
bool HudMenuPage(int) { return previewRequested; }
bool HudLayoutPeer(bool, int) { return false; }
bool MenuEnsureSurf() { return true; }
void ClampSupplyScanHud() {}
'''

DRIVER = r'''
    assert(shown > 0 && shown <= kSupplyScanHudMaxRows);
    drew = true;
    shownRows = shown;
    hiddenRows = hidden;
    displayedTotal = total;
    firstKind = rows[0].kind;
    lastKind = rows[shown-1].kind;
}
void paint() {
    CampaignOutlinePump();
    InteractScanPump();
    SupplyScanPump();
    drew = false;
    SupplyScanHudPaint();
}
void request() { SkCmd_InteractScan(nullptr); SkCmd_SupplyScan(nullptr); }
void toggle() { ToggleInteractScan(); ToggleSupplyScan(); }
int main() {
    request(); paint();
    toggle(); paint();
    assert(!drew && !visits && !reads && !sounds && !grids);
    previewRequested = true;
    paint();
    assert(drew && shownRows == 3 && displayedTotal == 7 && lastKind == 2);
    previewRequested = false;
    g_campaignOriginOffset = 0;
    request(); request(); paint();
    assert(drew && shownRows == 12 && hiddenRows == 1 && displayedTotal == 13);
    assert(firstKind == 0 && lastKind == 11 && g_supplyScanOwned == 13 && g_interactScanSlots.Size() == 13);
    assert(sounds == 2 && grids == 2);
    ToggleSupplyScanHud();
    ToggleSupplyScanHud();
    assert(!g_supplyScanHud.live);
    nowMs += 749;
    request(); paint();
    assert(drew && displayedTotal == 13 && sounds == 2 && !restores);
    ++nowMs;
    highest = 33;
    request(); paint();
    // The 750 ms command cooldown just expired. Discovery still observes its
    // own 50 ms cadence from the previous Paint.
    assert(restores == 26 && sounds == 4 && !drew);
    nowMs += 49;
    paint();
    assert(drew && displayedTotal == 1 && !hiddenRows);
    toggle(); toggle(); request(); paint();
    assert(restores == 28 && !drew && !g_supplyScanOwned && !g_interactScanSlots.Size());
    nowMs += 750;
    paint();
    assert(!drew && sounds == 4);
    request(); paint();
    ++g_campaignMapEpoch;
    request(); paint();
    assert(!drew && forgets == 2 && restores == 28 && sounds == 6);
    for (int edge = 0; edge < 4; ++edge) {
        nowMs += 750;
        request(); paint();
        assert(drew);
        g_campaignRoundReset = edge == 0;
        enabled = edge != 1;
        team = edge == 2 ? 3 : 2;
        loading = edge == 3;
        paint();
        assert(!drew && !g_supplyScanOwned && !g_interactScanSlots.Size());
        enabled = true; team = 2; loading = false;
    }
    assert(restores == 34 && forgets == 4);
    glow = g_optSupplyScanFx = g_optSupplyScanSound = false;
    nowMs += 750;
    highest = 193;
    const int before = grids;
    request(); paint();
    assert(sounds == 14 && grids == before && !g_supplyScanOwned && displayedTotal == 160);
    nowMs += 50;
    paint();
    assert(displayedTotal == 161);
    nowMs += 2240;
    paint();
    assert(!drew);
    nowMs += 750;
    highest = 32;
    request(); paint();
    SupplyScanRecord(-1, 0); SupplyScanRecord(2048, 0);
    SupplyScanRecord(0, -1); SupplyScanRecord(0, kSupplyScanKindCount);
    assert(!g_supplyScanHud.kinds);
    for (int i = 0; i < 1001; ++i) SupplyScanRecord(i, 3);
    SupplyScanRecord(2047, 4); SupplyScanRecord(2047, 5);
    paint();
    assert(g_supplyScanHud.count[3] == 999 && g_supplyScanHud.kinds == 2 && displayedTotal == 1000);
}
'''


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="skeeto-scan-") as path:
        work = Path(path)
        exe = work / "scan.exe"
        compile_cpp([write_cpp(work / "scan.cpp", fixture()), CORE / "clientux/scan/skeeto_clientux_scan_kinds.cpp"],
                    exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)
    print("Scan pulse, release, summary, visibility and world boundaries passed")
