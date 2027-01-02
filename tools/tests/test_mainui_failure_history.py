"""Exercise the Paint-side failure history without loading the game."""
from pathlib import Path
import subprocess
import tempfile


def test_failure_history():
    source = (Path(__file__).resolve().parents[2] /
              "src/skeeto/core/ui_main/skeeto_mainui_dispatch.cpp").read_text(encoding="utf8")
    history = source[source.index("static struct {", source.index("// Paint-owned history")):
                     source.index("const wchar_t* MainUiFailureHint()")]
    history += source[source.index("void MainUiFailureStatus("):
                      source.index("bool MainUiOpenNative(const char* command) {")]
    home = (Path(__file__).resolve().parents[2] /
            "src/skeeto/core/ui_main/skeeto_mainui_home_view.cpp").read_text(encoding="utf8")
    custom = home[home.index("bool MainUiCustomDispatch("):home.index("void MainUiDrawCustomFlyout(")]
    config = (Path(__file__).resolve().parents[2] /
              "src/skeeto/core/ui_main/skeeto_mainui_config.cpp").read_text(encoding="utf8")
    toggle = config[config.index("void MainUiToggleServerQuery()"):].split("\n}", 1)[0] + "\n}\n"
    with tempfile.TemporaryDirectory() as tmp:
        cpp = Path(tmp) / "history.cpp"
        cpp.write_text("""
#include <cstdio>
#include <cstring>
#include <cassert>
using DWORD = unsigned long;
DWORD now = 100;
DWORD GetTickCount(){return now;}
int g_mainUiNotice = 0;
void RuntimeEvent(const char*, const char*) {}
""" + history + """
constexpr int kMainUiLayoutMax=2, kMainUiCustomItemAction=330, kMainUiCustomItemMax=22;
struct { int customPage, customMenu, focus, flyout, textRevision; } g_mainUiHomeState{};
struct Layout { struct Slot { int id,action; } slots[2]; };
Layout g_mainUiAppliedLayout{{{1001,911},{1002,911}}};
void MainUiCustomBack(){}
bool g_optMainUiServerQuery = false;
int saves;
void MainUiSettingsChanged(){++saves;}
""" + toggle + """
void MainUiEditorAddServer(int){}
int MainUiCustomChildren(int* ids){ids[0]=0;ids[1]=1;return 2;}
int MainUiCustomPageSize(){return 1;}
bool failMatch;
void MainUiLayoutDispatch(int){
    if(failMatch) MainUiNativeFailure("panel-missing");
    else MainUiNativeSuccess(false);
}
""" + custom + """
void match(int page, bool fail){
    g_mainUiHomeState.customPage=page;
    g_mainUiHomeState.flyout=12;
    failMatch=fail;
    s_dispatchAction=330;
    s_dispatchFlyout=-1;
    assert(MainUiCustomDispatch(s_dispatchAction));
}
int main(){
    int query = 320;
    assert(MainUiCustomDispatch(query) && g_optMainUiServerQuery && saves == 1);
    assert(MainUiCustomDispatch(query) && !g_optMainUiServerQuery && saves == 2);
    assert(g_mainUiHomeState.textRevision == 2);
    char status[256];
    MainUiFailureStatus(status, sizeof(status));
    assert(strstr(status,"last-stage=none"));
    s_dispatchAction=201;
    assert(!MainUiNativeFailure("panel-missing"));
    assert(!MainUiNativeFailure("panel-missing"));
    g_mainUiNotice=0;
    now+=800;
    s_dispatchAction=202;
    MainUiNativeSuccess(false);
    s_dispatchAction=201;
    MainUiNativeSuccess(true);
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"panel-missing action=201 age-ms=800 count=2 recovered=0"));
    MainUiNativeSuccess(false);
    MainUiFailureStatus(status,sizeof(status));
    assert(strstr(status,"recovered=1"));
    s_dispatchAction=300;
    s_dispatchFlyout=0;
    MainUiNativeFailure("panel-missing");
    s_dispatchFlyout=1;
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
        subprocess.run(["g++", "-std=c++17", str(cpp), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    test_failure_history()
