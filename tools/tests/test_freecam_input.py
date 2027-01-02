"""Run the FreeCam flight and Paint lifecycle against a local ClientMode table."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, block, compile_run


BOUNDARY = r"""
#include "view/skeeto_tps_aim.h"
#include "view/skeeto_freecam.h"
#include "view/skeeto_freecam_fpb.h"
#include "menu/pages/skeeto_combat_visual_menu.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include <cassert>
#include <cstring>

bool g_optClientTpsAim=false, g_optFreeCam=true, g_optFreeCamHideVm=true;
std::atomic<bool> g_run{true}, g_mapEnterGameThreadResetPending{false};
static bool g_menuVisible=false, g_hudPostMissionQuiet=false, inGame=true, loading=false;
static DWORD g_paintTid=GetCurrentThreadId(), tick=10;
#define GetTickCount() tick
#include "settings/skeeto_settings_file_save.cpp"
static bool allowed=true;
static int policyChecks, stops, saves, clicks;
static bool SkeetoFeaturesOn() { ++policyChecks; return allowed; }
static const char* arg="";
int CmdArgC(const int*) { return *arg ? 2 : 1; }
const char* CmdArg(const int*,int i) { assert(i==1);return arg; }
void ConEcho(const char*) {}
static void Command(const char* value) { arg=value;SkCmd_FreeCam(nullptr); }
int g_menuPage=kMenuPageFreeCam,g_menuSub=0;
void MenuNavigate(int,int,int) { assert(false); }
void EngClientCmd(const char*) { ++clicks; }
void SaveSettings() { ++saves; }
static bool EngInGame() { assert(g_optFreeCam); return inGame; }
static bool EngDrawingLoading() { return loading; }
static bool EngGameUiVisible() { return false; }

static void* table[31]{};
static int foreign;
int g_freeCamSpeed=1000;
#include "test_support/game_window_fixture.h"
namespace skedit { bool Active(){return false;} }
#define GetForegroundWindow() testGameWindow
#define GetAsyncKeyState(x) 0
static void EngSetViewAngles(float*) {}
static bool FreeCamReadable(const void* p, size_t) { return p != nullptr; }
static void __fastcall nativeView(void*,void*,void*) {}
static bool __fastcall nativeVm(void*,void*) { return true; }
bool TpsAimIsPrimaryMode(void* self) { return self==table; }
static void TpsAimClear() {}
static ClientModeState input=ClientModeState::Waiting;
static bool viewSupported=true, vmSupported=true;
ClientModeInput CurrentClientModeInput() {
    return {input, input==ClientModeState::Ready ? table : nullptr, viewSupported, vmSupported};
}
namespace skmem {
static bool writable=true;
static bool Write(void* dst,const void* src,size_t bytes) {
    if (!writable) return false;
    assert(bytes==24);
    std::memcpy(dst,src,bytes);
    return true;
}
static bool Copy(void* dst, const void* src, size_t bytes) {
    assert(src==table+19 || src==table+30);
    assert(bytes==sizeof(void*));
    std::memcpy(dst,src,bytes);
    return true;
}
}
static bool IsExec(void* p) { return p!=nullptr; }
void Log(const char*,...) {}
#define GetModuleHandleExA(...) TRUE
static void __fastcall Hooked_FreeCamOverrideView(void*,void*,void*);
static bool __fastcall Hooked_FreeCamShouldDrawViewModel(void*,void*);
static bool FreeCamSwapSlot(void** slot, void* expected, void* next) {
    assert(slot==table+19 || slot==table+30);
    if (*slot!=expected) return false;
    *slot=next;
    return true;
}
"""

CASES = r"""
static void Paint(ClientModeState next) {
    input=next;
    tick+=1001;
    FreeCamPaintPump();
}
static void Stopped() {
    assert(!g_freeCamPending && !g_freeCamFlying && !g_freeCamDrawOpen);
    assert(!g_freeCamHaveAim && !g_freeCam.ready && !g_freeCamMouse.x && !g_freeCamMouse.y);
}
static void View(float weaponFov, void* self=table) {
    struct Setup {
        int pad0[4], w, pad1, h, pad2[6];
        float fov, vm, pos[3], angles[3], nearZ, farZ;
    } v{};
    static_assert(sizeof(v)==92);
    v.w=1920; v.h=1080; v.fov=90; v.vm=weaponFov;
    v.nearZ=2; v.farZ=9000; v.angles[2]=1;
    Hooked_FreeCamOverrideView(self,nullptr,&v);
    assert(v.angles[2]==(self==table && weaponFov==65 && !g_freeCamPaused && skmem::writable ? 0 : 1));
}
static void CheckInput(bool locked) {
    FreeCamCmd cmd{};
    cmd.number=1; cmd.forward=200; cmd.buttons=1; cmd.angles[1]=88; cmd.mousedx=10;
    const auto raw = cmd;
    Move(&cmd);
    if (locked) {
        assert(!cmd.buttons && cmd.forward==0 && !cmd.mousedx && g_freeCamHaveAim);
    } else {
        assert(!memcmp(&cmd,&raw,sizeof(cmd)) && !g_freeCamHaveAim);
    }
}
static void Flying() {
    View(65);
    assert(g_freeCamFlying && !g_freeCamPending && g_freeCamDrawOpen);
    assert(g_freeCamViewHooked && table[19]==(void*)&Hooked_FreeCamOverrideView);
}
static void Disable() {
    FreeCamChangeEnabled(false);
    Paint(ClientModeState::Waiting);
    Stopped();
    assert(g_freeCamState==FreeCamState::Off);
    assert(!g_freeCamViewHooked && !g_freeCamVmHooked);
}
static void CheckControls() {
    for (int mask=0;mask<16;++mask) {
        g_optClientTpsAim=(mask&1)!=0;
        FreeCamChangeEnabled((mask&2)!=0);
        g_run=(mask&4)!=0;
        allowed=(mask&8)!=0;
        policyChecks=0;
        assert(ClientModeMoveWanted()==((mask&3)!=0 && (mask&12)==12));
        assert(policyChecks==int((mask&3)!=0 && g_run));
    }
    g_optClientTpsAim=false;

    // Flight-only binds must not move a deadline already owned by another edit.
    RequestDeferredSettingsSave(500);
    for (tick=200;tick<1500;tick+=100) {
        Command(tick%200 ? "toggle" : "");
        assert(ConsumeDeferredSettingsSaveIfDue()==(tick==500));
    }
    assert(g_freeCamPending);
    Command("toggle");
    Command("1");
    loading=true;
    Command("");
    loading=false;
    assert(!DeferredSettingsSavePending() && !g_freeCamPending);

    tick=2000;Command("0");
    const int before=stops;
    tick=2100;Command("0");
    assert(!g_optFreeCam && stops==before+1);
    tick=2399;assert(!ConsumeDeferredSettingsSaveIfDue());
    tick=2400;assert(ConsumeDeferredSettingsSaveIfDue());
    tick=2500;Command("");
    assert(g_optFreeCam && g_freeCamPending);
    tick=2600;Command("toggle");
    tick=2900;assert(ConsumeDeferredSettingsSaveIfDue() && !g_freeCamPending);
    tick=3200;Command("0");
    tick=3300;Command("1");
    tick=3600;assert(!ConsumeDeferredSettingsSaveIfDue());
    tick=3700;assert(ConsumeDeferredSettingsSaveIfDue());

    assert(FreeCamMenuKey(1) && !g_optFreeCam && saves==1);
    assert(FreeCamMenuKey(4) && !g_freeCamPending && !g_optFreeCam && saves==1);
    assert(FreeCamMenuKey(1) && g_optFreeCam && saves==2 && clicks==3);
    assert(FreeCamMenuKey(4) && g_freeCamPending && saves==2);
    assert(FreeCamMenuKey(4) && !g_freeCamPending && saves==2);
    g_freeCamSpeed=2500;
    assert(FreeCamMenuAdjust(1) && saves==2);
    assert(FreeCamMenuAdjust(-1) && g_freeCamSpeed==2450 && saves==3);
    g_freeCamSpeed=30;
    assert(FreeCamMenuAdjust(-1) && saves==3);
    g_freeCamSpeed=1000;
    Stopped();
}
int main() {
    CheckControls();
    using State=ClientModeState;
    table[19]=(void*)&nativeView;
    table[30]=(void*)&nativeVm;

    // The first bind can request flight before the shared input path is ready.
    FreeCamToggleFlying();
    assert(g_freeCamPending && !g_freeCamFlying);
    for (int i=0; i<65; ++i) Paint(State::Waiting);
    assert(g_freeCamPending && !g_freeCamFlying && !g_freeCamDrawOpen);
    assert(table[19]==&nativeView && table[30]==&nativeVm);
    Paint(State::Ready);
    CheckInput(false); // Hooks installed, no usable view yet.
    View(65,&foreign);
    CheckInput(false);
    for (int i=0; i<20; ++i) {
        View(5);
        Paint(State::Ready);
        CheckInput(false);
        assert(g_freeCamPending && !g_freeCamFlying && !g_freeCamDrawOpen);
        assert(Hooked_FreeCamShouldDrawViewModel(table,nullptr));
    }
    g_menuVisible=true;
    Paint(State::Ready);
    View(65);
    CheckInput(false);
    g_menuVisible=false;
    Paint(State::Ready);
    Flying();
    CheckInput(true);
    assert(!Hooked_FreeCamShouldDrawViewModel(table,nullptr));
    g_menuVisible=true;
    Paint(State::Ready);
    View(65);
    CheckInput(true);
    assert(g_freeCamState==FreeCamState::Paused && !g_freeCamMouse.x);
    g_menuVisible=false;
    Paint(State::Ready);
    View(5); // Already active, then the main view becomes unavailable.
    CheckInput(false);
    assert(!g_freeCamDrawOpen && !g_freeCamMouse.x);
    assert(Hooked_FreeCamShouldDrawViewModel(table,nullptr));
    Flying();
    CheckInput(true);
    Hooked_FreeCamOverrideView(table,nullptr,nullptr);
    CheckInput(false);
    FreeCamToggleFlying();
    Stopped();
    skmem::writable=false;
    FreeCamToggleFlying();
    Paint(State::Ready);
    View(65);
    CheckInput(false);
    Stopped();
    assert(g_freeCamState==FreeCamState::Conflict);
    Disable();
    skmem::writable=true;
    FreeCamChangeEnabled(true);
    FreeCamToggleFlying();
    Paint(State::Ready);
    Flying();
    assert(g_freeCamVmHooked);
    g_freeCamHaveAim=g_freeCam.ready=true;
    g_freeCamMouse.Push(42,21);
    Paint(State::Conflict);
    Stopped();
    assert(g_freeCamState==FreeCamState::Conflict);
    assert(table[19]==&nativeView && table[30]==&nativeVm);

    for (auto state : {State::Unsupported, State::Ready}) {
        Disable();
        FreeCamChangeEnabled(true);
        viewSupported=state!=State::Ready;
        FreeCamToggleFlying();
        Paint(state);
        Stopped();
        assert(g_freeCamState==FreeCamState::Unsupported);
        assert(table[19]==&nativeView && table[30]==&nativeVm);
    }
    Disable();
    viewSupported=true;
    FreeCamChangeEnabled(true);
    FreeCamToggleFlying();
    Disable(); // Closed before the first Paint.
    FreeCamChangeEnabled(true);
    Paint(State::Waiting);
    Stopped();
    FreeCamToggleFlying();
    Paint(State::Waiting);
    FreeCamToggleFlying();
    Paint(State::Ready);
    Stopped(); // A second keypress cancelled the queued request.

    FreeCamToggleFlying();
    Paint(State::Ready);
    Flying();
    Paint(State::Waiting); // An active camera loses input ownership.
    Stopped();
    Paint(State::Ready);
    Stopped();
    FreeCamToggleFlying();
    Paint(State::Ready);
    Flying();
    loading=true;
    Paint(State::Waiting);
    Stopped();
    loading=false;
    FreeCamToggleFlying();
    Paint(State::Waiting);
    FreeCamEndSession(); // LevelInit can run before another Paint.
    Paint(State::Ready);
    Stopped();
    FreeCamToggleFlying();
    Paint(State::Ready);
    Flying();
    inGame=false;
    Paint(State::Waiting);
    Stopped();
    inGame=true;
    Paint(State::Ready);
    Stopped();

    // Successful enable cycles must not exhaust an accumulated retry budget.
    for (int i=0; i<65; ++i) {
        Disable();
        assert(table[19]==&nativeView && table[30]==&nativeVm);
        FreeCamChangeEnabled(true);
        FreeCamToggleFlying();
        Paint(State::Ready);
        Flying();
    }

    Disable();
    FreeCamChangeEnabled(true);
    FreeCamToggleFlying();
    Paint(State::Ready);
    Flying();
    // The menu and console disable the option and stop flight before Paint.
    assert(FreeCamMenuKey(1) && !g_optFreeCam);
    Stopped();
    Disable();
    assert(table[19]==&nativeView && table[30]==&nativeVm);

    vmSupported=false; // Optional hide-weapon support is unavailable.
    FreeCamChangeEnabled(true);
    FreeCamToggleFlying();
    Paint(State::Ready);
    Flying();
    assert(!g_freeCamVmHooked && table[30]==&nativeVm);
    vmSupported=true;
    table[30]=&foreign;
    Paint(State::Ready);
    Flying();
    assert(!g_freeCamVmHooked && table[30]==&foreign);
    table[19]=&foreign;
    Paint(State::Ready);
    Stopped();
    assert(g_freeCamState==FreeCamState::Conflict && table[19]==&foreign);
    Disable();
    assert(table[19]==&foreign && table[30]==&foreign);
}
"""


if __name__ == "__main__":
    impl = (CORE / "view/skeeto_freecam_fpb.cpp").read_text(encoding="utf-8-sig")
    state = impl[impl.index("enum class FreeCamState"):impl.index("static bool FreeCamReadable(")]
    draw = "static void FreeCamSetDrawLocal(bool enable) { if (!enable) ++stops; g_freeCamDrawOpen=enable; }\n"
    controls = impl[impl.index("static bool FreeCamWanted("):impl.index("const wchar_t* FreeCamStateText(")]
    release = impl[impl.index("static void FreeCamUnhookView("):impl.index("static void FreeCamSetDrawLocal(bool enable) {")]
    paint = impl[impl.index("void FreeCamApplyCreateMove("):impl.index("void SkCmd_FreeCam(")]
    tps = (CORE / "view/skeeto_tps_aim.cpp").read_text(encoding="utf-8-sig")
    gate = tps[tps.index("if (g_optFreeCam && g_freeCamFlying)"):tps.index("if (!g_optClientTpsAim || g_offTpsMoveType")]
    move = "bool Move(void* command) { constexpr bool nativeReturn=true; " + gate + "return true; }\n"
    menu = (CORE / "menu/pages/skeeto_combat_visual_menu.cpp").read_text(encoding="utf-8-sig")
    actions = "\n".join([block(impl, r"^void SkCmd_FreeCam\("), block(menu, r"^bool FreeCamMenuKey\("),
                         block(menu, r"^bool FreeCamMenuAdjust\(")])
    with TemporaryDirectory(prefix="skeeto-freecam-input-") as folder:
        compile_run(BOUNDARY + state + draw + controls + release + paint + move + actions + CASES, Path(folder))
    print("PASS FreeCam input readiness, cancellation, recovery, teardown and foreign slot ownership")
