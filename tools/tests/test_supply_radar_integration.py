"""Supply radar wiring checks; no game, DLL build or user settings are touched."""
import _fixture_paths
from test_support import menu_routes
from pathlib import Path
from test_support.harness import CPP17, block, compile_cpp
import os
import re
import shutil
import subprocess
import tempfile
import unittest

from check_ui_text import WIDE, format_args
from skeeto_core_paths import CLIENT_RUNTIME, CORE, locate, menu_page_ids


def source(path: str) -> str:
    return (CORE / path).read_text(encoding="utf-8-sig")


RUNTIME = CLIENT_RUNTIME.read_text(encoding="utf-8-sig")
SCENE = locate("skeeto_scene_paint.cpp").read_text(encoding="utf-8-sig")
NAV_SETTINGS = locate("skeeto_navigation_settings.cpp").read_text(encoding="utf-8-sig")
ENGLISH = locate("skeeto_ui_en.inc").read_text(encoding="utf-8-sig")
RADAR_MENU = source("menu/pages/skeeto_supply_radar_menu.cpp")
RADAR_MENU_HEADER = source("menu/pages/skeeto_supply_radar_menu.h")
RADAR_INPUT = source("menu/shell/skeeto_radar_input.cpp")
MENU_INPUT = source("menu/shell/skeeto_menu_input_runtime.cpp")
MENU_PAGES = source("menu/shell/skeeto_menu_pages.h")
ROOT_MENU = source("menu/shell/skeeto_menu_shell_pages.cpp")
ROOT_MENU_HEADER = source("menu/shell/skeeto_menu_shell_pages.h")
COMMAND_REGISTRATION = source("bus/commands/skeeto_skcmd_register.cpp")
# These are the concrete producers of Radar* UI calls/table entries, including
# radar item labels exposed by the supply scan page. No generated ID/catalog mirror.
RADAR_TEXT_OWNERS = (
    RADAR_MENU,
    RADAR_INPUT,
    RADAR_MENU_HEADER,
    ROOT_MENU_HEADER,
    source("navigation/skeeto_navigation.cpp"),
    source("navigation/skeeto_navigation/supply_radar/runtime.h"),
    source("clientux/scan/skeeto_clientux_scan_kinds.cpp"),
)


class SupplyRadarIntegration(unittest.TestCase):
    def assertIn(self, member, container, msg=None):
        self.assertTrue(member in container, msg or f"missing wiring: {member}")

    def assertRegex(self, text, regex, msg=None):
        self.assertTrue(re.search(regex, text) is not None, msg or f"missing wiring pattern: {regex}")

    def test_scan_icon_labels(self):
        kinds = source("clientux/scan/skeeto_clientux_scan_kinds.cpp")
        rows = re.findall(r"^\s*\{\d+,[^\n]+UiId::(\w+)", kinds, re.M)
        # Named radar items share their art ID. Individual melee names share the melee silhouette.
        expected = [int(name[9:]) if name.startswith("RadarItem") else 30 for name in rows]
        table = block(source("hud/satellite/skeeto_supply_scan_hud.cpp"), r"^static unsigned SupplyScanIconLabel\(")
        labels = re.search(r"map\[kSupplyScanKindCount\]\s*=\s*\{([^}]+)\}", table)
        self.assertEqual([int(n) for n in re.findall(r"\d+", labels[1])], expected)

    def test_default_off(self):
        reset = block(NAV_SETTINGS, r"^static void NavigationSettingsResetDefaults\(")
        self.assertIn("skeeto_nav::RadarResetDefaults();", reset)
        for owner in (RUNTIME, NAV_SETTINGS, RADAR_MENU, RADAR_MENU_HEADER, MENU_INPUT, RADAR_INPUT):
            self.assertNotIn("g_optSupplyRadar", owner)

    def test_all_settings_save_and_load(self):
        save = block(NAV_SETTINGS, r"^(?:static )?void NavigationSettingsSave\(")
        load = block(NAV_SETTINGS, r"^static void NavigationSettingsLoad\(")
        self.assertRegex(save, r"for \(int i = 0; i < skeeto_nav::kRadarSettingCount; \+\+i\)\s*out\.Print\(.*RadarKey\(i\).*RadarGet\(i\)")
        self.assertIn('"supply_radar_", 13', load)
        self.assertIn("skeeto_nav::RadarSet(i, v);", load)
        self.assertNotIn('"supply_radar_", 13', RUNTIME)

    def test_independent_wanted(self):
        wanted = block(SCENE, r"^static bool HudAnyCustomPaintWanted\(")
        paint = block(RUNTIME, r"^static void __fastcall Hooked_EnginePaint\(")
        self.assertIn("skeeto_nav::PresentationActive()", wanted)
        self.assertRegex(paint, r"if \(skeeto_nav::Active\(\)\) \{[^}]*skeeto_nav::Pump\(")

    def test_hud_visibility_gate(self):
        paint = block(SCENE, r"^void PaintGameScene\(")
        self.assertRegex(paint, r"skeeto_nav::Paint\([^;]+,\s*customHudVisible\);")

    def test_menu_paging_and_root(self):
        self.assertTrue(menu_routes.load()["kMenuPageSupplyRadar"].pages == "RadarMainMenuPageCount()")
        self.assertRegex(ROOT_MENU_HEADER, r"\{UiId::RadarRootEntry,[^\n]+MenuRootAction::OpenPage, kMenuPageSupplyRadar\}")
        self.assertIn("RadarMenuAction::OpenItemFilter, UiId::RadarFilterEntry,", RADAR_MENU)

    def test_filter_and_layout_paths(self):
        menu_key = block(RADAR_MENU, r"^bool SupplyRadarMenuKey\(")
        poll = block(MENU_INPUT, r"^void MenuPollPaintKeys\(")
        self.assertIn("RadarMenuItemLabel(g_menuSub, digit - 1, true)", menu_key)
        self.assertIn("RadarPumpEditRequest();", poll)
        self.assertIn("RadarCancelEditRequest();", poll)

    def test_input_and_exit_paths(self):
        menu_key = block(RADAR_MENU, r"^bool SupplyRadarMenuKey\(")
        poll = block(MENU_INPUT, r"^void MenuPollPaintKeys\(")
        routes = menu_routes.load()
        for page in ("kMenuPageSupplyRadar", "kMenuPageSupplyRadarItems", "kMenuPageSupplyRadarLayout"):
            self.assertTrue(routes[page].adjust == "RadarMenuAdjust")
        self.assertIn("RadarMenuAdjust(+1)", menu_key)
        self.assertIn("skeeto_nav::RadarEditKey", poll)
        self.assertIn("if (confirmEdge || cancelEdge) skeeto_nav::RadarEndEdit();", poll)
        self.assertNotRegex(poll, r"RadarEndEdit\((?:true|false)\)")

    def test_console_and_localization(self):
        commands = block(COMMAND_REGISTRATION, r"^void RegisterSkeetoMenuCommand\(")
        self.assertIn('RegisterEngineCommand("skeeto_supply_radar"', commands)
        self.assertIn('RegisterEngineCommand("skeeto_supply_radar_edit"', commands)
        ids = {name for owner in RADAR_TEXT_OWNERS for name in re.findall(r"UiId::(Radar\w+)", owner)}
        self.assertGreater(len(ids), 15)
        for name in ids:
            self.assertIn(f"SKEETO_UI({name},", ENGLISH)

    def test_new_translation_format_arguments(self):
        catalog = dict(re.findall(r"SKEETO_UI\((Radar\w+),\s*(" + WIDE + r")\)", ENGLISH))
        pattern = r"UiId::(Radar\w+),\s*(" + WIDE + r")"
        calls = [call for owner in RADAR_TEXT_OWNERS for call in re.findall(pattern, owner)]
        self.assertGreater(len(calls), 30)
        for name, chinese in calls:
            self.assertIn(name, catalog)
            self.assertEqual(format_args(chinese), format_args(catalog[name]), name)

    def test_real_menu_mapping_and_enabled_layouts(self):
        """Compile the actual pure menu helpers, with a fixed engine-free API stub."""
        names = ["RadarMenuItemCount", "RadarMenuItemLabel", "RadarMenuSettingIndex"]
        functions = [block(RADAR_MENU, rf"^(?:static )?int {name}\(") for name in names]
        functions.append("static int g_radarMenuSel;")
        for name in ("RadarMenuPage", "RadarMenuSelectionValid", "RadarMenuEnter",
                     "RadarMenuSelectionForReturn", "RadarMenuRestoreSelection"):
            functions.append(block(RADAR_MENU, rf"^(?:static )?(?:int|bool|void) {name}\("))
        for name in ("RadarCancelEditRequest", "RadarRequestEdit", "RadarUserChanged", "RadarPumpEditRequest"):
            functions.append(block(RADAR_INPUT, rf"^(?:void|bool) {name}\("))
        functions.append(block(RADAR_MENU, r"^static void RadarMenuBeginEdit\("))
        commands = locate("skeeto_skcmd_nav.cpp").read_text("utf-8-sig")
        for name in ("SkCmd_SupplyRadar", "SkCmd_SupplyRadarEdit"):
            functions.append(block(commands, rf"^void {name}\("))
        options = (CORE / "navigation/skeeto_navigation/supply_radar/settings.h").read_text("utf-8-sig")
        options = options[options.index("namespace supplyradar"):options.index("inline bool AnyEnabled")] + "} }\n"
        constants = re.search(r"^.*constexpr int kMenuItemsPerPage = [^;]+;", MENU_PAGES, re.M).group() + "\n"
        constants += re.search(r"^.*constexpr int kMenuRootItemsPerPage = [^;]+;", ROOT_MENU_HEADER, re.M).group() + "\n"
        constants += "\n".join(
            f"[[maybe_unused]] static constexpr int {name} = {value};"
            for name, value in menu_page_ids().items()
        )

        def span(owner, start, end):
            first = owner.index(start)
            return owner[first:owner.index(end, first) + len(end)]

        table_decls = "\n".join([
            block(MENU_PAGES, r"^inline constexpr int MenuPageCountForItems\("),
            span(ROOT_MENU_HEADER, "enum class MenuRootAction", "int targetPage;\n};"),
            span(ROOT_MENU_HEADER, "static constexpr MenuRootItem kMenuRootItems[] = {", "&kMenuRootItems[index] : nullptr;\n}"),
            "static_assert(MenuRootItemsValid(), \"root menu\");",
            span(RADAR_MENU, "enum class RadarMenuAction", "&kRadarMainMenuItems[index] : nullptr;\n}"),
        ])
        # Grow the fixture by one page. Dispatch should follow each target after it moves.
        declaration = "static constexpr MenuRootItem kMenuRootItems[] = {"
        extra = "{UiId::RadarRootEntry, L\"test\", MenuRootAction::OpenPage, kMenuPageSupplyRadar},\n"
        page_size = int(re.search(r"kMenuItemsPerPage = (\d+);", constants).group(1))
        table_decls = table_decls.replace(declaration, declaration + "\n" + extra * page_size)
        root_input = "MenuShellRootKey(digit);"
        root_fn = block(ROOT_MENU, r"^bool MenuShellRootKey\(")
        ui_ids = sorted(set(re.findall(r"UiId::(\w+)", root_fn + table_decls)))
        root_stub = "\nenum class UiId {" + ",".join(ui_ids) + "}; using UiToken = UiId;\n" + r'''
int g_menuPage=0, g_menuSub=0, docsOpened=0;
void SoundVolumeMenuResetSelection() {}
bool g_menuVisible=false;
void MenuForceClose() {g_menuVisible=false;}
const wchar_t* UiText(UiId, const wchar_t* text) {return text;}
void EngClientCmd(const char*) {}
void MenuToggle() {}
bool MenuDiscoveryRequest(bool) {return true;}
void CareerArchiveRefresh() {}
void MenuNavigate(int page,int sub=0,int=-1,int=-2) {g_menuPage=page;g_menuSub=sub;}
void SkeetoOpenRootDoc(const char*,const wchar_t*) {++docsOpened;}
''' + table_decls + "\n" + root_fn + r'''
void HomeInput(int digit) {
''' + root_input + "\n}\n"
        nav_save = block(NAV_SETTINGS, r"^(?:static )?void NavigationSettingsSave\(")
        save = re.search(r"for \(int i = 0; i < skeeto_nav::kRadarSettingCount; \+\+i\)\s*out\.Print\([^;]+;", nav_save).group()
        nav_load = block(NAV_SETTINGS, r"^static void NavigationSettingsLoad\(")
        load_body = nav_load[nav_load.index("{") + 1:nav_load.rindex("}")]
        persistence = (
            "\n#include \"settings/skeeto_settings_snapshot.h\"\n"
            "void SaveRadar(FILE* f) {SkeetoSettingsSnapshot out;" + save +
            "assert(out.Valid() && fwrite(out.Data(),1,out.Size(),f)==out.Size());}\n"
            "void LoadRadarKey(const char* key,const char* value) {" + load_body + "}\n"
            "void LoadRadar(FILE* f) {char line[256]; while(fgets(line,sizeof(line),f)) {"
            "char* eq=strchr(line,'='); if(!eq) continue; *eq=0; char* value=eq+1;"
            "char* endp=value+strlen(value); while(endp>value&&(endp[-1]=='\\n'||endp[-1]=='\\r')) *--endp=0;"
            "LoadRadarKey(line,value);}}\n"
        )
        stub = r'''
#include <cassert>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "navigation/skeeto_navigation.h"
#ifndef _WIN32
#include <strings.h>
#define _strnicmp strncasecmp
#endif
std::atomic_bool g_paintInGame{true},g_paintGameUiVisible{false};
bool hidden=false,console=false;
bool HudCustomHidden() {return hidden;}
bool BackgroundConsoleOpen() {return console;}
unsigned saves=0, deadline=0, status=0, errors=0;
unsigned GetTickCount() {return 1000;}
void RequestDeferredSettingsSave(unsigned at) {++saves;deadline=at;}
void RadarConsoleStatus() {++status;}
void ConEcho(const char*) {++errors;}
int CmdArgC(int* cmd) {return *cmd>=2 ? 2 : 1;}
const char* CmdArg(int* cmd,int) {return *cmd==2 ? "status" : *cmd==3 ? "4" : "10";}
bool SkCmdToggleOrSet(int* cmd,bool current,bool* result) {
    if (*cmd<0) return false;
    *result=!current; return true;
}
std::atomic_int g_radarEditRequest{-1};
namespace skeeto_nav {
auto& settings=supplyradar::options::values;
bool RadarItemEnabled(unsigned label) {return supplyradar::options::EnabledId(label);}
int radarBeginCalls=0;
void RadarBeginEdit(unsigned) {++radarBeginCalls;}
bool RadarItemSupported(unsigned label) { return label>=1&&label<kRadarLabelCount&&label!=10&&label!=30&&label!=31; }
int RadarGet(int index) { return index>=0&&index<kRadarSettingCount ? settings[index] : 0; }
void RadarSet(int index,int value) { settings[index]=value; }
bool RadarEnabled() {return settings[0]!=0;}
const char* RadarKey(int index) {static char key[64]; std::snprintf(key,sizeof(key),"supply_radar_test_%d",index);return key;}
const char* Key(int) {return nullptr;}
void Set(int,int) {}
}
'''
        main = r'''
int main() {
    using namespace skeeto_nav;
    for (int& setting : settings) setting = 1;
    static_assert(kRadarLayoutBase==kRadarItemBase+kRadarLabelCount,"layout block follows item block");
    constexpr int total=kRadarLabelCount-1, supported=total-3;
    assert(RadarMenuItemCount(false)==total);
    assert(RadarMenuItemCount(true)==supported);
    g_menuVisible=true;RadarMenuBeginEdit(1);
    assert(!g_menuVisible && g_radarEditRequest.load()==1 && radarBeginCalls==0);
    console=true; RadarPumpEditRequest(); assert(g_radarEditRequest==1 && !radarBeginCalls);
    console=false; g_paintGameUiVisible=true; RadarPumpEditRequest(); assert(g_radarEditRequest==1);
    g_paintGameUiVisible=false; RadarPumpEditRequest(); RadarPumpEditRequest();
    assert(g_radarEditRequest==-1 && radarBeginCalls==1);
    RadarMenuBeginEdit(10);assert(g_radarEditRequest.load()==-1);
    g_radarEditRequest.store(-1);RadarMenuBeginEdit(total);assert(g_radarEditRequest.load()==total);
    g_radarEditRequest.store(-1);
    int last=0;
    for (int slot=0;slot<total;++slot) {
        int label=RadarMenuItemLabel(slot/9,slot%9,false);
        assert(label==slot+1);
        int index=RadarMenuSettingIndex(kMenuPageSupplyRadarItems,slot/9,slot%9);
        assert(index==(RadarItemSupported(label)?kRadarItemBase+label:-1));
    }
    for (int slot=0;slot<supported;++slot) {
        int label=RadarMenuItemLabel(slot/9,slot%9,true);
        assert(label>last && RadarItemSupported(label)); last=label;
    }
    assert(last==total);
    assert(RadarMenuItemLabel(supported/9,supported%9,true)==-1);
    assert(RadarMenuItemLabel(total/9,total%9,false)==-1);
    // Page 0: enable, layout action, range/count/height/direction/spectator/map, items action.
    assert(RadarMenuSettingIndex(kMenuPageSupplyRadar,0,0)==0);
    assert(RadarMenuSettingIndex(kMenuPageSupplyRadar,0,1)==-1);
    assert(RadarMenuSettingIndex(kMenuPageSupplyRadar,0,2)==1);
    assert(RadarMenuSettingIndex(kMenuPageSupplyRadar,1,0)==3);
    assert(RadarMenuSettingIndex(kMenuPageSupplyRadar,1,2)==15);
    assert(RadarMenuSettingIndex(kMenuPageSupplyRadar,2,0)==-1);
    assert(RadarMenuSettingIndex(kMenuPageSupplyRadarLayout,0,0)==-1);
    g_menuPage=kMenuPageSupplyRadar; g_menuSub=1;
    RadarMenuEnter(); assert(RadarMenuSelectionForReturn()==3);
    RadarMenuRestoreSelection(15); assert(RadarMenuSelectionForReturn()==15);
    RadarMenuRestoreSelection(0); assert(RadarMenuSelectionForReturn()==15);
    g_menuPage=kMenuPageSupplyRadarLayout; g_menuSub=0;
    RadarMenuEnter(); RadarMenuRestoreSelection(15); assert(RadarMenuSelectionForReturn()==-1);
    g_menuPage=kMenuPageRoot; RadarMenuEnter();
    RadarMenuRestoreSelection(3); assert(RadarMenuSelectionForReturn()==-1);
    // Category switches (12 medical, 13 throwables, 14 weapons) gate their labels only.
    settings[12]=0; assert(RadarMenuItemCount(true)==supported-4);
    settings[13]=0; assert(RadarMenuItemCount(true)==supported-7);
    settings[14]=0; assert(RadarMenuItemCount(true)==supported-26);
    settings[kRadarItemBase+9]=0; assert(RadarMenuItemCount(true)==supported-27);
    settings[kRadarItemBase+34]=0; assert(RadarMenuItemCount(true)==supported-28);
    settings[kRadarItemBase+8]=0; settings[kRadarItemBase+32]=0; settings[kRadarItemBase+33]=0;
    for(int label=35;label<=total;++label)settings[kRadarItemBase+label]=0;
    assert(RadarMenuItemCount(true)==0);
    assert(RadarMenuItemLabel(0,0,true)==-1);
    // Exercise key routing all the way through the extended last page.
    for (int i=0; i<MenuRootItemCount(); ++i) {
        g_menuPage=0; g_menuSub=i/kMenuRootItemsPerPage;
        assert(g_menuSub<MenuRootPageCount());
        const auto& item=kMenuRootItems[i];
        if (item.action==MenuRootAction::OpenPage) {
            HomeInput(i%kMenuRootItemsPerPage+1);
            assert(g_menuPage==item.targetPage);
        }
    }
    assert(!MenuRootItemAt(MenuRootPageCount(), 1));
    const int expected[]={kMenuPageFastLoad,kMenuPageBackgroundEngine,kMenuPageNavigation,kMenuPageSupplyRadar,
        kMenuPageViewModel,kMenuPageSoundVolume,kMenuPageCombatVisual,kMenuPageClientConvenience,kMenuPageCrashGuard,
        kMenuPagePluginPlatform,kMenuPageNecolaStartup,kMenuPageLocalListen,
        kMenuPageCareerArchive,kMenuPageMenuStyle};
    const int length=int(sizeof(expected)/sizeof(expected[0]));
    int changes=0;
    while(changes<MenuRootItemCount()&&kMenuRootItems[changes].action!=MenuRootAction::OpenChangelog) ++changes;
    assert(changes>=length&&changes<MenuRootItemCount());
    for(int i=0;i<=length;++i){
        const int index=changes-length+i;
        g_menuPage=0; g_menuSub=index/kMenuRootItemsPerPage;
        HomeInput(index%kMenuRootItemsPerPage+1);
        if(i<length)assert(g_menuPage==expected[i]&&docsOpened==0);
        else assert(docsOpened==1&&g_menuPage==0);
    }
    FILE* saved=std::fopen("radar-roundtrip.cfg","w+b"); assert(saved);
    for(int i=0;i<kRadarSettingCount;++i) settings[i]=i*17+1;
    SaveRadar(saved); std::rewind(saved); std::memset(settings,0,sizeof(settings));
    LoadRadar(saved); std::fclose(saved);
    for(int i=0;i<kRadarSettingCount;++i) assert(settings[i]==i*17+1);
    assert(RadarEnabled());
    assert(saves==0 && status==0);
    int label=3,badLabel=4;
    SkCmd_SupplyRadarEdit(&badLabel); assert(g_radarEditRequest==-1 && errors==1);
    SkCmd_SupplyRadarEdit(&label); assert(g_radarEditRequest==4 && errors==2);
    errors=0;
    int query=2, invalid=-1, toggle=0;
    SkCmd_SupplyRadar(&query); SkCmd_SupplyRadar(&invalid);
    assert(RadarEnabled() && saves==0 && status==1 && errors==1 && g_radarEditRequest.load()==4);
    SkCmd_SupplyRadar(&toggle);
    assert(!RadarEnabled() && saves==1 && deadline==1400 && status==2 && g_radarEditRequest.load()==-1);
    SkCmd_SupplyRadar(&toggle);
    assert(RadarEnabled() && saves==2 && deadline==1400 && status==3);
    RadarMenuBeginEdit(1);
    assert(g_radarEditRequest.load()==1);
    RadarSet(0,0); RadarUserChanged();
    assert(!RadarEnabled() && saves==3 && deadline==1400 && g_radarEditRequest.load()==-1);
    for (int mode=0; mode<5; ++mode) {
        RadarSet(0,1); RadarMenuBeginEdit(1); assert(g_radarEditRequest==1);
        if(mode==0) hidden=true;
        if(mode==1) g_menuVisible=true;
        if(mode==2) g_paintInGame=false;
        if(mode==3) RadarSet(12,0);
        if(mode==4) LoadRadarKey("supply_radar_test_0","0");
        RadarPumpEditRequest();
        assert(g_radarEditRequest==-1 && radarBeginCalls==1 && saves==3);
        hidden=g_menuVisible=false; g_paintInGame=true; RadarSet(12,1);
    }
    std::puts("PASS actual menu mappings, all supported labels, category gating and enabled-only layouts");
}
'''
        with tempfile.TemporaryDirectory(prefix="skeeto-radar-menu-") as directory:
            path = Path(directory)
            source, binary = path / "menu.cpp", path / "menu.exe"
            source.write_text(options + stub + constants + root_stub + persistence + "\n" + "\n".join(functions) + main, encoding="utf-8")
            includes = CORE
            if os.name == "nt":
                compile_cpp([source], binary, flags=(*CPP17, "/W4", "/WX", "/wd4702",
                            "/D_CRT_SECURE_NO_WARNINGS"), includes=[includes])
            else:
                compiler = shutil.which("clang++") or shutil.which("g++")
                self.assertIsNotNone(compiler, "a C++ compiler is required for menu mapping checks")
                command = [compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(includes), str(source), "-o", str(binary)]
                built = subprocess.run(command, cwd=path, capture_output=True, text=True, errors="replace")
                self.assertEqual(built.returncode, 0, built.stdout + built.stderr)
            run = subprocess.run([str(binary)], cwd=path, capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)


if __name__ == "__main__":
    unittest.main()
