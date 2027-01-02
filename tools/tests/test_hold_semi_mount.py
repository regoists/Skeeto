"""Exercise the production hold-to-fire Paint gate around mounted weapons."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp

MOCK = r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdint>

static HoldToFireSettings s_holdToFire{true};
static bool g_menuVisible=false;
static bool g_holdSemiUiGate=false, g_holdSemiMacroUp=false, g_holdSemiAacSession=false;
static std::atomic_bool g_run{true}, g_paintInGame{true}, g_paintGameUiVisible{false};
static std::atomic_bool g_holdSemiHookAlive{true}, g_holdSemiPhysDown{true};
static std::atomic_uint g_holdSemiHookEvents{1};
static unsigned g_holdSemiClicks=0, g_holdSemiClickFails=0;
static DWORD g_holdSemiMacroDownAt=0, g_holdSemiNextCycle=50, g_holdSemiLastPressAt=0;
static DWORD g_holdSemiMacroUpAt=0, clockMs=1000;
static constexpr DWORD kHoldSemiAacUpMs=48;
static int g_holdSemiWeaponState=1, g_offTpsMountedGun=0, g_offTpsMountedWeapon=1;
static int ups=0, downs=0, localReads=0, identityReads=0;
static bool reloadWants=false, foreground=true, rejectUp=false;
static uint8_t pawn[2]{};

#define GetTickCount FixtureTick
static DWORD FixtureTick(){ return clockMs; }
static bool SkeetoFeaturesOn(){ return true; }
static int EngLocal(){ ++localReads; return 1; }
static void* EntGet(int){ return pawn; }
static bool EntRead(const void* entity, int off, uint8_t* out){
    if(off < 0 || off >= 2 || !entity) return false;
    *out=static_cast<const uint8_t*>(entity)[off];
    return true;
}
static bool HoldSemiCanInject(){ return foreground; }
static bool HoldSemiInjectMouse(bool down){ if(down) { ++downs; return true; } ++ups; return !rejectUp; }
static void HoldSemiMacroAbort(){ g_holdSemiMacroUp=false; }
static void HoldSemiEnsureHookThread(){}
static void HoldSemiShutdownHookThread(){}
static void HoldSemiPlayerHoldingAttack(int*){}
static void HoldSemiUpdateStatus(bool,bool,int){}
static void HoldSemiRefreshIdentity(){ ++identityReads; }
static void HoldSemiAutoReloadTick(bool active,DWORD){ reloadWants=active; }
static DWORD HoldSemiNextCycleMs(){ return 50; }
static DWORD HoldSemiCycleBaseMs(){ return 50; }
static DWORD HoldSemiReleaseMs(){ return 16; }
"""

CASES = r"""
int main(){
    // A supported pistol stays selected while operating either stock gun.
    pawn[0]=1;
    ClientUxHoldSemiPump();
    assert(ups==0 && downs==0 && identityReads==0);
    pawn[0]=0; pawn[1]=1;
    s_holdToFire.reloadPump=true;
    ClientUxHoldSemiPump();
    assert(ups==0 && downs==0 && !reloadWants);
    s_holdToFire.reloadPump=false;

    // On foot the normal release starts. Mounting in this release window
    // restores the still-held button once, and never starts another pulse.
    pawn[1]=0;
    ClientUxHoldSemiPump();
    assert(g_holdSemiMacroUp && ups==1 && downs==0);
    pawn[1]=1;
    ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && ups==1 && downs==1);
    clockMs+=250;
    ClientUxHoldSemiPump();
    assert(ups==1 && downs==1);

    // No press on surrendering a release if the physical button was released,
    // the game is not foreground, or the menu owns input.
    g_holdSemiMacroUp=true; g_holdSemiPhysDown=false;
    ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && downs==1);
    g_holdSemiPhysDown=true; g_holdSemiMacroUp=true; foreground=false;
    ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && downs==1);
    foreground=true; g_holdSemiMacroUp=true; g_menuVisible=true;
    ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && downs==1);
    g_menuVisible=false;

    // Unknown netvar does not cause input during a map/identity transition.
    pawn[1]=0; g_offTpsMountedWeapon=-1;
    ClientUxHoldSemiPump();
    assert(ups==1 && downs==1);
    g_offTpsMountedWeapon=1;
    ClientUxHoldSemiPump();
    assert(g_holdSemiMacroUp && ups==2);
    clockMs+=17;
    ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && downs==2);

    const int reads=localReads;
    s_holdToFire.enabled=false;
    ClientUxHoldSemiPump();
    assert(localReads==reads && ups==2 && downs==2);

    // Rejected release must neither arm a press nor retry on every Paint.
    s_holdToFire.enabled=true;
    rejectUp=true;
    clockMs+=50;
    const DWORD failedAt=clockMs;
    ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && ups==3 && downs==2 && g_holdSemiClickFails==1);
    for(++clockMs; clockMs-failedAt<50; ++clockMs) ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && ups==3 && downs==2 && g_holdSemiClickFails==1);

    // If the player mounted during the cooldown, no new pulse may start.
    pawn[0]=1;
    rejectUp=false;
    ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && ups==3 && downs==2);

    // Dismounting resumes normally at the next allowed edge.
    pawn[0]=0;
    ClientUxHoldSemiPump();
    assert(g_holdSemiMacroUp && ups==4 && downs==2);
    clockMs+=16;
    ClientUxHoldSemiPump();
    assert(!g_holdSemiMacroUp && ups==4 && downs==3);
}
"""


def check_controls(source, directory):
    # Link the real command and registry to the settings and menu part of the
    # owner. No hook, engine callbacks or synthesized input reach this fixture.
    options = source[source.index("static HoldToFireSettings s_holdToFire"):
                     source.index("static constexpr DWORD kHoldSemiRateBase")]
    settings = source[source.index("static const SkeetoSettingsField kHoldToFireFields"):
                      source.index("void HoldSemiEnableFromCommand")]
    actions = [block(source, rf"^(?:bool|void) {name}\(") for name in (
        "HoldSemiEnableFromCommand", "HoldSemiMenuKey", "HoldSemiMenuAdjust", "ShotgunReloadMenuKey")]
    write_cpp(directory / "hold_controls.inc", "\n".join([options, settings, *actions]))
    (directory / "skeeto_version.generated.h").write_text('#define SKEETO_VERSION_W L"0"\n')
    exe = directory / "controls.exe"
    compile_cpp([Path(__file__).with_name("test_hold_semi_controls.cpp"),
                 CORE / "bus/commands/skeeto_skcmd_hold_viewmodel.cpp",
                 CORE / "settings/skeeto_settings_registry.cpp",
                 CORE / "settings/skeeto_settings_fields.cpp"],
                exe, flags=CPP17, includes=[directory, CORE])
    check_fixture(exe)


if __name__ == "__main__":
    source = locate("skeeto_hold_to_fire.cpp").read_text(encoding="utf-8-sig")
    header = locate("skeeto_hold_to_fire.h").read_text(encoding="utf-8-sig")
    settings = block(header, r"^struct HoldToFireSettings ") + ";\n"
    funcs = source[source.index("enum class HoldSemiMountState"):source.index("static HoldSemiMountState HoldSemiReadMountState")]
    funcs += block(source, r"^static HoldSemiMountState HoldSemiReadMountState\(")
    funcs += block(source, r"^static void HoldSemiYieldAttackToMount\(")
    funcs += block(source, r"^void ClientUxHoldSemiPump\(")
    with TemporaryDirectory(prefix="skeeto-hold-semi-mount-") as tmp:
        directory = Path(tmp)
        test = write_cpp(directory / "fixture.cpp", settings + MOCK + "\n" + funcs + CASES)
        exe = directory / "fixture.exe"
        compile_cpp([test], exe, flags=CPP17)
        check_fixture(exe)
        check_controls(source, directory)
    print("PASS hold-to-fire: mounted flags, physical handoff, unknown state, menu and command saves")
