"""Exercise actual playback/queue/presentation controls on MSVC x86.

This checks the clock and request contract, not in-game audiovisual acceptance.
"""
import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture
import tempfile
from test_support.harness import ROOT, block
from skeeto_core_paths import locate
from generate_skeeto_version import generate


def check_controls(folder, skcmd):
    dispatch = locate('skeeto_mainui_dispatch.cpp').read_text(encoding='utf-8-sig')
    commands = [block(skcmd, rf'^void SkCmd_Background{name}\(') for name in ('Toggle', 'Reload', 'Next')]
    start = dispatch.index('case 14: EngClientCmdUnrestricted("skeeto_background_toggle")')
    end = dispatch.index('case 19: AudioMixerToggleCategories()', start)
    home = 'static void Home(int action) {switch(action) {\n' + dispatch[start:end] + '}}\n'
    write_cpp(folder / "background_handlers.inc", "\n".join(commands + [home]))
    # Exercise the control handlers without linking the separate Surface presentation.
    menu = locate("skeeto_background_menu.cpp").read_text(encoding="utf-8-sig")
    controls = write_cpp(folder / "background_keys.cpp", menu[:menu.index("void BackgroundEngineMenuPaint(")])
    exe = folder / "controls.exe"
    compile_cpp([Path(__file__).with_name("test_background_controls.cpp"),
                 controls, locate("skeeto_background_controls.cpp"),
                 locate("skeeto_background_settings.cpp"), locate("skeeto_settings_registry.cpp"),
                 locate("skeeto_settings_fields.cpp")], exe, flags=(*CPP17, "/D_CRT_SECURE_NO_WARNINGS"),
                includes=[CORE, folder])
    check_fixture(exe)


def run():
    cpp = (ROOT / 'src/skeeto/core/platform/skeeto_background.cpp').read_text(encoding='utf-8-sig')
    home_view = locate('skeeto_mainui_home_view.cpp').read_text(encoding='utf-8-sig')
    sliders = locate('skeeto_mainui_sliders.cpp').read_text(encoding='utf-8-sig')
    proxy = locate('skeeto_client_runtime.cpp').read_text(encoding='utf-8-sig')
    skcmd = locate('skeeto_skcmd_background.cpp').read_text(encoding='utf-8-sig')
    source = r'''
#include <Windows.h>
#include <atomic>
#include <vector>
#include <utility>
#include <cassert>
#include <cstdio>
#include <float.h>
#include "platform/skeeto_background.h"
#include "ui_main/skeeto_mainui_hits.h"
#include "shared/skeeto_fcvar_bits.h"
struct DlcCacheExtract {};
static void DlcCacheExtractCancel(DlcCacheExtract*) {}
'''
    source += cpp[cpp.index('constexpr int kAssetMax'):cpp.index('static DWORD WINAPI DecoderThread(void*);')]
    source += r'''
static LONGLONG clockNow=100000000;
static LONGLONG VideoClock100ns(){return clockNow;}
static int type=SKEETO_BG_VIDEO_MP4;
int SkeetoBackgroundCurrentType(){return type;}
int SkeetoBackgroundFitMode(){return 0;}
'''
    for pattern in [r'^static void ClearFrames\(', r'^static unsigned int PlaybackSeekRequest\(',
                    r'^static bool QueueVideoFrame\(', r'^SkeetoBackgroundPlayback SkeetoBackgroundGetPlayback\(',
                    r'^bool SkeetoBackgroundSetPaused\(', r'^bool SkeetoBackgroundSeek\(',
                    r'^bool SkeetoBackgroundAcquireFrame\(']:
        source += block(cpp, pattern)
    source += r'''
static struct {
 MainUiLayoutSlot slots[3]{};
 int count=3;
 unsigned revision=0;
} g_mainUiAppliedLayout;
static int g_mainUiPanel=0,g_mainUiFlyout=-1;
static bool g_mainUiEditing=false;
static bool MainUiEditorActive(){return g_mainUiEditing;}
static MainUiHitList hits;
static int g_mainUiPlaybackDragId=-1;static double g_mainUiPlaybackFraction=0;
static std::atomic_int g_backgroundPauseRequest{-1};
static int echoes=0;
static void ConEcho(const char*){++echoes;}
static int CmdArgC(const int* cmd){return cmd[0];}
static bool SkCmdParseBoundedAt(const int* cmd,int,int lo,int hi,int* out){if(cmd[1]<lo||cmd[1]>hi)return false;*out=cmd[1];return true;}
'''
    dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
    model = locate("skeeto_mainui_layout_model.cpp").read_text(encoding="utf-8-sig")
    source += '#include "ui_main/skeeto_mainui_home_view.h"\n'
    source += block(model, r"^MainUiFlyoutGrid MainUiFlyoutFor\(")
    source += dispatch[dispatch.index("static MainUiCustomPage s_customPage"):dispatch.index("static void MainUiToggleFlyout(")]
    source += block(home_view, r"^MainUiLayoutSlot\* MainUiLayoutFind\(")
    source += block(home_view, r"^static const MainUiLayoutSlot\* MainUiSliderSlot\(")
    for name in ['MainUiPlaybackSlider', 'MainUiPlaybackStep']:
        source += block(home_view, r'^(?:bool|void) ' + name + r'\(')
    source += block(sliders, r'^void MainUiPlaybackDrag\(')
    source += block(skcmd, r'^void SkCmd_BackgroundPause\(')
    source += r'''
static DWORD cvarTick=1000;
static int cvarFlags=0,cvarReads=0,cvarWrites=0;
static float cvarValue=2;
static char lastCommand[128]{};
static void* CvarFind(const char* name){return !strcmp(name,"volume")?&cvarValue:nullptr;}
static int CvarFlagsOf(void*){return cvarFlags;}
static bool CvarReadPair(void*,int*,float* out){++cvarReads;*out=cvarValue;return true;}
static void EngClientCmd(const char* cmd){++cvarWrites;strcpy_s(lastCommand,cmd);}
#define GetTickCount() cvarTick
'''
    source += block(sliders, r'^struct MainUiSliderCache \{') + ';\n'
    source += 'static MainUiSliderCache g_mainUiCvarCache[kMainUiLayoutMax]{};\n'
    source += block(sliders, r'^static MainUiSliderCache\* MainUiCvarCache\(')
    source += block(sliders, r'^void MainUiSetCvarSlider\(')
    source += '\n#undef GetTickCount\n'

    source += r'''
static unsigned serial=0;
static void queue(LONGLONG media,LONGLONG src){std::vector<unsigned char> pixels(16,1);assert(QueueVideoFrame(pixels,2,2,media,src,g_seekEpoch,g_generation,&serial,true,12));}
static void acquire(){SkeetoBackgroundFrame frame{};assert(SkeetoBackgroundAcquireFrame(&frame));assert(frame.width==2&&frame.height==2);}
static void CheckCvarSlider(){
 auto& slot=g_mainUiAppliedLayout.slots[0];
 strcpy_s(slot.parameter,"volume 0 10 1");
 assert(MainUiCvarCache(slot)->value==2 && cvarReads==1);
 MainUiSetCvarSlider(slot,0.55f,0,true,false);
 assert(cvarWrites==1 && !strcmp(lastCommand,"volume 6"));
 cvarTick+=30;
 MainUiSetCvarSlider(slot,0.8f,0,true,false);
 assert(cvarWrites==1 && cvarReads==1);
 MainUiSetCvarSlider(slot,0.8f,0,true,true);
 MainUiSetCvarSlider(slot,0.8f,0,true,true);
 assert(cvarWrites==2 && !strcmp(lastCommand,"volume 8"));
 cvarFlags=kFCvarCheat; cvarTick+=250;
 MainUiSetCvarSlider(slot,0.9f,0,true,true);
 assert(cvarWrites==2 && cvarReads==1);
 cvarFlags=0;
 strcpy_s(slot.parameter,"volume 0 10 2");
 ++g_mainUiAppliedLayout.revision;
 MainUiSetCvarSlider(slot,0,1,false,false);
 assert(cvarReads==2 && cvarWrites==3 && !strcmp(lastCommand,"volume 4"));
}
int main(){
 CheckCvarSlider();
 for(int i=0;i<3;++i){
  auto& slot=g_mainUiAppliedLayout.slots[i];slot=MainUiLayoutBlank();
  slot.id=709+i;slot.action=i==1?928:929;slot.parent=i==2?800:-1;
 }
 hits.Add(0,0,240,46,709);
 InitializeCriticalSection(&g_lock);g_lockReady=true;g_enabled=true;g_menuActive=true;
 g_wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);g_audioWake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
 g_playbackDuration=600000000;g_playbackSeekable=true;
 queue(0,0);acquire();queue(1000000,1000000);queue(2000000,2000000);
 const auto serialBefore=g_render.serial;assert(SkeetoBackgroundSetPaused(true));
 const auto base=g_videoClockBase;clockNow+=300000000;acquire();assert(g_render.serial==serialBefore);
 assert(SkeetoBackgroundGetPlayback().paused);assert(SkeetoBackgroundSetPaused(true));
 assert(SkeetoBackgroundSetPaused(false));assert(g_videoClockBase==base+300000000);
 acquire();assert(g_render.serial==serialBefore);clockNow+=1000000;acquire();assert(g_render.sourceTime==1000000);
 // Latest seek wins; queued and in-flight frames from the previous epoch cannot leak.
 assert(SkeetoBackgroundSetPaused(true));unsigned oldEpoch=g_seekEpoch;
 assert(SkeetoBackgroundSeek(200000000));assert(SkeetoBackgroundSeek(300000000));
 LONGLONG target=0;assert(PlaybackSeekRequest(&target)==g_seekEpoch&&target==300000000);
 assert(g_videoQueueCount==0&&g_videoClockBase==0);
 std::vector<unsigned char> stale(16,1);assert(!QueueVideoFrame(stale,2,2,0,0,oldEpoch,g_generation,&serial,true,12));
 queue(0,target);acquire();assert(g_render.sourceTime==target&&SkeetoBackgroundGetPlayback().paused);
 queue(1000000,target+1000000);clockNow+=100000000;acquire();assert(g_render.sourceTime==target);
 assert(SkeetoBackgroundSetPaused(false));clockNow+=1000000;acquire();assert(g_render.sourceTime==target+1000000);
 assert(SkeetoBackgroundSeek(-999));PlaybackSeekRequest(&target);assert(target==0);
 assert(SkeetoBackgroundSeek(999999999));PlaybackSeekRequest(&target);assert(target==599000000);
 // Non-MP4/inactive/disabled/unsupported controls are inert.
 type=SKEETO_BG_IMAGE;assert(!SkeetoBackgroundSetPaused(true)&&!SkeetoBackgroundSeek(1));type=SKEETO_BG_VIDEO_BIK;assert(!SkeetoBackgroundGetPlayback().available);type=SKEETO_BG_VIDEO_MP4;
 g_menuActive=false;assert(!SkeetoBackgroundSetPaused(true));g_menuActive=true;
 g_enabled=false;assert(!SkeetoBackgroundSetPaused(true));g_enabled=true;
 g_playbackSeekable=false;assert(!SkeetoBackgroundSeek(1));g_playbackSeekable=true;
 g_loadFailed=true;assert(!SkeetoBackgroundGetPlayback().available);g_loadFailed=false;
 const unsigned workerEpoch=g_seekEpoch;ClearFrames(false);assert(g_seekEpoch!=workerEpoch&&g_seekTarget==0&&g_playbackDuration==600000000);
 assert(SkeetoBackgroundSeek(400000000));assert(g_seekEpoch!=workerEpoch);PlaybackSeekRequest(&target);assert(target==400000000);
 // Production progress input: previews do not seek; a release submits once.
 assert(MainUiPlaybackSlider(709)&&!MainUiPlaybackSlider(710));const unsigned beforeDrag=g_seekEpoch;
 for(int x=0;x<300;x+=10)MainUiPlaybackDrag(hits,709,x,false);
 assert(g_seekEpoch==beforeDrag&&g_mainUiPlaybackDragId==709&&g_mainUiPlaybackFraction==1);
 MainUiPlaybackDrag(hits,709,120,true);assert(g_seekEpoch==beforeDrag+1&&g_mainUiPlaybackDragId==-1);PlaybackSeekRequest(&target);assert(target==300000000);
 g_render.sourceTime=100000000;MainUiPlaybackStep(709,1);PlaybackSeekRequest(&target);assert(target==150000000);
 MainUiPlaybackStep(709,-1);PlaybackSeekRequest(&target);assert(target==50000000);
 MainUiSelectCustomPage(800);g_mainUiFlyout=12;assert(MainUiPlaybackSlider(kMainUiCustomItemAction));g_mainUiEditing=true;assert(!MainUiPlaybackSlider(kMainUiCustomItemAction));g_mainUiEditing=false;
 g_mainUiPanel=1;assert(MainUiPlaybackSlider(929)&&!MainUiPlaybackSlider(928)&&!MainUiPlaybackSlider(kMainUiCustomItemAction));g_mainUiPanel=2;assert(!MainUiPlaybackSlider(929));g_mainUiPanel=0;
 g_mainUiFlyout=-1;g_mainUiAppliedLayout.slots[2].visible=0;
 MainUiSelectCustomPage(800);g_mainUiFlyout=12;assert(!MainUiPlaybackSlider(kMainUiCustomItemAction));
 g_mainUiFlyout=-1;g_mainUiAppliedLayout.slots[2].visible=1;
 g_playbackSeekable=false;const unsigned unavailable=g_seekEpoch;MainUiPlaybackDrag(hits,709,240,true);assert(g_seekEpoch==unavailable);g_playbackSeekable=true;
 // Console callback only publishes bounded intent, without touching playback.
 int command[]={1,0};SkCmd_BackgroundPause(command);assert(g_backgroundPauseRequest==2);
 command[0]=2;SkCmd_BackgroundPause(command);assert(g_backgroundPauseRequest==0);command[1]=1;SkCmd_BackgroundPause(command);assert(g_backgroundPauseRequest==1);
 command[1]=2;SkCmd_BackgroundPause(command);assert(g_backgroundPauseRequest==1&&echoes==1);command[0]=3;SkCmd_BackgroundPause(command);assert(echoes==2);
 ClearFrames();assert(!g_playbackPaused&&g_seekEpoch==0&&g_videoQueueCount==0&&g_playbackDuration==0);
 CloseHandle(g_wake);CloseHandle(g_audioWake);DeleteCriticalSection(&g_lock);
 puts("PASS: pause clock, idempotence, resume cadence, seek coalescing, stale-frame rejection, paused preview, bounds, lifecycle gates and Cvar slider cache");
}
'''
    with tempfile.TemporaryDirectory(prefix='skeeto-playback-') as temp:
        folder = Path(temp)
        generate(ROOT / "VERSION.txt", folder / "skeeto_version.generated.h")
        check_controls(folder, skcmd)
        cpp = write_cpp(folder / "fixture.cpp", source)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=(*CPP17, "/W4", "/wd4505", "/wd4189", "/wd4101"), includes=[CORE])
        check_fixture(exe)

if __name__ == '__main__':
    run()
