"""Compile the satellite HUD load finalizer and finale lifecycle with their real fields."""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


def read(path):
    return (CORE / path).read_text(encoding="utf-8-sig")


def fixture():
    satellite = read("settings/skeeto_satellite_hud_settings.cpp")
    notice = read("settings/skeeto_notice_hud_settings.cpp")
    finale = read("hud/world/skeeto_finale_rescue_hud.cpp")
    menu = read("menu/pages/skeeto_world_notice_menu.cpp")
    rows = read("menu/pages/skeeto_world_notice_menu.h")
    adren = read("hud/satellite/skeeto_adren_shove_hud.cpp")
    haz = read("hud/satellite/skeeto_haz_hud.cpp")
    revive = read("hud/satellite/skeeto_revive_hud.cpp")
    fire = read("hud/satellite/skeeto_fire_gate_hud.cpp")
    # Preserve registration order, including the old enable alias.
    fields = [line for line in (satellite + "\n" + notice).splitlines()
              if re.match(r'\s*SkeetoField\("(?:revivehud|adrenhud|shovehud|firegatehud|hazhud|haz_|finale|client_finale)', line)]
    globals_ = [line for source in (revive, adren, haz, fire) for line in source.splitlines()
                if re.match(r"^(?:bool|int) g_(?:opt|revHud|adrenHud|shoveHud|hazHud|fireGateHud)", line)]
    return "\n".join([
        STUBS,
        *globals_,
        *[block(source, rf"^void Clamp{name}Hud\(")
          for name, source in (("Revive", revive), ("Adren", adren), ("Shove", adren), ("Haz", haz), ("FireGate", fire))],
        haz[haz.index("static constexpr int kHazZoneMax"):haz.index("float GroundDuration(")] + "}",
        block(haz, r"^void HazHudClearZones\("),
        next(line for line in adren.splitlines() if line.startswith("static bool g_adrenRefresh ")),
        block(adren, r"^void AdrenHudOnLocalUsed\("),
        finale[finale.index("static constexpr int kFinaleTankNodeMax"):finale.index("static void FinaleHudEnsureFonts")],
        finale[finale.index("void FinaleRescueHudClear()"):finale.index("void FinaleRescueHudPaint()")],
        "static std::wstring clockText(bool fake) {",
        finale[finale.index("const int elapsedSec ="):finale.index("wchar_t status[")],
        "return num; }",
        rows[rows.index("enum class PosScaleHudMenuAction"):rows.index("#endif", rows.index("enum class PosScaleHudMenuAction"))],
        block(rows, r"^inline constexpr PosScaleHudMenuItem kFinaleHudMenuItems") + ";",
        block(menu, r"^bool FinaleHudMenuKey\("),
        block(menu, r"^bool FinaleHudMenuAdjust\("),
        satellite[satellite.index("static bool g_satHadRevLayoutFont"):satellite.index("static void SatelliteHudSettingsReset()")],
        "static const SkeetoSettingsField fields[] = {", *fields, "};",
        TEST,
    ])


STUBS = r'''
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <string>
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_satellite_hud_settings.h"
#include "hud/world/skeeto_finale_rescue_hud.h"
#include "hud/satellite/skeeto_shove_hud_skin.h"
#include "hud/satellite/skeeto_adren_shove_hud.h"
#include "hud/satellite/skeeto_haz_hud.h"
#include "hud/satellite/skeeto_revive_hud.h"
#include "hud/satellite/skeeto_fire_gate_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
bool fontHeld;
#define GetAsyncKeyState(key) (fontHeld && (key) == VK_SHIFT ? 0x8000 : 0)
#include "menu/shell/skeeto_menu_page.h"
#undef GetAsyncKeyState
#include "shared/skeeto_bounded_step.h"
bool g_optHudResolutionScale, enabled;
int g_menuPage = kMenuPageFinaleHud, g_menuSub, saves;
DWORD tick = 100;
#define GetTickCount() tick
bool SkeetoFeaturesOn() { return enabled; }
char lastEvent[128];
void Log(const char* format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(lastEvent, sizeof(lastEvent), format, args);
    va_end(args);
}
void EngClientCmd(const char*) {}
void MenuNavigate(int) {}
bool MenuSelectChoice(int) { return true; }
void SaveSettings() { ++saves; }
void RequestDeferredSettingsSave(std::uint32_t) { assert(false); }
bool SurfGetScreenSize(int*, int*) { assert(false); return false; }
'''

TEST = r'''
std::string snapshot() {
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(), out.Size()};
}
void load(const std::string& input) {
    SkeetoSettingsResetAll();
    SatelliteHudSettingsLoadBegin();
    size_t pos = 0;
    while (pos < input.size()) {
        const auto end = input.find('\n', pos);
        SkeetoSettingsLoadLine(input.substr(pos, end - pos).c_str());
        if (end == std::string::npos) break;
        pos = end + 1;
    }
    SatelliteHudSettingsLoadEnd();
}
int main() {
    assert(SkeetoSettingsRegisterFields("hud", fields, nullptr, &FinaleRescueHudReset, true));
    const auto defaults = snapshot();
    load("adrenhud_font=28\nadrenhud_layout_font=18\nshovehud_font=14\nshovehud_scale=57\n"
         "revivehud_font=100\nrevivehud_scale=7\nhazhud_font=-1\nhazhud_scale=900\n"
         "firegatehud_size=12\nfiregatehud_side=-2\nfinalehud_layout_font=34\n"
         "finalehud_font=84\nfinalehud_align=99\nfinalehud_offset_x=-550\n"
         "finalehud_offset_y=1500\nfinalehud_scale=132\nclient_finale_rescue_hud=1");
    assert(g_adrenHudLayoutFont == 18 && g_shoveHudLayoutFont == 14 && g_shoveHudScale == 55);
    assert(g_revHudFont == 72 && g_revHudLayoutFont == 72 && g_revHudScale == 50);
    assert(g_hazHudLayoutFont == 10 && g_hazHudScale == 200);
    assert(g_fireGateHudSize == 36 && g_fireGateHudSide == 0);
    assert(g_finaleHudScale == 130 && g_finaleHudFont == 72 && g_finaleHudLayoutFont == 34);
    assert(g_finaleHudAlign == 5 && g_finaleHudOffX == -400 && g_finaleHudOffY == 600);
    const auto canonical = snapshot();
    assert(canonical.find("finale_rescue_hud=1\n") != std::string::npos);
    assert(canonical.find("client_finale_rescue_hud=") == std::string::npos);
    load(canonical);
    assert(snapshot() == canonical);
    load("adrenhud_font=16\nfinalehud_abs=1\nfinalehud_offset_x=-600\nfinalehud_offset_y=5200\n"
         "finalehud_font=16\nfinalehud_font=22");
    assert(g_adrenHudLayoutFont == 16 && g_finaleHudLayoutFont == 22);
    assert(g_finaleHudOffX == 0 && g_finaleHudOffY == 4320);
    load("");
    assert(snapshot() == defaults);

    FinaleRescueHudStart("disabled");
    assert(!FinaleRescueHudIsLive());
    assert(FinaleHudMenuKey(1) && g_optFinaleRescueHud);
    FinaleRescueHudStart("features-off");
    assert(!FinaleRescueHudIsLive());
    enabled = true;
    FinaleRescueHudStart("start");
    ++tick;
    FinaleRescueHudStart("duplicate");
    assert(FinaleRescueHudIsLive() && g_finaleRescueT0 == 100);
    for (int i = 0; i < 12; ++i) FinaleRescueHudOnTankSpawn();
    assert(g_finaleTankNodeCount == 8);
    FinaleRescueHudOnVehicleReady();
    g_finaleHudFontId = g_finaleHudFontSmId = 3;
    assert(FinaleHudMenuAdjust(1) && g_finaleHudScale == 105 && g_finaleHudFontId == 3);
    fontHeld = true;
    assert(FinaleHudMenuAdjust(-1) && g_finaleHudFont == 13);
    assert(!g_finaleHudFontId && !g_finaleHudFontSmId && g_finaleHudLayoutFont == 15);
    g_finaleHudAbs = true; g_finaleHudOffX = 99;
    assert(FinaleHudMenuKey(3) && !g_finaleHudAbs && !g_finaleHudOffX && g_finaleHudOffY == 34);
    assert(FinaleRescueHudIsLive() && g_finaleRescueVehicleReady);
    assert(FinaleHudMenuKey(1) && !FinaleRescueHudIsLive() && !g_finaleTankNodeCount);
    assert(!g_finaleRescueVehicleReady && !g_finaleRescueT0 && saves == 5);
    assert(clockText(true) == L"02:35");
    assert(FinaleHudMenuKey(1) && g_optFinaleRescueHud);
    for (DWORD start : {0ul, 100ul, 0xfffffff0ul}) {
        tick = start;
        FinaleRescueHudStart("start");
        assert(clockText(false) == L"00:00");
        tick += 2016;
        assert(clockText(false) == L"00:02");
        FinaleRescueHudOnTankSpawn();
        assert(std::string(lastEvent) == "finale rescue tank node=1 elapsed=2s");
        tick += 60000;
        FinaleRescueHudOnVehicleReady();
        assert(std::string(lastEvent) == "finale rescue vehicle_ready elapsed=62s");
        tick += 1000;
        assert(clockText(false) == L"01:03");
        FinaleRescueHudClear();
    }
    AdrenHudOnLocalUsed();
    assert(g_adrenRefresh);
    g_hazZones[7].type = 2; g_groundHazards[0].visible = true;
    g_groundCursor = 8; g_groundScanAt = 100;
    HazHudClearZones();
    assert(!g_hazZones[7].type && !g_groundHazards[0].visible && g_groundCursor == 1 && !g_groundScanAt);
}
'''


def compile_fixture(work, source):
    exe = work / "hud.exe"
    compile_cpp([write_cpp(work / "hud.cpp", source), CORE / "hud/shared/skeeto_hud_layout.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp", CORE / "settings/skeeto_settings_fields.cpp"],
                exe, flags=CPP17, includes=[CORE])
    return exe


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="skeeto-finale-") as temp:
        check_fixture(compile_fixture(Path(temp), fixture()))
    print("Satellite HUD fields, rescue menu, events and resets passed")
