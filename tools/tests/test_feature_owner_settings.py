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


def main():
    clock = "skeeto_clock_hud.cpp"
    netgraph = "skeeto_netgraph_hud.cpp"
    cache_hud = "skeeto_cache_offload_hud.cpp"
    feedback = "skeeto_hit_feedback.cpp"
    parts = [r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "settings/skeeto_settings_fields.cpp"
#include "test_support/settings_capture.h"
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
        definitions("skeeto_host.h", r"^constexpr int kHudFont(?:Min|Max) = .*;", 2),
        definitions("skeeto_host.h", r"^constexpr int kHudScale(?:Min|Max|Step) = .*;", 3),
        require_block(locate("skeeto_client_runtime.cpp"), r"^void HudClampFont\(int\* font\) \{"),
        require_block(locate("skeeto_surf_helpers.cpp"), r"^void ClampHudAbsCoord\("),
        require_block(locate("skeeto_surf_helpers.cpp"), r"^int HudClampScale\("),
        definitions(clock, r"^(?:static )?(?:int|bool) g_(?:optClock|clock(?:Align|Abs|OffX|OffY|Font|Scale|LayoutFont|HudSawLayoutFont|Texture)) = [^;\n]+;", 10),
        definitions(netgraph, r"^(?:int|bool) g_(?:optNetGraphHud|netGraphHud(?:Detail|Align|Abs|OffX|OffY|Font|Scale|LayoutFont|Texture)) = [^;\n]+;", 10),
        definitions(cache_hud, r"^(?:static )?(?:int|bool) g_(?:optCacheOffloadHud|cacheHud(?:Font|Abs|OffX|Dirty)) = [^;\n]+;", 5),
        definitions(feedback, r"^static std::atomic<unsigned> g_bloodSplat(?:Due|Cooldown)\{0\};", 2),
    ]
    # Some callers are above their implementations in production.
    parts.append("void ClampClockHud(); void ClampNetGraphHud(); static void NetGraphHudClearSample() {}")
    for file, functions in (
        (clock, ("ClockSettingsLoadBegin", "ClockSettingsLoadEnd", "ClampClockHud")),
        (netgraph, ("NetGraphSettingsLoadEnd", "ClampNetGraphHud")),
        (cache_hud, ("CacheOffloadHudInvalidateFont", "CacheOffloadHudResetSettings", "ClampCacheOffloadHud")),
        (feedback, ("HitFeedbackMenuOnBloodSplatDisabled", "HitFeedbackBloodSplatReset",
                    "BloodSplatNoteHit", "HitFeedbackBloodSplatPaint")),
    ):
        parts.extend(require_block(locate(file), rf"^(?:static )?void {name}\(") for name in functions)
    parts.append(field_owner(clock, "Clock", "kClockHudFields"))
    parts.append(field_owner(netgraph, "NetGraph", "kNetgraphHudFields"))
    parts.append(require_block(locate(netgraph), r"^static void NetgraphHudSettingsReset\("))
    parts.append(r"""
int main() {
    assert(!g_optClock && g_clockFont == 26 && g_clockLayoutFont == 26 && !g_clockTexture);
    ClockSettingsLoad("clock_texture", "1");
    assert(g_clockTexture);
    FILE* saved = tmpfile();
    assert(saved);
    ClockSettingsSave(saved);
    rewind(saved);
    char ini[512]{};
    fread(ini, 1, sizeof(ini) - 1, saved);
    fclose(saved);
    assert(strstr(ini, "clock_texture=1"));
    ClockFieldsReset();
    assert(!g_clockTexture);
    ClockSettingsLoadBegin();
    ClockSettingsLoad("clock_font", "40");
    ClampClockHud();
    ClockSettingsLoadEnd();
    assert(g_clockLayoutFont == 40);
    ClockSettingsLoadBegin();
    ClockSettingsLoad("clock_font", "32");
    ClockSettingsLoad("clock_layout_font", "999");
    ClampClockHud();
    ClockSettingsLoadEnd();
    assert(g_clockFont == 32 && g_clockLayoutFont == kHudFontMax);
    ClockSettingsLoadBegin();
    ClockSettingsLoad("clock_layout_font", "invalid");
    ClampClockHud();
    ClockSettingsLoadEnd();
    assert(g_clockLayoutFont == 32); // a prior explicit key must not leak to the next load

    assert(!g_optNetGraphHud && g_netGraphHudFont == 18 && g_netGraphHudLayoutFont == 18);
    assert(!g_netGraphHudTexture);
    NetGraphSettingsLoad("netgraphhud_texture", "1");
    assert(g_netGraphHudTexture);
    saved = tmpfile();
    assert(saved);
    NetGraphSettingsSave(saved);
    rewind(saved);
    memset(ini, 0, sizeof(ini));
    fread(ini, 1, sizeof(ini) - 1, saved);
    fclose(saved);
    assert(strstr(ini, "netgraphhud_texture=1"));
    NetGraphFieldsReset();
    NetgraphHudSettingsReset();
    assert(!g_netGraphHudTexture);
    NetGraphSettingsLoad("netgraphhud_font", "999");
    NetGraphSettingsLoadEnd();
    assert(g_netGraphHudFont == kHudFontMax && g_netGraphHudLayoutFont == kHudFontMax);

    assert(!g_optCacheOffloadHud && g_cacheHudDirty && g_cacheHudFont == 16
           && g_cacheHudScale == 100 && g_cacheHudAlign == 1 && !g_cacheHudAbs
           && g_cacheHudOffX == 24 && g_cacheHudOffY == 168);
    g_cacheHudDirty = false;
    g_cacheHudAlign = -1; g_cacheHudFont = 1000; g_cacheHudScale = 103;
    g_cacheHudOffX = -5; g_cacheHudOffY = 900;
    ClampCacheOffloadHud();
    assert(g_cacheHudAlign == 0 && g_cacheHudFont == kHudFontMax && g_cacheHudScale == 105
           && g_cacheHudOffX == 0 && g_cacheHudOffY == 600 && !g_cacheHudDirty);
    g_cacheHudAlign = 8; g_cacheHudAbs = true;
    g_cacheHudOffX = 9000; g_cacheHudOffY = 6000;
    ClampCacheOffloadHud();
    assert(g_cacheHudAlign == 3 && g_cacheHudOffX == 7680 && g_cacheHudOffY == 4320);
    g_optCacheOffloadHud = true;
    CacheOffloadHudResetSettings();
    assert(!g_optCacheOffloadHud && g_cacheHudDirty && g_cacheHudFont == 16
           && g_cacheHudScale == 100 && g_cacheHudAlign == 1 && !g_cacheHudAbs
           && g_cacheHudOffX == 24 && g_cacheHudOffY == 168);

    BloodSplatNoteHit();
    const auto due = g_bloodSplatDue.load();
    const auto cooldown = g_bloodSplatCooldown.load();
    assert(due == 1000u + 200u + (1000u & 127u) && cooldown == 1250);
    HitFeedbackBloodSplatPaint();
    assert(emits == 0);
    HitFeedbackMenuOnBloodSplatDisabled();
    assert(!g_bloodSplatDue.load() && g_bloodSplatCooldown.load() == cooldown);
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
        compile_cpp([cpp], exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)
    print("PASS feature-owned Clock, NetGraph, Cache Offload HUD and Blood Splat settings and lifecycle")


if __name__ == "__main__":
    main()
