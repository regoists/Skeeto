"""Exercise the production ammo-selection path and large-HUD preview gates."""
import _fixture_paths
from pathlib import Path
import tempfile
import unittest

from generate_skeeto_version import generate
from test_support.harness import CORE, CPP17, ROOT, block, check_fixture, compile_cpp, write_cpp

HARNESS=r'''
#include <windows.h>
#include <atomic>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <initializer_list>
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "menu/shell/skeeto_menu_page_ids.h"
static AmmoHudSettings ammoHud{true, false, true};
const AmmoHudSettings& g_ammoHud = ammoHud;
static bool preview=false,layout=false,quiet=false;
static std::atomic_bool g_run{true};
static void* g_engine=(void*)1;
static int g_offActiveWeapon=0,held=100;
static int mask=0,primaryReads=0,secondaryReads=0,shownClip=-1,shownReserve=-1,shownSide=-1;
struct SurvivorGear{int wep=1,side=2,priWepIdx=100,sideWepIdx=101,clip=-1,ammo=-1,sideClip=-1;};
int g_localUserId=101;
static bool HudMenuPage(int){return preview;}
static bool HudLayoutSubPage(){return layout;}
static bool HudLayoutPeer(bool opt,int){return layout&&opt&&!preview;}
static bool IdleSwapHudQuietActive(){return quiet;}
static bool SkeetoFeaturesOn(){return true;}
static bool EngInGame(){return true;}static bool EngDrawingLoading(){return false;}
static bool MenuEnsureSurf(){return true;}
void AmmoHudMeasureFonts(int& mainPx,int& smallPx){mainPx=16;smallPx=14;}
static int HudScalePx(int size,int scale){return size*scale/100;}
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont& slot,int size,int,int,const char*){
 slot.px=size;return 1;
}
static bool SurfGetScreenSize(int* w,int* h){*w=1920;*h=1080;return true;}
static struct { int bits; unsigned char rounds; } weapon{0, 12};
static int gearReads, countReads;
static int EngLocal(){return 1;}
static void* EntGet(int index){return index == 100 ? (void*)&weapon : (void*)&held;}
static bool EntReadable(void*){return true;}
template<class T> bool TrackWeaponRead(const void* ptr,int offset,T* result){
 assert(ptr==&weapon);
 if(offset==offsetof(decltype(weapon),rounds)) ++countReads;
 return EntRead(ptr,offset,result);
}
#define EntRead TrackWeaponRead
static int EntIndexFromHandle(int handle){return handle;}
static void ReadSurvivorGear(void*,int,int,SurvivorGear&,DWORD){++gearReads;}
static int ReadActiveLocalGear(void*,int,SurvivorGear&){return held;}
static bool WeaponUsesPrimaryOrSideSlot(int kind){return kind==1||kind==2;}
static bool WeaponIsPrimary(int kind){return kind==1;}
static void ReadWeaponAmmo(void*,int index,int,int* clip,int* reserve){
 if(index==100){++primaryReads;*clip=30;if(reserve)*reserve=180;}
 else {++secondaryReads;*clip=15;}
}
#include "settings/skeeto_chapstats_settings.h"
ChapStatsSettings g_chapStatsSettings{true};
static bool g_optTabBoard=true,g_tabBoardShow=false,g_csHeld=false;
static bool ChapStatsHeld(){return g_csHeld;}
static bool TabBoardShowing(){return g_optTabBoard&&g_tabBoardShow;}
static int page=99;
static bool PanelMenuPage(int p){return page==p;}
'''
UPGRADE = r'''
#include "hud/ammo/skeeto_ammo_hud.h"
#include "hud/shared/skeeto_hud_finish.h"
static UpgradeAmmoHudSettings upgradeAmmoHud;
const UpgradeAmmoHudSettings& g_upgradeAmmoHud = upgradeAmmoHud;
static int g_offUpgradeBitVec = 0, g_offUpgradedAmmo = sizeof(int);
static bool EntNetworkable(int){return true;}
void UpgradeAmmoHudPlace(int,int,int,int,int& x,int& y){x=y=0;}
int SurfTextWFont(unsigned long,const wchar_t*){return 0;}
void SurfTextAt(unsigned long,int,int,COLORREF,const wchar_t*){assert(false);}
static int drawn, counts;
namespace skfinish {
int DigitsWidth(int,const wchar_t* text){return 8 * int(wcslen(text));}
bool Digits(int,int,int,COLORREF,const wchar_t* text,int){
    assert(!wcscmp(text, countReads ? L"12" : L"15"));
    ++counts;
    return true;
}
bool AmmoRound(Round kind,int,int,int){drawn |= kind == Round::Incendiary ? 1 : 2; return true;}
bool LaserSight(int,int,int){drawn |= 4; return true;}
}
void UpgradeAmmoHudPaint();
static void CheckUpgrades() {
    assert(!upgradeAmmoHud.Wanted() && upgradeAmmoHud.explosive
        && upgradeAmmoHud.incendiary && upgradeAmmoHud.laser);
    for (int selected = 0; selected < 8; ++selected) {
        upgradeAmmoHud.incendiary = (selected & 1) != 0;
        upgradeAmmoHud.explosive = (selected & 2) != 0;
        upgradeAmmoHud.laser = (selected & 4) != 0;
        for (bool enabled : {false, true}) {
            upgradeAmmoHud.enabled = enabled;
            assert(upgradeAmmoHud.Wanted() == (enabled && selected != 0));
            for (int mode : {0, 1, 2}) {
                preview = mode == 1;
                layout = mode == 2;
                for (weapon.bits = 0; weapon.bits < 8; ++weapon.bits) {
                    gearReads = countReads = drawn = counts = 0;
                    UpgradeAmmoHudPaint();
                    const int live = enabled ? selected & weapon.bits : 0;
                    const int expected = preview || (layout && enabled && !live) ? selected : live;
                    assert(drawn == expected);
                    assert(counts == ((expected & 1) != 0) + ((expected & 2) != 0));
                    assert(gearReads == (!preview && enabled && selected != 0));
                    assert(countReads == (!preview && (live & 3) != 0));
                }
            }
        }
    }
    preview = layout = false;
}
'''
FIXTURE=r'''
static void sample(int active){held=active;mask=primaryReads=secondaryReads=0;SampleAmmo();}
int main(){
 CheckUpgrades();
 sample(100);if(mask!=1||shownClip!=30||shownReserve!=180||primaryReads!=1||secondaryReads)return 1;
 sample(101);if(mask!=2||shownSide!=15||primaryReads||secondaryReads!=1)return 2;
 for(int active:{0,102,103}){sample(active);if(mask||primaryReads||secondaryReads)return 3;}
 ammoHud.enabled=false;sample(101);if(mask!=2)return 4;
 sample(100);if(mask||primaryReads)return 5;
 ammoHud.enabled=true;ammoHud.secondary=false;sample(101);if(mask||secondaryReads)return 6;
 ammoHud.secondary=true;layout=true;sample(102);if(mask!=3)return 7;
 layout=false;preview=true;ammoHud.enabled=false;sample(102);if(mask!=3)return 8;
 preview=false;quiet=true;sample(101);if(mask)return 9;
 layout=true;page=99;if(ChapStatsLiveWanted()||BoardVisible())return 10;
 g_csHeld=g_tabBoardShow=true;if(!ChapStatsLiveWanted()||!BoardVisible())return 11;
 g_csHeld=g_tabBoardShow=false;g_optTabBoard=g_chapStatsSettings.enabled=false;
 for(int p:{kMenuPageChapStats,kMenuPageChapStatsStyle,kMenuPageChapStatsSize,kMenuPageChapStatsDisplay}){page=p;if(!ChapStatsLiveWanted())return 12;}
 for(int p:{kMenuPageTabBoard,kMenuPageTabBoardStyle}){page=p;if(!BoardVisible())return 13;}
 return 0;
}
'''

class AmmoFollowActive(unittest.TestCase):
    def test_settings_menu_and_paint(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-ammo-hud-") as folder:
            work = Path(folder)
            generate(ROOT / "VERSION.txt", work / "skeeto_version.generated.h")
            exe = work / "ammo.exe"
            compile_cpp([
                Path(__file__).with_name("ammo_hud.cpp"),
                CORE / "hud/ammo/skeeto_ammo_hud.cpp",
                CORE / "settings/skeeto_ammo_map_hud_settings.cpp",
                Path(__file__).parents[1] / "test_support/menu_input_only.cpp",
                CORE / "settings/skeeto_settings_registry.cpp",
                CORE / "settings/skeeto_settings_fields.cpp",
                CORE / "hud/shared/skeeto_hud_layout.cpp",
            ], exe, flags=(*CPP17, "/O2", "/MT", "/D_CRT_SECURE_NO_WARNINGS"), includes=[work, CORE])
            check_fixture(exe)

    def test_reload_progress(self):
        ammo = (CORE / "hud/ammo/skeeto_ammo_hud.cpp").read_text(encoding="utf-8-sig")
        view = (CORE / "view/skeeto_xhair_runtime.cpp").read_text(encoding="utf-8-sig")
        entity = (CORE / "bus/helpers/skeeto_entity.cpp").read_text(encoding="utf-8-sig")
        paint = "\n".join([
            block(entity, r"^__declspec\(noinline\) bool EntReadable\("),
            block(ammo, r"^void HudOverlayReloadRingPaint\("),
            block(view, r"^bool HudOverlayGetReloadRingConfig\("),
            block(view, r"^void HudOverlayFireGatePaint\("),
        ])
        with tempfile.TemporaryDirectory(prefix="skeeto-reload-ring-") as folder:
            work = Path(folder)
            write_cpp(work / "ring_paint.inc", paint)
            exe = work / "reload.exe"
            compile_cpp([Path(__file__).with_name("reload_ring.cpp")], exe,
                        flags=(*CPP17, "/O2", "/MT"), includes=[work, CORE])
            check_fixture(exe)

    def test_switching_options_preview_and_large_panel_exclusion(self):
        hud = (CORE / "hud/ammo/skeeto_ammo_hud.cpp").read_text(encoding="utf-8-sig")
        ammo = block(hud, r"^void AmmoHudPaintHud\(\) \{")
        upgrade = block(hud, r"^void UpgradeAmmoHudPaint\(\) \{")
        ammo = ammo[:ammo.index("\n\twchar_t clipBuf")].replace("void AmmoHudPaintHud()", "static void SampleAmmo()")
        ammo += "\n mask=(drawPri?1:0)|(drawSec?2:0);shownClip=clip;shownReserve=ammo;shownSide=secClip;\n}\n"
        chap_paint = (CORE / "chapstats/skeeto_chapstats_paint.cpp").read_text(encoding="utf-8")
        chap = block(chap_paint, r"^bool ChapStatsLiveWanted\(\) \{").replace("HudMenuPage(", "PanelMenuPage(")
        tab = (CORE / "tab/skeeto_tab_board.cpp").read_text(encoding="utf-8-sig")
        tab_preview = block(tab, r"^static bool TabBoardPreviewActive\(\) \{").replace("HudMenuPage(", "PanelMenuPage(")
        board = block(tab, r"^void TabBoardDraw\(bool preview, bool quiet\) \{")
        board = board[:board.index("\n\tif (!g_run")].replace(
            "void TabBoardDraw(bool preview, bool quiet) {", "static bool BoardVisible() {\n\tconst bool preview = TabBoardPreviewActive();"
        ).replace("return;", "return false;") + "\nreturn true;\n}\n"
        with tempfile.TemporaryDirectory(prefix="skeeto-ammo-") as folder:
            work = Path(folder)
            source = HARNESS + UPGRADE + upgrade + ammo + chap + tab_preview + board + FIXTURE
            exe = work / "test.exe"
            compile_cpp([write_cpp(work / "test.cpp", source)], exe, flags=CPP17, includes=[CORE])
            check_fixture(exe)


if __name__ == "__main__":
    unittest.main()
