"""Run the production file writer against an isolated game root."""
from pathlib import Path
import tempfile
import subprocess

def test_log():
    source = (Path(__file__).resolve().parents[2]/"src/skeeto/core/bus/skeeto_runtime_log.cpp").read_text(encoding="utf8")
    writer = '#include "bus/skeeto_runtime_log.h"\n'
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
    core = Path(__file__).resolve().parents[2]/"src/skeeto/core"
    probe = (core/"clientux/system/skeeto_memprobe_runtime.cpp").read_text(encoding="utf8")
    cf = (core/"clientux/combat/skeeto_cf_feedback_runtime.cpp").read_text(encoding="utf8")
    background = (core/"platform/skeeto_background.cpp").read_text(encoding="utf8")
    writer += """
static std::string consoleLine;
static void ConEcho(const char* line){consoleLine=line;}
""" + probe[probe.index("template<class... Args>"):probe.index("void MemProbeReport()")]
    writer += """
static bool ListenIsHost(){return true;}
static void cfStatus(){
    int g_cfFeedbackMode=2;
    std::atomic_int g_cfHudHostEvents{8},g_cfHudClientEvents{13},g_cfHudChargeStatus{18},g_cfHudDropped{4};
""" + cf.split('void SkCmd_CfFeedback(',1)[1].split('if (!strcmp(arg, "status")) {',1)[1].split('int next = g_cfFeedbackMode;',1)[0]
    writer += """
namespace background {
static auto g_log=&Log;
""" + background[background.index("template<class... Args>"):background.index("static DWORD WINAPI DecoderThread(void*);")] + "}\n"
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
    assert(RuntimeLogSelectedMode()==0);
    for(int expected:{2,1,0,2}){
        assert(RuntimeLogCycleMode());
        assert(RuntimeLogSelectedMode()==expected && g_optDebugLog==expected && s_requested.load()==expected);
    }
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
    assert(!RuntimeLogCycleMode() && RuntimeLogSelectedMode()==1 && g_optDebugLog==2);
    assert(s_requested.load()==-1);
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
    Log("[TongueCut]: trial start ent=%d branch=%s dist=%.0f melee=%s cue=%.3f",7,"PRIVATE",20.,"PRIVATE",1.25);
    Log("percent=%%s name=%.32s wide=%ls count=%u","PRIVATE",L"PRIVATE",24u);
    Log("unknown=%.*s",7,"PRIVATE");
    Log("%s","PRIVATE");
    ReportProbe("[memprobe] window %.1fs, %u paint frames, VirtualQuery %u",1.5,60u,19u);
    assert(consoleLine=="[memprobe] window 1.5s, 60 paint frames, VirtualQuery 19");
    ReportProbe("[memprobe]  site skeeto+%08X  queries %u",0x80u,16u);
    cfStatus();
    assert(consoleLine=="[Skeeto CF] mode=2 host=1 host_events=8 client_events=13 charge=18/40 dropped=4");
    background::BgLog("Loading video background: %s (source=%dx%d)","PRIVATE",1920,1080);
    background::BgLog("Background load failed: worker initialization");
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
    s_requested.store(2);
    LogWorkerPump();
    assert(LastLogEnd()==LogState::Limit);
    RuntimeEvent("Core","closing-limit");
    s_processBytes=kProcessBudget;
    s_requested.store(0);
    LogWorkerPump();
    assert(RuntimeLogState()==LogState::Off && LastLogEnd()==LogState::Limit);
    s_processBytes=used;
    s_requested.store(1);
    LogWorkerPump();
    assert(RuntimeLogState()==LogState::Active && LastLogEnd()==LogState::Limit);
    failClose=true;
    s_requested.store(2);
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
    s_requested.store(2);
    LogWorkerPump();
    assert(RuntimeLogState()==LogState::Limit);
    s_requested.store(1);
    s_requested.store(0);
    LogWorkerPump();
    assert(RuntimeLogState()==LogState::Off);
    LogClose();
}
""",encoding="utf8")
        exe=cpp.with_suffix(".exe")
        subprocess.run(["g++","-std=c++17","-I",str(core),str(cpp),"-o",str(exe)],check=True)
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
        assert "[TongueCut]: trial start ent=7 branch=[redacted] dist=20 melee=[redacted] cue=1.250" in data
        assert "percent=%s name=[redacted] wide=[redacted] count=24" in data
        assert "unknown=[details withheld]" in data
        assert "[memprobe] window 1.5s, 60 paint frames, VirtualQuery 19" in data
        assert "[memprobe]  site skeeto+00000080  queries 16" in data
        assert "[Skeeto CF] mode=2 host=1 host_events=8 client_events=13 charge=18/40 dropped=4" in data
        assert "Loading video background: [redacted] (source=1920x1080)" in data
        assert "Background load failed: worker initialization" in data
        assert "patch=2.2.4.3" in data and "steam-buildid=unknown" in data
        assert "enabled=1 disabled=1" in data and "hidden.vpk" not in data
        assert data.count("panel-missing")==1 and "detail=42" in data
        assert "light" in data and "full" in data

if __name__=="__main__":
    test_log()
