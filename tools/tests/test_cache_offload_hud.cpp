// Exercise the real crash guard menu, cache HUD, placement and INI table.
// Engine, window input, process memory and worker samples stay isolated.
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "clientux/system/skeeto_crash_guard_runtime.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "menu/pages/skeeto_crash_guard_menu.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "platform/skeeto_cache_offload.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "settings/skeeto_client_visual_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"
#include <cassert>
#include <string>

static DWORD now = 10000, deadline;
static int saves, deferred, sounds, reclaim, report, queries, samples, fonts, plates, measurements, texts;
static bool preview, peer, modifier, fontFailure, available = true;
static int width = 1920, height = 1080, x, y, w, h;
static skeeto_cache::Snapshot sample;
bool g_cacheOffloadLaunch, g_optHudResolutionScale;
const bool& g_optClientNoModelDecals = false;
std::atomic_bool g_run{true};
void* g_engine = &now;
int g_menuPage = kMenuPageCacheOffload, g_menuSub;
DWORD TestTick() { return now; }
SHORT TestKey(int vk) { return modifier && vk == VK_SHIFT ? SHORT(0x8000) : 0; }
BOOL TestMemory(MEMORYSTATUSEX* mem) { mem->ullAvailVirtual = 1024ull << 20; return TRUE; }
void RequestDeferredSettingsSave(std::uint32_t when) { ++deferred; deadline = when; }
void SaveSettings() { ++saves; }
void EngClientCmd(const char* cmd) { assert(!strcmp(cmd, "play buttons/button14")); ++sounds; }
void ClientPerfResetSchedule() {}
void ClientPerfPump(bool) { assert(false); }
void ClientToggleNoModelDecals() { assert(false); }
void CrashGuardResetDecalSchedule() {}
void CrashGuardDescribeState(CrashGuardStatusText&) {}
void MemoryHudCancelAutoClear() { assert(false); }
void MemoryHudRequestManualClear() { assert(false); }
const wchar_t* CacheOffloadStateName(skeeto_cache::Status) { return L"state"; }
void CacheOffloadRequestReport() { ++report; }
namespace skeeto_cache {
Snapshot ReadSnapshot() { ++samples; return sample; }
void RequestReclaim() { ++reclaim; }
}
bool SkeetoFeaturesOn() { return true; }
bool EngInGame() { ++queries; return true; }
bool EngDrawingLoading() { return false; }
bool HudMenuPage(int) { return preview; }
bool HudWantsDraw(bool enabled, int page) { return enabled || HudMenuPage(page); }
bool HudLayoutPeer(bool enabled, int) { return enabled && peer; }
bool MenuEnsureSurf() { return available; }
bool SurfGetScreenSize(int* sw, int* sh) { *sw = width; *sh = height; return available; }
unsigned long HudAcquireLayoutFont(int px, SurfOwnedHudFont& slot, int weight) {
    ++fonts; assert(weight == 700); slot.linePx = px;
    return fontFailure ? 0 : px;
}
int SurfTextWFont(unsigned long font, const wchar_t* text) { ++measurements; return int(wcslen(text) * font / 2); }
void SurfTextAt(unsigned long, int, int, COLORREF, const wchar_t*) { ++texts; }
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) {}
void skfinish::Plate(int px, int py, int pw, int ph, COLORREF, int) {
    ++plates; x = px; y = py; w = pw; h = ph;
}
void MenuNavigate(int page, int sub, int, int) { g_menuPage = page; g_menuSub = sub; MenuClearChoice(); }
#include "cache_menu_choice.inc"

struct MenuChrome {};
static std::wstring rows;
int MenuDesignLineH() { return 20; }
int MenuHintGap() { return 5; }
int SurfWrapDesign(int y, COLORREF, const wchar_t*, int gap) { return y + gap + 20; }
void MenuPagePaint::Line(int, MenuRowStyle, const wchar_t* text, COLORREF) const { rows += text; }
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() {}
static void DrawMenu() {
    MenuChrome chrome;
    MenuPagePaint ui{chrome, false};
    rows.clear();
    CrashGuardHubMenuPaint(ui);
}
static std::string Snapshot() {
    static SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(), out.Size()};
}
static void Check(const char* text) { assert(Snapshot().find(text) != std::string::npos); }

int main() {
    SkeetoSettingsResetAll();
    const auto defaults = Snapshot();
    Check("cache_offload_enabled=0\ncache_offload_hud=0\ncache_offload_hud_font=16\n"
          "cache_offload_hud_scale=100\ncache_offload_hud_align=1\ncache_offload_hud_abs=0\n"
          "cache_offload_hud_x=24\ncache_offload_hud_y=168\n");
    preview = true;
    for (int digit : {4, 5, 6}) assert(CrashGuardHubMenuKey(digit));
    CacheOffloadHudPaint();
    assert(!queries && !samples && !fonts && !sounds && !deferred && !CacheHudMenuAdjust(1));
    assert(CrashGuardHubMenuKey(2) && !reclaim && !sounds);
    sample.coldItems = 2;
    assert(CrashGuardHubMenuKey(2) && reclaim == 1 && sounds == 1);
    sample.reclaiming = true;
    assert(CrashGuardHubMenuKey(2) && reclaim == 1 && sounds == 1);
    assert(CrashGuardHubMenuKey(3) && report == 1 && !saves && !deferred);
    assert(CrashGuardHubMenuKey(1) && deferred == 1 && deadline == now + 400);
    CacheOffloadHudPaint();
    assert(plates == 1 && texts == 16 && fonts == 1 && measurements == 17);
    assert(x == width - w - 24 && y == 168 && deferred == 2 && deadline == now + 800);
    preview = false;
    CacheOffloadHudPaint();
    assert(plates == 1 && !CacheOffloadHudWanted());
    assert(CrashGuardHubMenuKey(4));
    CacheOffloadHudPaint();
    assert(plates == 2 && fonts == 2);
    const int liveSamples = samples;
    now += 999; CacheOffloadHudPaint();
    assert(plates == 3 && samples == liveSamples);
    ++now; CacheOffloadHudPaint();
    assert(plates == 4 && samples == liveSamples + 1);
    CacheOffloadHudInvalidateFont();
    fontFailure = true; CacheOffloadHudPaint();
    fontFailure = false;
    now += 999; CacheOffloadHudPaint();
    assert(plates == 4 && samples == liveSamples + 2);
    ++now; CacheOffloadHudPaint();
    assert(plates == 5 && samples == liveSamples + 3);
    assert(CrashGuardHubMenuKey(5) && CacheHudMenuAdjust(1));
    modifier = true;
    assert(CacheHudMenuAdjust(1));
    Check("cache_offload_hud_font=18\ncache_offload_hud_scale=105\n");
    DrawMenu();
    assert(rows.find(L"105%") != rows.npos);
    assert(CrashGuardHubMenuKey(6));
    Check("cache_offload_hud_align=1\ncache_offload_hud_abs=0\ncache_offload_hud_x=24\ncache_offload_hud_y=168\n");
    CacheOffloadHudNudge(-32, 1);
    Check("cache_offload_hud_abs=1\ncache_offload_hud_x=1624\ncache_offload_hud_y=169\n");
    assert(!saves && deadline == now + 400);
    width = 640; height = 480;
    CacheOffloadHudPaint();
    assert(x == width - w && y + h <= height);
    Check("cache_offload_hud_x=1624\n");
    const int before = plates, tries = fonts;
    available = false;
    CacheOffloadHudPaint();
    assert(plates == before && fonts == tries);
    available = true;
    width = 80;
    CacheOffloadHudPaint();
    assert(plates == before && fonts > tries && fonts <= tries + 3);
    width = 640;
    CacheOffloadHudPaint();
    assert(plates == before + 1);
    peer = true;
    const int measured = measurements;
    CacheOffloadHudPaint();
    assert(plates == before + 2 && measurements > measured);
    assert(CrashGuardHubMenuKey(1) && !CacheHudMenuAdjust(-1));
    const int disabled = queries;
    CacheOffloadHudPaint();
    assert(queries == disabled && !saves);
    SkeetoSettingsResetAll();
    assert(defaults == Snapshot());
    SkeetoSettingsLoadLine("cache_offload_hud_font=1000");
    SkeetoSettingsLoadLine("cache_offload_hud_scale=103");
    SkeetoSettingsLoadLine("cache_offload_hud_align=-1");
    SkeetoSettingsLoadLine("cache_offload_hud_x=-5");
    SkeetoSettingsLoadLine("cache_offload_hud_y=900");
    ClampCacheOffloadHud();
    Check("cache_offload_hud_font=72\ncache_offload_hud_scale=105\ncache_offload_hud_align=0\n"
          "cache_offload_hud_abs=0\ncache_offload_hud_x=0\ncache_offload_hud_y=600\n");
    SkeetoSettingsLoadLine("cache_offload_hud_align=8");
    SkeetoSettingsLoadLine("cache_offload_hud_abs=1");
    SkeetoSettingsLoadLine("cache_offload_hud_x=9000");
    SkeetoSettingsLoadLine("cache_offload_hud_y=6000");
    ClampCacheOffloadHud();
    Check("cache_offload_hud_align=3\ncache_offload_hud_abs=1\ncache_offload_hud_x=7680\ncache_offload_hud_y=4320\n");
}
