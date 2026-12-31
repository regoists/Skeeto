"""Run the production file writer against an isolated game root."""
from pathlib import Path
import tempfile
import subprocess

def test_log():
    source = (Path(__file__).resolve().parents[2]/"src/skeeto/core/bus/skeeto_runtime_log.cpp").read_text(encoding="utf8")
    header = (Path(__file__).resolve().parents[2]/"src/skeeto/core/bus/skeeto_hub_menu_externs.h").read_text(encoding="utf8")
    writer = header[header.index("enum class LogState"):header.index("extern int g_debugLogLaunch")]
    writer += source[source.index("static SRWLOCK s_logLock"):]
    paint=(Path(__file__).resolve().parents[2]/"src/skeeto/core/ui_main/skeeto_mainui_paint_frame.cpp").read_text(encoding="utf8")
    writer += """
unsigned g_mainUiSearchRoot=1;
int g_mainUiSearchVisited=15,g_mainUiSearchHits=1;
bool g_mainUiOwned=false,g_mainUiFault=false,g_hvPanelFaulted=false;
""" + paint[paint.index("static void TraceHomeGate"):paint.index("void MainUiGate(")]
    writer += """
int g_mainUiPanel=0,g_mainUiFlyout=-1,g_mainUiButtonCount=9,g_mainUiPopupChecked=4;
bool g_menuVisible=false,g_menuParked=false,g_mainUiModal=false,g_mainUiModalKeyboard=false;
bool g_mainUiModalMouse=false,g_mainUiServerHandoff=false;
std::atomic<bool> g_mainUiInputReady{true};
""" + paint[paint.index("struct UiTraceBudget"):paint.index("static void TraceBrowserGate")]
    with tempfile.TemporaryDirectory() as tmp:
        cpp = Path(tmp)/"log.cpp"
        cpp.write_text("""
#define _WIN32_WINNT 0x0601
#include <cstdio>
#include <io.h>
#include <fcntl.h>
#include <string>
#include <cstdarg>
#include <cstring>
#include <atomic>
#include <cassert>
#include <windows.h>
#define SKEETO_VERSION "test"
static FILE* g_log=nullptr;
static unsigned flushCount=0;
static int TestFlush(FILE* f){++flushCount;return fflush(f);}
#define fflush TestFlush
static bool failClose=false;
static int TestClose(FILE* f){
    int result=fclose(f);
    return failClose && f==g_log ? EOF : result;
}
#define fclose TestClose
static std::atomic<int> s_logMode{0};
int g_optDebugLog=0,g_debugLogLaunch=0;
void SkeetoGameRoot(char* dir, size_t){strcpy(dir,".");}
""" + source[source.index("bool DebugLogWanted() {"):].splitlines()[0] + "\n" + writer + """
int main(){
    LogOpenIfEnabled();
    for(int i=0;i<45;++i) LogWorkerPump();
    assert(!g_log && flushCount==0);
    assert(GetFileAttributesA("Skeeto_Logs")==INVALID_FILE_ATTRIBUTES);
    assert(CreateDirectoryA("left4dead2",nullptr));
    FILE* mods=fopen("left4dead2/addonlist.txt","w");
    fputs("\\"PRIVATE.vpk\\" \\"1\\"\\n\\"hidden.vpk\\" \\"0\\"\\n",mods);
    fclose(mods);
    FILE* info=fopen("left4dead2/steam.inf","w");
    fputs("PatchVersion=2.2.4.3\\n",info);
    fclose(info);
    g_optDebugLog=2;
    RequestLogMode(2);
    assert(!g_log && RuntimeLogState()==LogState::Pending);
    LogWorkerPump();
    assert(g_log && RuntimeLogState()==LogState::Active);
    const unsigned opened=flushCount;
    for(int i=0;i<19;++i) LogWorkerPump();
    assert(flushCount==opened);
    LogWorkerPump();
    assert(flushCount==opened+1);
    const unsigned initial=s_logBytes;
    AcquireSRWLockExclusive(&s_queueLock);
    Log("full-only");
    MainUiTraceAction("light-hidden",1,1,1);
    TraceDraw("light-hidden");
    TracePopupScan(false);
    ReleaseSRWLockExclusive(&s_queueLock);
    assert(s_dropped.load()==0);
    RuntimeEvent("MainUI","panel-missing");
    RuntimeEvent("MainUI","panel-missing");
    assert(s_logBytes==initial);
    LogWorkerPump();
    assert(s_logBytes>initial);
    const unsigned before=s_logBytes;
    for(int i=0;i<10000;++i) RuntimeEvent("MainUI","panel-missing");
    assert(s_logBytes==before);
    g_debugLogLaunch=1;
    LogOpenIfEnabled();
    const unsigned fullStart=s_logBytes;
    Log("detail=%d",42);
    TraceHomeGate("surface");
    for(int i=0;i<1000;++i) TraceHomeGate("ipanel");
    TraceHomeGate("ready");
    assert(s_batches[s_activeBatch].count==4);
    s_batches[s_activeBatch].times[0]=SYSTEMTIME{2026,12,0,30,9,8,7,654};
    assert(s_logBytes==fullStart);
    LogFlushPending();
    assert(s_logBytes>fullStart);
    LogUiModules();
    for(int i=0;i<1000;++i) TraceDraw("home");
    g_menuVisible=true;
    TraceDraw("menu");
    MainUiTraceAction("press",-1,1,1);
    MainUiTraceAction("release-match",1,1,1);
    MainUiTraceAction("dispatch",1,-1,-1);
    MainUiTraceAction("native-return",1,-1,-1);
    g_mainUiServerHandoff=true;
    g_mainUiModal=true;
    for(int i=0;i<1000;++i) TracePopupScan(true);
    g_mainUiModal=false;
    TracePopupScan(false);
    LogWorkerPump();
    for(int i=0;i<150;++i) Log("burst=%d",i);
    RuntimeEvent("MainUI","gate=popup-api");
    AcquireSRWLockExclusive(&s_queueLock);
    Log("busy");
    ReleaseSRWLockExclusive(&s_queueLock);
    Log("crash filter code=%d",123);
    LogWorkerPump();
    assert(s_logLimit==16*1024*1024);
    Log("name=%s","PRIVATE");
    LogClose();
    assert(!g_log && g_optDebugLog==2);
    g_debugLogLaunch=0;
    g_optDebugLog=0;
    LogOpenIfEnabled();
    assert(!g_log);
    assert(GetFileAttributesA("Skeeto_Logs")!=INVALID_FILE_ATTRIBUTES);

    g_optDebugLog=2;
    LogOpenIfEnabled();
    assert(s_logLimit==4*1024*1024);
    for(int i=0;i<4200;++i) WriteLine(std::string(1000,'x').c_str());
    RuntimeEvent("Core","rotate");
    LogWorkerPump();
    const auto used=s_processBytes;
    s_processBytes=kProcessBudget;
    RuntimeEvent("Core","over-budget");
    LogWorkerPump();
    assert(!g_log && RuntimeLogState()==LogState::Limit);
    s_processBytes=used;
    RequestLogMode(2);
    LogWorkerPump();
    assert(LastLogEnd()==LogState::Limit);
    RuntimeEvent("Core","closing-limit");
    s_processBytes=kProcessBudget;
    RequestLogMode(0);
    LogWorkerPump();
    assert(RuntimeLogState()==LogState::Off && LastLogEnd()==LogState::Limit);
    s_processBytes=used;
    RequestLogMode(1);
    LogWorkerPump();
    assert(RuntimeLogState()==LogState::Active && LastLogEnd()==LogState::Limit);
    failClose=true;
    RequestLogMode(2);
    LogWorkerPump();
    failClose=false;
    assert(RuntimeLogState()==LogState::Active && LastLogEnd()==LogState::Failed);
    LogClose();
    assert(LastLogEnd()==LogState::Off);
    assert(MoveFileA("Skeeto_Logs","saved"));
    fclose(fopen("Skeeto_Logs","wb"));
    g_optDebugLog=1;
    LogOpenIfEnabled();
    assert(!g_log && !DebugLogWanted());
    assert(RuntimeLogState()==LogState::Failed);
    Log("unwritable");
    s_processBytes=kProcessBudget;
    RequestLogMode(2);
    LogWorkerPump();
    assert(RuntimeLogState()==LogState::Limit);
    RequestLogMode(1);
    RequestLogMode(0);
    LogWorkerPump();
    assert(RuntimeLogState()==LogState::Off);
    LogClose();
}
""",encoding="utf8")
        exe=cpp.with_suffix(".exe")
        subprocess.run(["g++","-std=c++17",str(cpp),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],cwd=tmp,check=True)
        logs=list((Path(tmp)/"saved").glob("????-??-??/Skeeto_*.log"))
        assert len(logs)==7, logs
        assert all(x.stat().st_size<=4*1024*1024 for x in logs)
        assert not (Path(tmp)/"skeeto.log").exists()
        data="".join(x.read_text() for x in logs)
        assert "rotate" in data and "UI-R8" in data and "dropped=32 full=31 busy=1" in data and "crash filter code=123" in data and "part=2" in data
        assert "light-hidden" not in data and "UI modules gameui=" in data
        assert data.count("draw=home ")==1 and "draw=menu menu=1" in data
        assert data.count("scan modal=1 browser=1")==1 and "scan modal=0 browser=0" in data
        assert "press action=-1 hit=1 mouse=1" in data and "native-return action=1" in data
        assert data.count("gate=ipanel")==1 and "gate=surface" in data and "gate=ready" in data
        assert "gate=popup-api" in data
        assert any(line.startswith("[09:08:07.654]") and "detail=42" in line for line in data.splitlines())
        assert data.count("session-end")==4 and "over-budget" not in data
        assert "full-only" not in data and "PRIVATE" not in data
        assert "patch=2.2.4.3" in data and "steam-buildid=unknown" in data
        assert "enabled=1 disabled=1" in data and "hidden.vpk" not in data
        assert data.count("panel-missing")==1 and "detail=42" in data
        assert "light" in data and "full" in data

if __name__=="__main__":
    test_log()
