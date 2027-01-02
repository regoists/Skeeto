"""Exercise the actual ragdoll limits, death pulses and render lifetime on a wrapping clock."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import block, compile_run, locate


PRELUDE = r"""
#include <Windows.h>
#include <cassert>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_render_effects.h"

static DWORD ticks;
#define GetTickCount() (ticks)
static bool g_optClientNoGroundCorpses, g_optClientNoCorpseSi, g_optClientNoCorpseCi;
static bool features = true, dissolve, missing, deny;
static std::atomic_bool g_run{true};
static int limits[]{24, 83, 16, 12}, writes, finds, destroys;
static void *g_cvar = limits, *g_engine = limits, *g_entlist = limits;
static bool SkeetoFeaturesOn(){ return features; }
static bool DissAnyWanted(){ return dissolve; }
static bool EngInGame(){ return true; }
static void ClientUxFireDestroyRagdolls(){ ++destroys; }
static void* CvarFind(const char* key){
    ++finds;
    const char* names[]{"cl_ragdoll_maxcount","cl_ragdoll_maxcount_special",
        "cl_ragdoll_maxcount_generic","cl_ragdoll_maxcount_boss"};
    for(int i=0;i<4;++i) if(!strcmp(names[i],key)) return missing ? nullptr : limits+i;
    abort(); // do not change unrelated cvars, in particular g_ragdoll_lvfadespeed
}
static bool CvarReadPair(void* p,int* n,float*){ *n=*static_cast<int*>(p); return true; }
static bool CvarWriteValue(const char* key,const char* value){
    if(deny) return false;
    *static_cast<int*>(CvarFind(key))=atoi(value);
    ++writes;
    return true;
}
struct Entity { int handle, effects; unsigned color; unsigned char mode; };
static Entity obj{0x1065, 2, 0xaabbccddU, 3};
static int g_offEffects=offsetof(Entity,effects), g_offRenderMode=offsetof(Entity,mode),
           g_offClrRender=offsetof(Entity,color);
static bool ClientUxIsPlayerSlot(int i){return i>0 && i<=64;}
static int EntHighestIndex(){return 101;}
static void* EntGet(int i){return i==101 ? &obj : nullptr;}
static int EntGetRefHandle(void* p){return p ? obj.handle : 0;}
static void* EntFromHandleStrict(int h){return h==obj.handle ? &obj : nullptr;}
static const char* EntNetClassName(int i){return i==101 ? "Infected" : "";}
static bool ClientUxIsClientRagdollClass(const char*){return false;}
static bool ClientUxIsInfectedRagdollClass(const char*){return false;}
"""


CASES = r"""
int main(){
    auto apply=[](){ClientUxApplyNoCorpseCvars(true);};
    apply(); assert(!finds && !writes);
    g_optClientNoGroundCorpses=true; apply(); assert(!limits[0]);
    g_optClientNoCorpseSi=true; apply();
    g_optClientNoGroundCorpses=false; apply();
    assert(!limits[0] && !limits[1] && !limits[3] && limits[2]==16);
    g_optClientNoCorpseSi=false; apply();
    assert(limits[0]==24 && limits[1]==83 && limits[3]==12 && !ClientUxCorpseLimitOwned());
    limits[0]=75; g_optClientNoGroundCorpses=true; apply();
    features=false; apply(); assert(limits[0]==75 && !ClientUxCorpseLimitOwned());
    features=true; g_optClientNoGroundCorpses=false;
    g_optClientNoCorpseCi=true; missing=true; apply();
    assert(!ClientUxCorpseLimitOwned() && limits[0]==75 && limits[2]==16);
    missing=false; apply(); assert(!limits[0] && !limits[2]);
    dissolve=true; apply(); assert(limits[0]==75 && !limits[2]);
    g_optClientNoCorpseCi=false; deny=true; apply(); assert(ClientUxCorpseLimitOwned());
    deny=false; apply(); assert(!ClientUxCorpseLimitOwned() && limits[2]==16);
    g_optClientNoCorpseCi=true; ticks=0xffffffceu;
    ClearInfectedCorpse(101,false);
    assert(!g_noCorpseDestroyLeft && obj.mode==3);
    ClientUxPaintNoCorpse();
    assert(obj.mode==kRenderNone && !obj.color && (obj.effects&kEfNoDraw));
    ticks+=89u; ClientUxPaintNoCorpse(); assert(g_noCorpseRagLeft==2);
    ++ticks; ClientUxPaintNoCorpse(); assert(g_noCorpseRagLeft==1);
    ticks+=2409u; ClientUxPaintNoCorpse(); assert(obj.mode==kRenderNone);
    ++ticks; ClientUxPaintNoCorpse();
    assert(obj.mode==3 && obj.color==0xaabbccddU && obj.effects==2 && !g_noCorpseN);
    ticks=0xffffffceu; dissolve=false;
    ClearInfectedCorpse(101,false); ClientUxPaintNoCorpse();
    ++ticks; ClientUxNoCorpseDestroyPump(); assert(!destroys);
    ticks=0; ClientUxNoCorpseDestroyPump(); assert(destroys==1);
    obj={0x2065, 128, 0x12345678U, 4}; // same address & slot, different generation
    ClientUxPaintNoCorpse(); ClientUxReleaseNoCorpseTracks();
    assert(obj.mode==4 && obj.effects==128 && obj.color==0x12345678U);
    ClearInfectedCorpse(101,false); ClientUxPaintNoCorpse();
    obj={0x3065, 64, 1, 5}; ClientUxDropNoCorpseKind(false);
    assert(obj.mode==5 && obj.color==1 && obj.effects==64);
    ClientUxTrackCorpse(5,false); assert(!g_noCorpseN);
    ClearInfectedCorpse(101,false); dissolve=true; ticks+=60;
    ClientUxNoCorpseDestroyPump(); assert(destroys==1 && !g_noCorpseDestroyLeft);
    puts("PASS corpse limits, independent groups, original state, serial reuse and tick wrap");
}
"""


def menu_actions():
    combat = locate("skeeto_combat_visual_menu.cpp").read_text(encoding="utf-8-sig")
    scan = locate("skeeto_interact_scan_menu.cpp").read_text(encoding="utf-8-sig")
    actions = ""
    for name, owner in (("CombatVisual", "combat_visual"), ("Dissolve", "interact_scan")):
        header = locate(f"skeeto_{owner}_menu.h").read_text(encoding="utf-8-sig")
        actions += block(header, rf"^enum class {name}MenuAction") + ";\n"
    actions += ("static bool CombatKey(CombatVisualMenuAction action) {\n"
                "struct Row { CombatVisualMenuAction action; } row{action}; const auto* item=&row;\n"
                "switch(action) {\n")
    actions += combat[combat.index("case CombatVisualMenuAction::ToggleNoCorpseSi:"):
                      combat.index("case CombatVisualMenuAction::ToggleSteady:")] + "default: return false; } }\n"
    dissolve = scan[scan.index("const DissolveMenuItem* item = DissolveMenuItemAt", scan.index("bool ClientUxScanMenuKey(")):]
    actions += ("static bool DissolveKey(DissolveMenuAction action) {\n"
                "struct Row { DissolveMenuAction action; } row{action}; const auto* item=&row; const int digit=1;\n")
    return actions + dissolve[dissolve.index("switch (item->action)"):dissolve.index("\n\treturn false;")]


def check_modes(folder):
    clear = locate("skeeto_no_corpse.cpp").read_text(encoding="utf-8-sig")
    dissolve = locate("skeeto_corpse_dissolve.cpp").read_text(encoding="utf-8-sig")
    effects = locate("skeeto_corpse_dissolve_effects.cpp").read_text(encoding="utf-8-sig")
    production = "\n".join((
        clear[clear.index("bool g_optClientNoCorpseSi ="):clear.index("// Enemy corpse clear")],
        dissolve[dissolve.index("bool g_optClientDissolveRagClean ="):dissolve.index("bool DissSiWanted()")],
        *(line for line in effects.splitlines() if line.startswith("int g_optClientDissolve")),
        next(line for line in dissolve.splitlines() if line.startswith("static constexpr DWORD kDissWitchDeferMs")),
        clear[clear.index("static void ReleaseHiddenGroup("):],
        block(dissolve, r"^void ClientUxDissolveRagCleanPump\("),
        menu_actions(),
    ))
    fixture = Path(__file__).with_name("test_corpse_modes.cpp").read_text(encoding="utf-8-sig")
    compile_run(fixture.replace("// @production", production), folder)


def main():
    source = locate("skeeto_no_corpse.cpp").read_text(encoding="utf-8-sig")
    code = source[source.index("struct CorpseTrack {"):source.index("static bool CorpseSpecialName(")]
    code += source[source.index("static void ScanClientRagdolls("):source.index("static void ReleaseHiddenGroup(")]
    with TemporaryDirectory(prefix="skeeto-corpse-limit-") as folder:
        compile_run(PRELUDE + code + CASES, Path(folder))
        check_modes(Path(folder))


if __name__ == "__main__":
    main()
