"""Run the inventory HUD, settings, keys and layout against a bounded fake inventory."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, locate, write_cpp


def fixture():
    def read(name):
        return locate(name).read_text(encoding="utf-8-sig")

    settings = read("skeeto_satellite_hud_settings.cpp")
    menu = read("skeeto_hud_nest_menu.cpp")
    rows = read("skeeto_hud_nest_menu.h")
    start = rows.index("enum class PosScaleHudMenuAction")
    return "\n".join([
        PROVIDERS,
        block(read("skeeto_model_lookup.cpp"), r"^bool LocalIsSpectating\("),
        block(settings, r"^static void SatelliteHudSettingsReset\("),
        "static const SkeetoSettingsField fields[] = {",
        *[line for line in settings.splitlines() if 'SkeetoField("itemhud' in line], "};",
        rows[start:rows.index("#endif", start)],
        block(rows, r"^inline constexpr PosScaleHudMenuItem kItemHudMenuItems") + ";",
        block(menu, r"^bool ItemHudMenuKey\("),
        block(menu, r"^bool ItemHudMenuAdjust\("),
        CASES,
    ])


PROVIDERS = r'''
#include <cassert>
#include <cstdint>
#include <string>
#include "settings/skeeto_settings_registry.h"
#include "menu/shell/skeeto_menu_page.h"
#include "shared/skeeto_bounded_step.h"
#include "bus/skeeto_paint_pawn.h"
DWORD tick = 1000;
#define GetTickCount() tick
#include "hud/team/skeeto_survivor_gear.cpp"
#include "hud/shared/skeeto_hud_layout.cpp"
#include "hud/satellite/skeeto_item_hud.cpp"

struct Pawn { int handles[16]; };
Pawn pawn{{TW_Pipe,TW_Kit,TW_Adren}}, replacement{{TW_Bile,TW_Defib,TW_Pills}};
Pawn* current = &pawn;
PaintLocalPawn observed{{2},{0},{2},{0}};
const PaintLocalPawn& g_paintPawn = observed;
int g_offMyWeapons = offsetof(Pawn,handles), g_offActiveWeapon = -1, g_localUserId = 201;
int polls, lookups, probes;
int EngLocal() { ++polls; return observed.index; }
void* EntGet(int index) {
    if (index == observed.index) { ++lookups; return current; }
    return &pawn;
}
bool EntReadable(void* p) { return p != nullptr; }
void* EntNetworkable(int) { return &pawn; }
bool PtrCommitted(const void* p) { return !!p; }
int EntIndexFromHandle(int handle) { ++probes; return handle; }
const char* EntNetClassName(int) { return "weapon"; }
int WeaponKindAtEntity(int index, const char*) { return index; }
void ReadMeleeStem(int, char*, int, bool) { assert(false); }
void ReadWeaponAmmo(void*, int, int, int*, int*) { assert(false); }
int ListenReadPlayerReserveAmmo(int, int) { assert(false); return 0; }

bool preview, quiet, loading, features = true, surface = true;
std::atomic_bool g_run{true};
void* g_engine = &pawn;
bool EngInGame() { return true; }
bool EngDrawingLoading() { return loading; }
bool MenuEnsureSurf() { return surface; }
bool SkeetoFeaturesOn() { return features; }
bool IdleSwapHudQuietActive() { return quiet; }
bool HudMenuPage(int page) { return preview && page == kMenuPageItemHud; }
bool HudWantsDraw(bool on, int page) { return on || HudMenuPage(page); }
int g_menuPage = kMenuPageItemHud, g_menuSub, saved, moved;
bool g_optHudResolutionScale;
void EngClientCmd(const char*) {}
void MenuNavigate(int page) { g_menuPage = page; }
bool MenuSelectChoice(int digit) { return digit == 2; }
void SaveSettings() { ++saved; }
void Log(const char*, ...) {}
void RequestDeferredSettingsSave(std::uint32_t due) {
    assert(due == tick + 800 || due == tick + 400);
    ++moved;
}
void DamageSourceHudClear() {} void FriendlyFireHudClear() {}
void SiAggroHudClear() {} void WitchRageHudClear() {} void WitchHpHudClear() {}
void BossDmgBoardClear() {} void IgniteHudClear() {} void HazHudClearZones() {}

int screenW=1920, screenH=1080, plates, fills, icons[3], iconSize, left, top;
bool SurfGetScreenSize(int* w, int* h) { *w=screenW; *h=screenH; return screenW > 0; }
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) { ++fills; }
void skfinish::Plate(int x, int y, int w, int h, COLORREF color, int alpha) {
    assert(plates < 3 && w > h && (alpha == 66 || alpha == 102));
    if (!plates) { left=x; top=y; }
    ++plates;
}
void TeamHudDrawIconEx(int x, int y, int w, int h, int kind, const char* stem, bool dual, bool vanilla) {
    assert(plates && plates <= 3 && w == h && !stem && !dual && !vanilla);
    icons[plates-1] = kind;
    iconSize = w;
}
'''

CASES = r'''
std::string snapshot() {
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(),out.Size()};
}
void frame(int nade, int kit, int pills) {
    plates=fills=0;
    for (int& icon : icons) icon=TW_None;
    ItemHudPaint();
    assert(plates==3 && fills==6+!nade+!kit+!pills);
    assert(icons[0]==nade && icons[1]==kit && icons[2]==pills);
}
int main() {
    assert(SkeetoSettingsRegisterFields("hud", fields, nullptr, &SatelliteHudSettingsReset, true));
    const auto defaults = snapshot();
    assert(defaults=="itemhud=0\nitemhud_abs=0\nitemhud_align=4\nitemhud_offset_x=150\nitemhud_offset_y=90\nitemhud_scale=100\n");
    ItemHudPaint();
    assert(!polls && !plates);
    assert(ItemHudMenuKey(1) && saved==1 && !ItemHudMenuKey(9));
    loading=true; ItemHudPaint(); loading=false;
    quiet=true; ItemHudPaint(); quiet=false;
    surface=false; ItemHudPaint(); surface=true;
    features=false; ItemHudPaint(); features=true;
    assert(!polls && !plates);
    frame(TW_Pipe,TW_Kit,TW_Adren);
    assert(left==1083 && top==96 && iconSize==30 && moved==1);
    for (int i=0;i<99;++i) { ++tick; frame(TW_Pipe,TW_Kit,TW_Adren); }
    assert(polls==1 && lookups==1 && probes==16);
    pawn.handles[1]=0; ++tick;
    frame(TW_Pipe,0,TW_Adren);
    assert(polls==2 && lookups==2 && probes==32);
    assert(ItemHudMenuKey(1) && saved==2);
    preview=true; frame(TW_Pipe,TW_Kit,TW_Adren);
    assert(polls==3 && probes==32);
    assert(ItemHudMenuKey(1) && ItemHudMenuKey(2) && ItemHudMenuAdjust(1));
    preview=false; frame(TW_Pipe,0,TW_Adren);
    assert(polls==3 && saved==4 && iconSize==32);
    ItemHudNudgeScreen(4,7); frame(TW_Pipe,0,TW_Adren);
    assert(left==1087 && top==103 && moved==2);
    assert(ItemHudMenuKey(3) && saved==5);
    assert(snapshot()=="itemhud=1\nitemhud_abs=0\nitemhud_align=4\nitemhud_offset_x=150\nitemhud_offset_y=90\nitemhud_scale=105\n");
    SkeetoSettingsResetAll();
    assert(snapshot()==defaults);
    for (auto line : {"itemhud=1","itemhud_abs=1","itemhud_align=9","itemhud_offset_x=-1",
                      "itemhud_offset_y=8000","itemhud_scale=300"}) SkeetoSettingsLoadLine(line);
    ClampItemHud();
    assert(snapshot()=="itemhud=1\nitemhud_abs=1\nitemhud_align=5\nitemhud_offset_x=0\nitemhud_offset_y=4320\nitemhud_scale=200\n");
    frame(TW_Pipe,0,TW_Adren);
    assert(polls==4 && probes==32 && left==0 && top==800 && iconSize==60);
    screenW=640; screenH=480; frame(TW_Pipe,0,TW_Adren);
    assert(top==200 && moved==2);
    tick+=100; current=nullptr; frame(0,0,0);
    assert(probes==32);
    tick+=100; current=&replacement; frame(TW_Bile,TW_Defib,TW_Pills);
    assert(probes==48);

    // Losing the sampled identity cannot extend the poll budget or revive its icons.
    ++tick; observed.observerMode=4; frame(0,0,0);
    ++tick; observed.observerMode=0; frame(0,0,0);
    tick+=98; frame(TW_Bile,TW_Defib,TW_Pills);
    ++tick; ++g_localUserId; current=&pawn; frame(0,0,0);
    tick+=99; frame(TW_Pipe,0,TW_Adren);
    ++tick; observed.index=3; current=&replacement; frame(0,0,0);
    tick+=99; frame(TW_Bile,TW_Defib,TW_Pills);
    ++tick; observed.team=3; frame(0,0,0);
    ++tick; observed.team=2; frame(0,0,0);
    assert(polls==9 && lookups==9 && probes==96);

    // The new world may reuse the same slot, user and entity address.
    tick+=98; frame(TW_Bile,TW_Defib,TW_Pills);
    ++tick; ResetSurvivorGear(); ItemHudClearSample();
    replacement.handles[1]=0; frame(TW_Bile,0,TW_Pills);
    assert(polls==11 && lookups==11 && probes==128);

    tick=0u-100u; frame(TW_Bile,0,TW_Pills);
    tick+=99; frame(TW_Bile,0,TW_Pills);
    ++tick; frame(TW_Bile,0,TW_Pills);
    frame(TW_Bile,0,TW_Pills);
    tick+=99; frame(TW_Bile,0,TW_Pills);
    assert(polls==13 && lookups==13 && probes==160);
    ++tick; frame(TW_Bile,0,TW_Pills);
    assert(polls==14 && lookups==14 && probes==176);
    assert(ItemHudMenuKey(0) && g_menuPage==kMenuPageCustomHudHub && saved==5);
}
'''


def compile_fixture(work, source):
    exe = work / "item.exe"
    compile_cpp([write_cpp(work / "item.cpp", source), CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp"], exe, flags=(*CPP17, "/O2"), includes=[CORE])
    return exe


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="skeeto-item-hud-") as temp:
        check_fixture(compile_fixture(Path(temp), fixture()))
    print("PASS item HUD inventory sampling, preview, layout and settings")
