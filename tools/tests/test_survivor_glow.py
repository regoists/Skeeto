"""Exercise the production glow cache and callback during a human/Bot handoff."""
import _fixture_paths
from pathlib import Path
import tempfile

from skeeto_core_paths import locate
from test_support.harness import block, compile_run


def main():
    hud = locate("skeeto_survivor_glow.cpp").read_text(encoding="utf-8-sig")
    callback = hud[hud.index("struct SurvivorGlowTarget {"):hud.index("bool SurvivorGlowUnhook() {")]
    tick = block(hud, r"^void SurvivorGlowTick\(")
    wanted = block(hud, r"^bool SurvivorGlowWanted\(")
    edits = hud[hud.index("static void SurvivorGlowConfigChanged("):hud.index("void SurvivorGlowTick(")]
    source = r'''
#include <Windows.h>
#include <cassert>
#include <atomic>
#include "bus/helpers/skeeto_memread.h"
struct Pawn { int team, character; short model; };
static int g_offTeam=offsetof(Pawn,team), g_offSurvivorCharacter=offsetof(Pawn,character);
static int g_offModelIndex=offsetof(Pawn,model);
static constexpr int kTeamHudCharMax=8,kTeamHudMax=16;
struct TeamHudSlot { bool present,isLocal,dead; int ent,character; Pawn* sampledPawn; };
static TeamHudSlot g_teamHudSlots[kTeamHudMax]{};
static Pawn* active=nullptr;
static Pawn* EntGet(int){return active;}
static bool g_optSurvivorGlowAlways=true,g_worldHudRealism=false;
static int g_survivorGlowColor[kTeamHudCharMax]{};
static void Native(void*,float* r,float* g,float* b,float* a){*r=*g=*b=0.5f;*a=0.2f;}
static auto g_origSurvivorGetGlowColor=&Native;
static void* g_engine=(void*)1;
static void* g_survivorGlowVtable=(void*)1;
static std::atomic_bool g_run{true};
static int engineChecks=0, order=0;
static bool EngInGame(){++engineChecks;return true;}
static bool EngDrawingLoading(){return false;}
static bool SkeetoFeaturesOn(){return true;}
static void ClientUxApplyForceCvars(bool force){assert(force);order=order*10+2;}
static void SaveSettings(){order=order*10+3;}
static bool SurvivorGlowEnsureHook(void*){return true;}
static void Log(const char*){}
''' + wanted + callback + r'''
static bool SurvivorGlowUnhook(){order=order*10+1;g_survivorGlowCount=0;return true;}
''' + edits + tick + r'''
static void Check(Pawn& pawn,float red,float alpha) {
    float r=0,g=0,b=0,a=0;
    Hooked_SurvivorGetGlowColor(&pawn,nullptr,&r,&g,&b,&a);
    assert(r==red && a==alpha);
}
int main(){
    Pawn human{2,0,101}, bot{2,0,101};
    active=&human;
    g_teamHudSlots[0]={true,false,false,2,4,&human};
    g_survivorGlowColor[4]=RGB(255,0,0);
    SurvivorGlowTick(true);
    Check(human,1.f,1.f);
    g_optSurvivorGlowAlways=false;
    Check(human,1.f,0.2f);
    g_optSurvivorGlowAlways=true;
    human.character=8;
    Check(human,0.5f,0.f);
    human.model=302;
    human.character=0;
    Check(human,0.5f,0.f);
    human.team=1;
    Check(human,0.5f,0.f);
    human.team=3;
    Check(human,0.5f,0.2f);
    active=&bot;
    SurvivorGlowTick(true);
    Check(bot,0.5f,0.2f);
    g_teamHudSlots[0].sampledPawn=&bot;
    SurvivorGlowTick(true);
    Check(bot,1.f,1.f);
    Check(human,0.5f,0.2f);
    human={2,0,101};
    active=&human;
    g_teamHudSlots[0].sampledPawn=&human;
    SurvivorGlowTick(true);
    Check(human,1.f,1.f);
    g_worldHudRealism=true;
    Check(human,0.5f,0.2f);

    g_worldHudRealism=false;
    for(auto& color:g_survivorGlowColor) color=-1;
    g_optSurvivorGlowAlways=false;
    order=0;
    SurvivorGlowApplyColor(4,RGB(0,255,0));
    assert(order==23 && !g_survivorGlowNextAt && SurvivorGlowWanted());
    order=0;
    SurvivorGlowToggleAlways();
    SurvivorGlowApplyColor(4,-1);
    assert(order==2323 && SurvivorGlowWanted()); // always-on still owns the renderer
    order=0;
    SurvivorGlowToggleAlways();
    assert(order==123 && !SurvivorGlowWanted()); // release, restore renderer, save
    order=engineChecks=0;
    SurvivorGlowTick(false);
    assert(order==1); // retry cleanup while a hook remains
    g_survivorGlowVtable=nullptr;g_origSurvivorGetGlowColor=nullptr;
    order=engineChecks=0;
    SurvivorGlowTick(false);
    assert(!order && !engineChecks);
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-glow-idle-") as folder:
        compile_run(source, Path(folder))
    print("PASS survivor glow: idle swap, stale slot, Bot and return")


if __name__ == "__main__":
    main()
