"""Run the throw-voice Paint pump and stock audio paths with fake game boundaries."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp

PREFIX = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <intrin.h>
#include <thread>
#include "shared/skeeto_recv_proxy.h"
#include "clientux/combat/skeeto_throw_voice.h"

static DWORD clockMs=1000;
#define GetTickCount() clockMs
#define SkeetoAnimationMs() clockMs
static std::atomic_bool g_run{true},g_paintInGame{true},g_paintLoading{false};
static std::atomic_uint g_feedbackQueueEpoch{1};
#include "bus/skeeto_paint_pawn.h"
static PaintLocalPawn testPawn{{3}, {-1}, {-1}, {-1}};
const PaintLocalPawn& g_paintPawn = testPawn;
static std::atomic_bool g_engineSoundInternalHooked{true},g_soundStartHooked{true};
static bool g_engineSoundHooked=false, g_optSound=true,g_hudPostMissionQuiet=false;
#include "test_support/hud_visibility.h"
static int g_optSfxVol=58, held=0, emits=0, picks=0, forwarded=0, faults=0;
static bool survivor=true,features=true,loseSlotOnPick=false;
static unsigned catalog=1, available=7;
static const char* pack="ci_test";
static char last[96]{};
static bool SkeetoFeaturesOn(){return features;}
static bool FeedbackLocalSurvivorActive(){return survivor&&g_paintInGame&&!g_paintLoading&&testPawn.index>0;}
static const char* NormSoundSample(const char* p){return p;}
struct DlcFx {char sound[96]{};int soundExtraCount=0;char soundExtra[2][96]{};};
static const char* DlcGetSoundSelected(const char*){return pack;}
static const char* DlcGetSelected(const char*){return "icons";}
static unsigned DlcCatalogGeneration(){return catalog;}
static bool DlcEngineCatalogReady(){return true;}
static bool DlcGameFileExists(const char* path){return !strstr(path,"missing");}
static bool DlcResolveKillVoiceNamed(const char* channel,const char* key,DlcFx* fx){
    assert(!strcmp(channel,"ci"));
    if (!strcmp(pack,"off"))return false;
    const int kind=!strcmp(key,"throw_molotov")?1:!strcmp(key,"throw_pipe")?2:3;
    *fx={};
    if (!(available&skthrowvoice::Mask(kind))) return false;
    if(kind==3){strcpy_s(fx->soundExtra[0],"missing.wav");strcpy_s(fx->soundExtra[1],"throw_vomitjar");fx->soundExtraCount=2;}
    else strcpy_s(fx->sound,kind==2&&!strcmp(pack,"partial")?"missing.wav":key);
    return true;
}
static void __fastcall LocalSound(void*,void*,void*,int source,int channel,const char* name,float vol,
        float,int,int,const float*,const float*,void*,bool,float,int){
    assert(source==-1 && channel>=136 && channel<144 && vol==.58f);
    ++emits;strcpy_s(last,name);
}
enum class SfxEmitBus { KillFeedback, ClientUx };
static void* g_engine=nullptr;
static constexpr int kEmitSoundIdx=5;
static bool g_emitSoundOk=true;
static void* entries[kEmitSoundIdx+1]{};
static void** table=entries;
static void* g_engineSound=nullptr;
static bool DlcPickSound(const DlcFx* fx,char* out,size_t count){
    if(loseSlotOnPick) entries[kEmitSoundIdx]=nullptr;
    ++picks;strcpy_s(out,count,fx->sound[0]?fx->sound:fx->soundExtra[0]);return *out!=0;
}
struct ClientClass {const char* name;uint8_t* table;};
struct PlayerInfo {int userid;char name[32];};
static unsigned long projectile=(4u<<12)|55;
static ClientClass* activeClass;
static int g_offTeam=1;
namespace skmem {
static void NoteFault(uintptr_t){++faults;}
static bool Copy(void* out,const void* src,size_t size){memcpy(out,src,size);return true;}
}
static uint8_t* FindRecvProp(uint8_t* table,const char*){return table;}
static bool IsExec(void* p){return p && p!=&projectile;}
static void* EntGet(int n){return n==55?&projectile:nullptr;}
static void* EntClientClass(int){return activeClass;}
static int EntGetRefHandle(void* entity){return static_cast<int>(*static_cast<unsigned long*>(entity));}
static void* EntFromHandleStrict(int h){return (h>>12)==7?&survivor:nullptr;}
static bool EntRead(void*,int,int* team){*team=2;return true;}
static bool EngPlayerInfo(int i,PlayerInfo* out){out->userid=i;return true;}
static int EngLocal(){return 3;}
static int ClientUxLocalThrowableKind(void**,int* handle){*handle=held?300:0;return held;}
static bool BotNameCopyDisplay(int,PlayerInfo&,wchar_t*,size_t){return true;}
static void Native(const void* data,void*,void* out){*(int*)out=static_cast<const RecvProxyDataPod*>(data)->valueInt;}
static void Foreign(const void*,void*,void*){}
static bool SoundVolumesWanted(){return false;}
static bool IdleFlashMuteActive(){return false;}
static bool SafeMusicHookWanted(){return false;}
static unsigned GunFeelCaptureSession(){return 0;}
static void GunFeelNoteGunfire(unsigned, const char*){assert(false);}
static bool SafeMusicReplaceStockSample(const char*){return false;}
static bool IsFlashlightSample(const char*){return false;}
static float ScaleClassifiedSoundVolume(const char*,float v){return v;}
static float ScaleEmitSoundVolume(int,const char*,float v){return v;}
static void CfMeleeObserve(int,const char*,int){}
static bool SfxObjectName(void* p,char* out,int len){
    return p && strcpy_s(out,len,static_cast<const char*>(p))==0;
}
static void Forward(void*,void*,int,int,const char*,float volume,float,int,int,
                    const float*,const float*,void*,bool,float,int){assert(volume==.9f);++forwarded;}
using EngineSoundEmitFn=decltype(&Forward);
static auto g_origEngineSoundEmitInternal=Forward,g_origEngineSoundEmitLevel=Forward,g_origEngineSoundEmitAtten=Forward;
'''

CASES = r'''
static float start(const char* sample,int source=3,int speaker=-1,int flags=0) {
    alignas(4) unsigned char params[0x40]{};
    float vol=.9f;
    memcpy(params+0x04,&source,4);memcpy(params+0x0c,&sample,4);
    memcpy(params+0x28,&vol,4);memcpy(params+0x30,&flags,4);memcpy(params+0x3c,&speaker,4);
    SkeetoScaleSoundStartVolume(params);
    memcpy(&vol,params+0x28,4);
    return vol;
}
int main() {
    for (int hooks=0; hooks<8; ++hooks) {
        g_engineSoundInternalHooked=(hooks&1)!=0;
        g_engineSoundHooked=(hooks&2)!=0;
        g_soundStartHooked=(hooks&4)!=0;
        assert(SoundVolumeHooksLive()==(hooks!=0));
    }
    g_engineSoundHooked=false;
    const char* molly="*#sound\\player\\survivor\\voice\\coach\\Grenade09.wav";
    const char* pipe="player/survivor/voice/coach/grenade11.wav";
    const char* bile="PLAYER\\SURVIVOR\\VOICE\\producer\\BOOMERJAR07.WAV";
    const char* shared="player/survivor/voice/biker/grenade01.wav";
    alignas(4) uint8_t prop[64]{}, other[64]{};
    auto slot=(RecvVarProxyFn*)(prop+0x20), jarSlot=(RecvVarProxyFn*)(other+0x20);
    *slot=*jarSlot=Native;
    ClientClass classes[]={{"CMolotovProjectile",prop},{"CPipeBombProjectile",prop},{"CVomitJarProjectile",other}};
    for(auto& cc:classes)ThrowNoticeOnClientClass(&cc);
    auto receive=[&](int kind,int owner=3,int serial=7) {
        activeClass=&classes[kind-1];RecvProxyDataPod data{};int out=0;
        data.recvProp=activeClass->table;data.valueInt=owner|(serial<<12);data.objectId=55;
        auto proxy=kind==3?*jarSlot:*slot;
        proxy(&data,&projectile,&out);assert(out==data.valueInt);
    };
    auto equip=[&](int kind){held=kind;ThrowNoticeHudPump();};
    equip(1);assert(start(molly)==.9f && !CfThrowVoiceHooksWanted());
    g_optCfThrowVoice=true;
    // Sound interception can succeed without the separate playback interface.
    equip(1);assert(!g_cfThrowVoiceReady && !CfThrowVoiceHooksWanted() && start(molly)==.9f);
    g_engineSound=&table;
    equip(1);assert(!g_cfThrowVoiceReady && start(molly)==.9f);
    entries[kEmitSoundIdx]=&projectile;
    equip(1);assert(!g_cfThrowVoiceReady && start(molly)==.9f && g_emitSoundOk);
    entries[kEmitSoundIdx]=reinterpret_cast<void*>(&LocalSound);
    equip(1);assert(g_cfThrowVoiceReady && !g_optThrowNoticeHud);
    assert(start(molly)==0 && start(molly)==0 && start(shared)==0);
    assert(start(pipe)==.9f && start(bile)==.9f && start(molly,4)==.9f);
    assert(start(molly,3,4)==.9f && start(molly,-1)==.9f && start(molly,3,3,4)==.9f);
    assert(start("player/survivor/voice/producer/battlecrytank03.wav")==0);
    assert(start("player/survivor/voice/producer/battlecrytank01.wav")==.9f);
    assert(start("player/survivor/voice/coach/grenadelauncher01.wav")==.9f);
    assert(start("weapons/molotov/fire_1.wav")==.9f);
    assert(start("player/survivor/voice/coach/grenade09.wav.bak")==.9f);
    std::thread audio([&]{ assert(start(molly)==0 && start(molly,4)==.9f); });audio.join();
    auto send=[&](auto fn,const char* s){fn(nullptr,nullptr,nullptr,3,2,s,.9f,.2f,0,100,nullptr,nullptr,nullptr,false,0,-1);};
    send(Hooked_EngineSoundEmitInternal,molly);
    g_engineSoundInternalHooked=false;
    send(Hooked_EngineSoundEmitLevel,molly); send(Hooked_EngineSoundEmitAtten,molly); assert(!forwarded);
    send(Hooked_EngineSoundEmitLevel,pipe);send(Hooked_EngineSoundEmitAtten,bile);assert(forwarded==2);
    clockMs+=3200;equip(1);assert(start(molly)==0 && !picks && !emits);
    equip(0);clockMs+=1300;equip(0);assert(start(molly)==.9f && !emits); // canceled

    equip(1);receive(1,4);equip(1);assert(!emits); // teammate
    projectile+=4096;receive(1,3,6);equip(1);assert(!emits); // stale owner
    receive(1);receive(1);equip(0);
    assert(emits==1 && !strcmp(last,"throw_molotov"));
    clockMs+=1100;equip(0);assert(start(molly)==0); // delayed talker scene
    ThrowNoticeHudResetProjectiles();receive(1);equip(0);assert(emits==1);
    projectile+=4096;equip(2);receive(2);equip(0);
    assert(emits==2 && !strcmp(last,"throw_pipe") && start(pipe)==0);
    projectile+=4096;receive(2);equip(0);assert(emits==3); // distinct throw in same frame
    equip(3);assert(start(bile)==0 && start(shared)==0 && start(pipe)==0); // previous pipe still in flight
    clockMs+=1300;equip(3);assert(start(pipe)==.9f && start(bile)==0);
    assert(start("player/survivor/voice/producer/boomerjar02.wav")==.9f);
    projectile+=4096;receive(3);equip(0);assert(emits==4 && !strcmp(last,"throw_vomitjar"));

    pack="partial";equip(2);assert(start(pipe)==.9f);
    projectile+=4096;receive(2);equip(0);assert(emits==4);
    available=1;++catalog;equip(1);equip(3);
    assert(start(bile)==.9f && start(shared)==.9f && start(molly)==0);
    equip(1);assert(start(molly)==0);projectile+=4096;receive(1);
    pack="follow";equip(1);assert(emits==4); // stale pack
    projectile+=4096;receive(1);++g_feedbackQueueEpoch;assert(start(molly)==.9f);
    equip(0);assert(emits==4 && start(molly)==.9f);
    equip(1);testPawn.index=5;assert(start(molly)==.9f);testPawn.index=3;
    survivor=false;assert(start(molly)==.9f);survivor=true;
    projectile+=4096;receive(1);clockMs+=1001;equip(0);assert(emits==4);
    // Failure after the readiness check must immediately release pending speech.
    loseSlotOnPick=true;projectile+=4096;receive(1);equip(0);
    assert(start(molly)==.9f && emits==4 && !g_emitSoundOk && !g_cfThrowVoiceReady);
    loseSlotOnPick=false;
    entries[kEmitSoundIdx]=reinterpret_cast<void*>(&LocalSound);
    equip(1);assert(!CfThrowVoiceHooksWanted() && !g_cfThrowVoiceReady && start(molly)==.9f);
    g_emitSoundOk=true; // fresh engine session for the remaining cases
    g_optSound=false;equip(1);assert(!g_cfThrowVoiceReady && start(molly)==.9f);
    g_optSound=true;g_optSfxVol=0;equip(1);assert(start(molly)==.9f);
    g_optSfxVol=58;testHudVisibility.pauseSampling=true;equip(1);assert(start(molly)==.9f);
    testHudVisibility.pauseSampling=false;g_paintLoading=true;equip(1);assert(start(molly)==.9f);
    g_paintLoading=false;pack="off";equip(1);assert(start(molly)==.9f);
    pack="ci_test";available=7;++catalog;*jarSlot=Foreign;
    g_soundStartHooked=false;g_engineSoundHooked=true;
    equip(3);assert(start(bile)==.9f && faults==1);
    equip(1);send(Hooked_EngineSoundEmitLevel,molly);assert(forwarded==2);
    projectile+=4096;receive(1);equip(0);assert(emits==5);
    clockMs=0xfffffff0u;equip(1);clockMs=500;equip(0);assert(start(molly)==0);
    clockMs=1300;equip(0);assert(start(molly)==.9f);
    equip(1);assert(start(molly)==0);
    toggleVoice();assert(!g_optCfThrowVoice && !g_cfThrowVoiceReady && start(molly)==.9f);
    equip(0);
    assert(*slot==Native && *jarSlot==Foreign && !g_cfThrowVoiceReady && start(molly)==.9f);
}
'''

def main():
    throw = (CORE / "clientux/combat/skeeto_throw_notice.cpp").read_text(encoding="utf-8-sig")
    sound = (CORE / "clientux/system/skeeto_sound_volume_runtime.cpp").read_text(encoding="utf-8-sig")
    engine = (CORE / "bus/helpers/skeeto_engine_sound.cpp").read_text(encoding="utf-8-sig")
    emit = engine[engine.index("using LocalEmitSoundFn"):engine.index("int EngEmitLocalSpatialVoice(")]
    emit = "bool EngEmitLocalSfxBus(const char*,float,SfxEmitBus,int=100);\n" + emit
    production = block(sound, r"^bool SoundVolumeHooksLive\(") + "\n"
    production += throw[throw.index("bool g_optThrowNoticeHud ="):throw.index("void ThrowNoticeHudPaint()")]
    menu = (CORE / "menu/pages/skeeto_hit_feedback_menu.cpp").read_text(encoding="utf-8-sig")
    toggle = menu.split("case HitFeedbackMenuAction::ToggleThrowVoice:",1)[1].split("break;",1)[0]
    production += "\nstatic void toggleVoice(){" + toggle + "}\n"
    hooks = "\n".join(block(sound, pattern) for pattern in (
        r'^static constexpr char SoundPathLower\(',
        r'^static constexpr bool SoundPathStartsWith\(',
        r'^static constexpr bool SoundSourceControlPrefix\(',
        r'^static constexpr const char\* NormalizeSoundSample\(',
        r'^extern "C" void __cdecl SkeetoScaleSoundStartVolume\(',
        r'^static void __fastcall Hooked_EngineSoundEmitLevel\(',
        r'^static void __fastcall Hooked_EngineSoundEmitAtten\(',
        r'^static void __fastcall Hooked_EngineSoundEmitInternal\(',
    ))
    with tempfile.TemporaryDirectory(prefix="skeeto-throw-voice-") as directory:
        work = Path(directory)
        cpp = write_cpp(work / "fixture.cpp", PREFIX + emit + production + hooks + CASES)
        exe = work / "fixture.exe"
        compile_cpp([cpp], exe, flags=("/MT", *CPP17, "/W3", "/WX"), includes=[CORE])
        check_fixture(exe, timeout=10)
    print("PASS throw voice: pre-release mute, projectile-only playback, actors, assets and lifecycle")

if __name__ == "__main__":
    main()
