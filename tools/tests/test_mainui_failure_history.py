"""Exercise the Paint-side failure history without loading the game."""
from pathlib import Path
import _fixture_paths
import tempfile

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, locate


def test_failure_history():
    source = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
    native = locate("skeeto_mainui_native.cpp").read_text(encoding="utf-8-sig")
    paint = locate("skeeto_mainui_paint_frame.cpp").read_text(encoding="utf-8-sig")
    history = native[native.index("// Paint-owned history"):native.index("const wchar_t* MainUiNoticeText()")]
    history += native[native.index("void MainUiFailureStatus("):native.index("bool MainUiOpenNative(")]
    dispatch_header = locate("skeeto_mainui_dispatch.h").read_text(encoding="utf-8-sig")
    pause = block(dispatch_header, r"^enum class MainUiInputPause") + ";\n" + block(source, r"^void MainUiInterruptInput\(")
    routes = block(paint, r"^bool MainUiAcceptAction\(") + "\n"
    routes += "\n".join(block(source, rf"^static (?:bool|void) {name}\(") for name in (
        "MainUiToggleFlyout", "MainUiFlyoutBack", "MainUiBeginAction", "MainUiDispatchSlot",
        "MainUiCustomDispatch", "MainUiDispatch",
    ))
    config = locate("skeeto_mainui_config.cpp").read_text(encoding="utf-8-sig")
    toggle = block(config, r"^void MainUiToggleServerQuery\(")
    with tempfile.TemporaryDirectory() as tmp:
        cpp = Path(tmp) / "history.cpp"
        cpp.write_text("""
#include "ui_main/skeeto_mainui_native.h"
#include <atomic>
static MainUiActionSource s_dispatch;
const MainUiActionSource& g_mainUiActionSource = s_dispatch;
bool g_mainUiServerHandoff;
#include <cstdio>
#include <cstring>
#include <cassert>
using DWORD = unsigned long;
DWORD now = 100;
DWORD GetTickCount(){return now;}
int g_mainUiNotice = 0;
void RuntimeEvent(const char*, const char*) {}
""" + history + """
constexpr int kMainUiLayoutMax=5, kMainUiCustomItemAction=330, kMainUiCustomItemMax=22;
int g_mainUiCustomPage, g_mainUiCustomMenu, g_mainUiFocus, g_mainUiFlyout;
int g_mainUiFlyAnchor, g_mainUiPressed, g_mainUiPopupAt, g_mainUiPanel;
bool g_mainUiInputSeed, g_mainUiDraw = true;
std::atomic_bool g_mainUiInputReady{true};
struct MainUiLayoutSlot {
    int id, action, parent=-1;
    bool visible=true;
    char parameter[64]{};
};
struct { MainUiLayoutSlot slots[5]; } g_mainUiAppliedLayout{{
    {1001,911},{1002,911},{100,903},{102,903,100},{103,100}
}};
MainUiLayoutSlot* MainUiLayoutFind(int id) {
    for(auto& slot:g_mainUiAppliedLayout.slots) if(slot.id==id) return &slot;
    return nullptr;
}
bool g_optMainUiServerQuery = false;
int saves;
void MainUiSettingsChanged(){++saves;}
""" + toggle + """
void MainUiEditorAddServer(int){}
int MainUiCustomChildren(int* ids){ids[0]=0;ids[1]=1;return 2;}
int MainUiCustomPageSize(){return 1;}
bool failMatch;
void MainUiGameExecute(int action, const char*) {
    assert(action == 911 && (s_dispatch.action == 1001 || s_dispatch.action == 1002));
    if(failMatch) MainUiNativeFailure("panel-missing");
    else MainUiNativeSuccess(false);
}
void MainUiTraceAction(const char*, int){}
bool MainUiEditorActive(){return false;}
void MainUiEditorAction(int){assert(false);}
constexpr int kFriendActionBase=10000, kFriendMore=31, kFriendActionsPerSlot=32;
bool MainUiIsFriendAction(int){return false;}
bool MainUiFriendHitAllowed(int){return false;}
void MainUiFriendsNext(int){assert(false);}
bool MainUiOpenNative(const char*){assert(false); return false;}
void MainUiExpectPopup(MainUiPopupSource){assert(false);}
void MainUiEditorSuspendInput(){assert(false);}
""" + pause + """
void MainUiRestore(){assert(false);}
void EngClientCmdUnrestricted(const char*){assert(false);}
void MainUiHubParameterized(int,const char*){assert(false);}
bool MainUiLayoutParamValid(int,const char*){return false;}
void MainUiServerConnectParameter(const char*,char*,size_t){assert(false);}
static void MainUiToggleFlyout(int, int);
void MainUiDispatchFixed(int action) {
    assert(action == 100);
    MainUiToggleFlyout(action,0);
}
""" + routes + """
void match(int page, bool fail){
    g_mainUiCustomPage=page;
    g_mainUiFlyout=12;
    failMatch=fail;
    MainUiDispatch(330);
}
int main(){
    // Slot 103 resolves to action 100 even though a submenu shares that ID.
    g_mainUiPressed=103;
    g_mainUiFlyout=-1;
    g_mainUiServerHandoff=true;
    g_mainUiInputReady=false;
    MainUiDispatch(103);
    assert(g_mainUiFlyout==-1 && g_mainUiPressed==103 && g_mainUiServerHandoff);
    g_mainUiInputReady=true;
    MainUiDispatch(103);
    assert(g_mainUiFlyout==0 && g_mainUiFlyAnchor==103 && g_mainUiPressed==-1 && !g_mainUiServerHandoff);
    MainUiFlyoutBack();
    assert(g_mainUiFocus==103 && g_mainUiFlyout==-1);
    MainUiDispatch(100);
    assert(g_mainUiCustomMenu==100 && g_mainUiFlyout==12 && g_mainUiFocus==330);
    MainUiDispatch(102);
    assert(g_mainUiCustomMenu==102 && g_mainUiFlyout==12);
    MainUiDispatch(318);
    assert(g_mainUiCustomMenu==100 && !g_mainUiCustomPage && g_mainUiFocus==330);
    MainUiDispatch(319);
    assert(g_mainUiCustomPage==1 && g_mainUiFocus==330);
    MainUiDispatch(318);
    assert(g_mainUiFlyout==-1 && g_mainUiFocus==100);
    int query = 320;
    assert(MainUiCustomDispatch(query) && g_optMainUiServerQuery && saves == 1);
    assert(MainUiCustomDispatch(query) && !g_optMainUiServerQuery && saves == 2);
    char status[256];
    MainUiFailureStatus(status, sizeof(status));
    assert(strstr(status,"last-stage=none"));
    s_dispatch.action=201;
    assert(!MainUiNativeFailure("panel-missing"));
    assert(!MainUiNativeFailure("panel-missing"));
    g_mainUiNotice=0;
    now+=800;
    s_dispatch.action=202;
    MainUiNativeSuccess(false);
    s_dispatch.action=201;
    MainUiNativeSuccess(true);
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"panel-missing action=201 age-ms=800 count=2 recovered=0"));
    MainUiNativeSuccess(false);
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"recovered=1"));
    s_dispatch.action=300;
    s_dispatch.flyout=0;
    MainUiNativeFailure("panel-missing");
    s_dispatch.flyout=1;
    MainUiNativeSuccess(false);
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"count=1 recovered=0 flyout=0"));
    MainUiNativeFailure("panel-missing");
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"count=1 recovered=0 flyout=1"));
    MainUiNativeSuccess(false);
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"recovered=1 flyout=1"));
    match(0,true);
    match(1,false);
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"recovered=0"));
    match(0,false);
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"recovered=1"));
    MainUiNativeFailure("lobby-open");
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"count=1 recovered=0"));
}
""", encoding="utf8")
        exe = cpp.with_suffix(".exe")
        compile_cpp([cpp], exe, includes=[CORE], flags=(*CPP17, "/MT", "/O2"))
        check_fixture(exe)


if __name__ == "__main__":
    test_failure_history()
