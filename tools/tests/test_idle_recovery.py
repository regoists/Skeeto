"""Exercise Paint-owned idle recovery against delayed and overlapping swap events."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, compile_run

source = (CORE / 'clientux/system/skeeto_idle_flashlight.cpp').read_text(encoding='utf-8')
code = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "clientux/system/skeeto_idle_flashlight.h"
static DWORD tick=1000;
#define GetTickCount() tick
bool g_optClientIdleFlashlight=true,g_optClientIdlePersonRestore=true;
std::atomic_bool g_run{true},g_paintInGame{true},g_mapEnterGameThreadResetPending{false};
std::atomic_int g_dbgLocalTeam{2},g_dbgLifeState{0};
int g_localUserId=7,light=0,toggles=0,shoulders=0,firsts=0,resyncs=0;
bool playing=true,third=true,shoulder=true,normal=true;
float brightness=0.25f;
bool SkeetoFeaturesOn(){return true;}
bool EngDrawingLoading(){return false;}
void Log(const char*,...){}
void EngClientCmd(const char* cmd){
 if(!strcmp(cmd,"impulse 100"))++toggles;
 else if(!strcmp(cmd,"thirdpersonshoulder"))++shoulders;
 else if(!strcmp(cmd,"firstperson"))++firsts;
 else assert(false);
}
int EngLocal(){return 1;}
void* EntGet(int){return &light;}
bool IdleViewRestorePlaying(){return playing;}
bool SamplePlayingCamera(void*,bool& a,bool& b){a=third;b=shoulder;return normal;}
void EngClientCmdUnrestricted(const char* cmd){
 if(!strcmp(cmd,"firstperson; thirdpersonshoulder"))++resyncs;
 else EngClientCmd(cmd);
}
bool UnlockConCommand(const char*,int,int){return true;}
void* CvarFind(const char*){return &brightness;}
bool CvarReadPair(void*,int*,float* f){*f=brightness;return true;}
int IdleFlashlightReadOwn(bool strict){return strict&&!playing?-1:light;}
enum class CvarTextResult {Applied};
constexpr int kCvarNativeTextCapacity=256;
CvarTextResult CvarSetNativeClientText(void*,const char* v,char*,size_t){
 brightness=strtof(v,nullptr);return CvarTextResult::Applied;
}
'''
for start,end in [
    ('constexpr int kFCvarDevOnly','DWORD g_idleSwapHudQuietUntil'),
    ('int g_idleFlashWantOn','float g_idleViewAngles'),
    ('static constexpr int kEfDimLight','static int IdleFlashlightReadOwn'),
    ('void IdleFlashlightOnSwap','void IdleViewRestoreReset'),
    ('static void ApplyFlashBrightness','static const SkeetoSettingsField kIdleFlashlightFields'),
    ('static std::atomic_int g_idlePersonRequest','static bool IdleViewLocalObserving'),
]:
    code += source[source.index(start):source.index(end,source.index(start))] + '\n'
code += r'''
void step(DWORD ms=50){tick+=ms;IdlePersonRestorePump();IdleFlashlightPump();}
void swap(bool back,int uid=7){
 const char* ev=back?"bot_player_replace":"player_bot_replace";
 IdlePersonRestoreOnSwap(ev,uid,13);
 IdleFlashlightOnSwap(ev,uid,13);
}
int main(){
 // Missing baseline at first takeover must not poison the following cycle.
 playing=false;swap(true);step();
 playing=true;step();step();
 swap(false,8);step();assert(brightness==0.25f);
 playing=false;swap(false);assert(IdleFlashMuteActive());step();assert(brightness==0.f);
 IdleFlashlightBrightWrite(0.75f);assert(brightness==0.f);
 brightness=0.25f;step();assert(brightness==0.f);
 swap(true);step(300);assert(!shoulders && !toggles);
 playing=true;third=shoulder=false;normal=false;step(100);
 normal=true;step(100);step(100);
 assert(shoulders==1 && !toggles && brightness==0.f);
 // Stale OFF sample, delayed bot ON, delayed impulse acknowledgement.
 light=1;step(100);assert(toggles==1 && brightness==0.f);
 third=shoulder=true;swap(true);step(100);step(100);
 assert(toggles==1 && shoulders==1);
 light=0;step(100);assert(brightness==0.f);
 step(100);assert(brightness==0.75f && toggles==1);
 assert(IdleFlashMuteActive());step(400);assert(!IdleFlashMuteActive());
 // No intervening Paint, state already correct. Hold through delayed updates.
 third=shoulder=false;step();step();swap(false);swap(true);step();
 third=shoulder=true;step(150);assert(firsts==1);
 step(300);assert(brightness==0.f);
 step(100);assert(brightness==0.75f && toggles==1 && firsts==1);
 swap(false);step();assert(brightness==0.f);
 IdleFlashlightRoundBoundary();step();assert(brightness==0.75f && !IdleFlashMuteActive());
 swap(false);step();g_optClientIdleFlashlight=false;step();assert(brightness==0.75f);
 g_optClientIdleFlashlight=true;light=1;step();swap(false);step();
 assert(brightness==0.75f);swap(true);step();light=0;step(150);
 assert(toggles==2);step(4100);assert(!IdleFlashlightStateLive());
 IdlePersonRestoreReset();step();third=shoulder=true;step();
 swap(false);playing=false;step();swap(true);playing=true;third=false;
 step();step(100);step(100);assert(resyncs==1);
 // A round reset followed by a takeover before Paint must discard the old camera.
 IdlePersonRestoreReset();swap(true);step();step(150);assert(resyncs==1);
 // Another idle before acknowledgement starts a new one-toggle budget.
 IdleFlashlightRoundBoundary();light=0;step();swap(false);step();
 light=1;swap(true);step();step(150);assert(toggles==3);
 swap(false);step();swap(true);step();step(150);step(100);assert(toggles==4);
 light=0;step(100);step(100);assert(brightness==0.75f);

 // A pin can end before its external camera blends back to the eyes.
 // Several consecutive external samples must not become shoulder intent.
 g_optClientIdleFlashlight=false;
 shoulders=resyncs=firsts=0;
 IdlePersonRestoreReset();step();
 third=shoulder=false;step();step();
 normal=false;third=true;step();step();
 normal=true;step();step();step();
 swap(false);playing=false;step();
 swap(true);playing=true;third=false;step();step(100);step(250);
 assert(!shoulders && !resyncs && !firsts);

 // The same passive camera can outlast takeover. Wait for it to end
 // before confirming or restoring the player's actual shoulder selection.
 third=shoulder=true;step();step();
 swap(false);playing=false;step();
 swap(true);playing=true;shoulder=false;step();step(150);step(250);
 assert(!shoulders && !resyncs && !firsts);
 third=false;step();step(100);assert(shoulders==1);
 third=shoulder=true;step();step(250);
 assert(shoulders==1 && !resyncs && !firsts);

 // Enabling while already pulled back gives no usable pre-idle sample.
 IdlePersonRestoreReset();step();shoulder=false;step();step();
 swap(false);swap(true);third=false;step();step(150);
 assert(shoulders==1 && !resyncs && !firsts);
}
'''
with TemporaryDirectory(prefix='skeeto-idle-') as folder:
    compile_run(code, Path(folder))
print("PASS idle camera rearm, passive external views, remote ownership, delayed lamp, concurrent brightness and cleanup")
