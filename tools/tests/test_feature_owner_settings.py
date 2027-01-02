"""Exercise feature-owned HUD initialization and blood-splat lifecycle."""
import _fixture_paths
import re
from tempfile import TemporaryDirectory
from pathlib import Path

from test_support.harness import CORE, CPP17, compile_cpp, check_fixture, locate, require_block, write_cpp


def definitions(file, pattern, count):
    source = locate(file).read_text(encoding="utf-8-sig")
    lines = re.findall(pattern, source, re.MULTILINE)
    assert len(lines) == count, (file, lines)
    return "\n".join(lines)


def field_owner(file, prefix, table):
    """Compile the production field table behind the owner's old load/save names."""
    rows = require_block(locate(file), rf"^static const SkeetoSettingsField {table}\[\] = \{{") + ";"
    count = f"static_cast<int>(sizeof({table}) / sizeof({table}[0]))"
    return rows + f"""
static void {prefix}SettingsLoad(const char* k, const char* v) {{ SkeetoSettingsFieldsLoad({table}, {count}, k, v, false); }}
static void {prefix}SettingsSave(FILE* f) {{ WriteSettingFieldsForFixture(f, {table}, {count}); }}
static void {prefix}FieldsReset() {{ SkeetoSettingsFieldsReset({table}, {count}); }}
"""


def cache_hud(folder):
    inputs = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
    choice = inputs[inputs.index("static int g_menuChoiceDigit"):inputs.index("static bool MenuEatsButtonCode")]
    write_cpp(folder / "cache_menu_choice.inc", choice)
    write_cpp(folder / "cache_test_clock.h", """#include "test_support/hud_layout_clock.h"
SHORT TestKey(int);
BOOL TestMemory(MEMORYSTATUSEX*);
#define GetAsyncKeyState TestKey
#define GlobalMemoryStatusEx TestMemory
""")
    write_cpp(folder / "skeeto_version.generated.h", '#define SKEETO_VERSION_W L"TEST"\n')
    exe = folder / "cache_hud.exe"
    compile_cpp([Path(__file__).with_name("test_cache_offload_hud.cpp"),
                 CORE / "hud/satellite/skeeto_cache_offload_hud.cpp",
                 CORE / "settings/skeeto_perf_guard_settings.cpp",
                 CORE / "menu/pages/skeeto_crash_guard_menu.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "hud/shared/skeeto_hud_layout.cpp",
                 CORE / "shared/skeeto_ui_text.cpp"],
                exe, flags=("/O2", "/MT", *CPP17, "/FIcache_test_clock.h"), includes=[folder, CORE])
    check_fixture(exe)


def main():
    clock = locate("skeeto_clock_hud.cpp").read_text(encoding="utf-8-sig")
    netgraph = "skeeto_netgraph_hud.cpp"
    feedback = "skeeto_hit_feedback.cpp"
    parts = [r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include "settings/skeeto_settings_fields.cpp"
#include "settings/skeeto_settings_registry.cpp"
#include "shared/skeeto_bounded_step.h"
#include "hud/satellite/skeeto_clock_hud.h"
#include "test_support/settings_capture.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_settings_save_schedule.h"
bool g_optHudResolutionScale = false;
bool SurfGetScreenSize(int*, int*) { assert(false); return false; }
void RequestDeferredSettingsSave(std::uint32_t) { assert(false); }
static DWORD fakeNow = 1000;
static bool g_optBloodSplat = true, g_optSound = true, g_optFeedbackInterruptSound = false;
static bool featuresOn = true, inGame = true, loading = false;
static int emits = 0;
#define GetTickCount() fakeNow
static bool SkeetoFeaturesOn() { return featuresOn; }
static bool EngInGame() { return inGame; }
static bool EngDrawingLoading() { return loading; }
enum class SfxEmitBus { InterruptFeedback, ClientUx };
static void EngEmitLocalSfxBus(const char*, float, SfxEmitBus) { ++emits; }
""",
        clock[clock.index("static ClockHudSettings clockHud"):clock.index("void ClockNudgeScreen(")],
        clock[clock.index("static const SkeetoSettingsField kClockHudFields"):],
        definitions(netgraph, r"^(?:static )?(?:int|bool) g_(?:optNetGraphHud|netGraphHud(?:Detail|Align|Abs|OffX|OffY|Font|Scale|LayoutFont|Texture)) = [^;\n]+;", 10),
        definitions(feedback, r"^static std::atomic<unsigned> g_bloodSplat(?:Due|Cooldown)\{0\};", 2),
    ]
    # Some callers are above their implementations in production.
    parts.append("static void ClampNetGraphHud(); static void NetGraphHudClearSample() {}")
    for file, functions in (
        (netgraph, ("NetGraphSettingsLoadEnd", "ClampNetGraphHud")),
        (feedback, ("HitFeedbackToggleBloodSplat", "HitFeedbackBloodSplatReset",
                    "BloodSplatNoteHit", "HitFeedbackBloodSplatPaint")),
    ):
        parts.extend(require_block(locate(file), rf"^(?:static )?void {name}\(") for name in functions)
    parts.append(field_owner(netgraph, "NetGraph", "kNetgraphHudFields"))
    parts.append(require_block(locate(netgraph), r"^static void NetgraphHudSettingsReset\("))
    parts.append(r"""
int main() {
    assert(!g_clockHud.enabled && g_clockHud.font == 26 && g_clockHud.layoutFont == 26 && !g_clockHud.texture);
    SkeetoSettingsLoadLine("clock_texture=1");
    assert(g_clockHud.texture);
    static SkeetoSettingsSnapshot snapshot;
    assert(SkeetoSettingsSaveAll(snapshot));
    assert(strstr(snapshot.Data(), "clock_texture=1"));
    SkeetoSettingsResetAll();
    assert(!g_clockHud.texture);
    SkeetoSettingsLoadLine("clock_font=40");
    SkeetoSettingsLoadLine("clock_scale=103");
    ClockSettingsLoadEnd();
    assert(g_clockHud.layoutFont == 40 && g_clockHud.scale == 105);
    SkeetoSettingsResetAll();
    SkeetoSettingsLoadLine("clock_font=32");
    SkeetoSettingsLoadLine("clock_layout_font=999");
    ClockSettingsLoadEnd();
    assert(g_clockHud.font == 32 && g_clockHud.layoutFont == kHudFontMax);
    SkeetoSettingsResetAll();
    SkeetoSettingsLoadLine("clock_font=32");
    SkeetoSettingsLoadLine("clock_layout_font=invalid");
    SkeetoSettingsLoadLine("clock_scale=-500");
    SkeetoSettingsLoadLine("clock_abs=1");
    SkeetoSettingsLoadLine("clock_offset_x=900");
    ClockSettingsLoadEnd();
    assert(g_clockHud.layoutFont == 32 && g_clockHud.scale == kHudScaleMin);
    clockFonts = {2, 3, 32, 24};
    ClockHudApplyEdit(ClockHudEdit::ToggleTexture, 0);
    ClockHudApplyEdit(ClockHudEdit::AdjustFont, 1);
    assert(!clockFonts.time && !clockFonts.date && g_clockHud.font == 34 && g_clockHud.layoutFont == 32);
    ClockHudApplyEdit(ClockHudEdit::ResetPosition, 0);
    assert(!g_clockHud.absolute && g_clockHud.align == 1 && g_clockHud.x == 16 && g_clockHud.y == 16);
    assert(g_clockHud.texture && g_clockHud.font == 34 && g_clockHud.scale == kHudScaleMin);

    assert(!g_optNetGraphHud && g_netGraphHudFont == 18 && g_netGraphHudLayoutFont == 18);
    assert(!g_netGraphHudTexture);
    NetGraphSettingsLoad("netgraphhud_texture", "1");
    assert(g_netGraphHudTexture);
    FILE* saved = tmpfile();
    assert(saved);
    NetGraphSettingsSave(saved);
    rewind(saved);
    char ini[512]{};
    fread(ini, 1, sizeof(ini) - 1, saved);
    fclose(saved);
    assert(strstr(ini, "netgraphhud_texture=1"));
    NetGraphFieldsReset();
    NetgraphHudSettingsReset();
    assert(!g_netGraphHudTexture);
    NetGraphSettingsLoad("netgraphhud_font", "999");
    NetGraphSettingsLoadEnd();
    assert(g_netGraphHudFont == kHudFontMax && g_netGraphHudLayoutFont == kHudFontMax);

    BloodSplatNoteHit();
    const auto due = g_bloodSplatDue.load();
    const auto cooldown = g_bloodSplatCooldown.load();
    assert(due == 1000u + 200u + (1000u & 127u) && cooldown == 1250);
    HitFeedbackBloodSplatPaint();
    assert(emits == 0);
    HitFeedbackToggleBloodSplat();
    assert(!g_optBloodSplat && !g_bloodSplatDue.load() && g_bloodSplatCooldown.load() == cooldown);
    HitFeedbackToggleBloodSplat();
    assert(g_optBloodSplat && g_bloodSplatCooldown.load() == cooldown);
    BloodSplatNoteHit();
    assert(!g_bloodSplatDue.load());
    HitFeedbackBloodSplatReset();
    assert(!g_bloodSplatDue.load() && !g_bloodSplatCooldown.load());
    BloodSplatNoteHit();
    fakeNow = g_bloodSplatDue.load();
    g_optBloodSplat = false;
    HitFeedbackBloodSplatPaint();
    assert(!g_bloodSplatDue.load() && emits == 0);
    HitFeedbackBloodSplatReset();
    g_optBloodSplat = true;
    BloodSplatNoteHit();
    fakeNow = g_bloodSplatDue.load();
    HitFeedbackBloodSplatPaint();
    HitFeedbackBloodSplatPaint();
    assert(!g_bloodSplatDue.load() && emits == 1);
}
""")
    with TemporaryDirectory(prefix="skeeto-feature-owner-settings-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "case.cpp", "\n".join(parts))
        exe = folder / "case.exe"
        compile_cpp([cpp, CORE / "hud/shared/skeeto_hud_layout.cpp"], exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)
        cache_hud(folder)
    print("PASS feature-owned Clock, NetGraph, Cache Offload HUD and Blood Splat settings and lifecycle")


if __name__ == "__main__":
    main()
