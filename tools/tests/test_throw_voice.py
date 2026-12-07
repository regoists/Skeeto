"""Exercise the production throw-callout decision without the game engine."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp

PREFIX = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstring>
#include "clientux/combat/skeeto_throw_voice.h"

static DWORD clockMs=1000,g_paintTid=0;
#define GetTickCount() clockMs
static std::atomic_bool g_cfThrowVoiceReady{false},g_run{true},g_paintInGame{true},g_paintLoading{false};
static std::atomic_uint g_feedbackQueueEpoch{1};
static std::atomic_int g_dbgLocalEnt{3};
static int g_cfThrowLocal=3;
static unsigned g_cfThrowEpoch=1;
static bool g_optCfThrowVoice=true,g_optSound=true,g_optPauseSampling=false,g_hudPostMissionQuiet=false;
static int g_optSfxVol=58, picks=0;
static bool g_cfThrowAvailable[3]{true,true,true};
static const char* g_cfThrowFx[3]{"custom_molly.wav","custom_pipe.wav","custom_bile.wav"};
static skthrowvoice::Evidence g_cfThrowEvidence;
static bool SkeetoFeaturesOn(){return true;}
static const char* NormSoundSample(const char* name){return name;}
static int emits=0;
static bool emitOk=true;
static bool EngEmitLocalSfx(const char*,float){++emits;return emitOk;}
static bool SoundVolumesWanted(){return false;}
static bool IdleFlashMuteActive(){return false;}
static bool SafeMusicHookWanted(){return false;}
static bool CfThrowVoiceHooksWanted(){return true;}
static bool g_optGunFeel=false;
static void GunFeelNoteGunfire(const char*){}
static bool SafeMusicReplaceStockSample(const char*){return false;}
static bool IsFlashlightSample(const char*){return false;}
static float ScaleClassifiedSoundVolume(const char*,float v){return v;}
static bool SfxObjectName(void* p,char* out,int len){
    return p && strcpy_s(out,len,static_cast<const char*>(p))==0;
}
static const char* DlcPickSound(const char** input,char* out,size_t count) {
    ++picks;
    if (!*input) return nullptr;
    strcpy_s(out,count,*input);
    return out;
}
'''
CASES = r'''
int main() {
    const char* grenade="player/survivor/voice/producer/grenade04.wav";
    const char* bile="PLAYER\\SURVIVOR\\VOICE\\producer\\BOOMERJAR02.WAV";
    const char* tank="player/survivor/voice/producer/battlecrytank03.wav";
    char out[96]="original"; float vol=.9f;
    g_paintTid=GetCurrentThreadId();
    auto shouldRetain = [&](int emitter,int speaker,const char* sample,int flags) {
        assert(!CfThrowVoiceReplacement(emitter,speaker,sample,flags,out,vol));
        assert(!strcmp(out,"original") && vol==.9f);
    };
    shouldRetain(3,0,grenade,0); // feature not ready
    g_cfThrowVoiceReady=true;
    shouldRetain(3,0,grenade,0); // no confirmed throw
    g_cfThrowEvidence.note(1,clockMs);
    shouldRetain(4,0,grenade,0); // teammate
    shouldRetain(-1,0,grenade,0); // ambiguous source
    shouldRetain(3,4,grenade,0); // routed via other speaker
    shouldRetain(3,0,grenade,1|4); // volume/stop update
    shouldRetain(3,0,tank,0);
    shouldRetain(3,0,bile,0); // known kind disagrees
    assert(picks==0);
    g_cfThrowAvailable[0]=false; shouldRetain(3,0,grenade,0);
    g_cfThrowAvailable[0]=true; g_cfThrowFx[0]=nullptr; shouldRetain(3,0,grenade,0);
    assert(!g_cfThrowEvidence.consumed);
    g_cfThrowFx[0]="custom_molly.wav";
    assert(CfThrowVoiceReplacement(3,0,grenade,0,out,vol));
    assert(!strcmp(out,"custom_molly.wav") && vol==.58f);
    strcpy_s(out,"original"); vol=.9f;
    g_cfThrowEvidence.note(1,clockMs-20); // late receive evidence may predate prediction
    shouldRetain(3,0,grenade,0);
    g_cfThrowEvidence.note(1,clockMs+60); // duplicate evidence must not re-arm
    shouldRetain(3,0,grenade,0);
    clockMs+=700;
    g_cfThrowEvidence.note(2,clockMs);
    assert(CfThrowVoiceReplacement(3,0,grenade,0,out,vol) && !strcmp(out,"custom_pipe.wav"));
    strcpy_s(out,"original"); vol=.9f;
    clockMs+=700; g_cfThrowEvidence.note(3,clockMs);
    g_optSound=false; shouldRetain(3,0,bile,0); g_optSound=true;
    g_paintLoading=true; shouldRetain(3,0,bile,0); g_paintLoading=false;
    ++g_feedbackQueueEpoch; shouldRetain(3,0,bile,0); g_cfThrowEpoch=2;
    g_dbgLocalEnt=5; shouldRetain(3,0,bile,0); g_dbgLocalEnt=3;
    g_optPauseSampling=true; shouldRetain(3,0,bile,0); g_optPauseSampling=false;
    assert(CfThrowVoiceReplacement(3,0,bile,0,out,vol) && !strcmp(out,"custom_bile.wav"));
    strcpy_s(out,"original"); vol=.9f;
    g_cfThrowEvidence.note(1,clockMs);
    clockMs+=651; shouldRetain(3,0,grenade,0);
    g_cfThrowEvidence.note(1,clockMs);
    g_optCfThrowVoice=false; shouldRetain(3,0,grenade,0);
    g_optCfThrowVoice=true;
    auto startVolume = [&](int emitter,int speaker,const char* sample,int flags=0) {
        alignas(4) unsigned char params[0x40]{};
        float stock=.9f;
        memcpy(params+0x04,&emitter,sizeof(emitter));
        memcpy(params+0x0c,&sample,sizeof(sample));
        memcpy(params+0x28,&stock,sizeof(stock));
        memcpy(params+0x30,&flags,sizeof(flags));
        memcpy(params+0x3c,&speaker,sizeof(speaker));
        SkeetoScaleSoundStartVolume(params);
        memcpy(&stock,params+0x28,sizeof(stock));
        return stock;
    };
    clockMs+=700;
    g_cfThrowEvidence.note(1,clockMs);
    g_cfThrowFx[0]=nullptr;
    CfThrowVoiceEmit(1);
    assert(emits==0 && startVolume(3,0,grenade)==.9f); // no sample for this kind
    g_cfThrowFx[0]="custom_molly.wav";
    emitOk=false;
    CfThrowVoiceEmit(1);
    assert(emits==1 && startVolume(3,0,grenade)==.9f); // playback was not dispatched
    emitOk=true;
    CfThrowVoiceEmit(1);
    CfThrowVoiceEmit(1);
    assert(emits==2); // active route emitted exactly once
    assert(startVolume(4,0,grenade)==.9f && startVolume(3,4,grenade)==.9f);
    assert(startVolume(3,0,bile)==.9f && startVolume(3,0,grenade,4)==.9f);
    shouldRetain(3,0,grenade,0); // no second replacement in EmitSound
    assert(startVolume(3,0,grenade)==0.f);
    assert(startVolume(3,0,grenade)==.9f); // authorization was consumed
    clockMs+=700;
    g_cfThrowEvidence.note(2,clockMs);
    assert(startVolume(3,0,grenade)==.9f); // cannot reuse last throw's emit
    assert(CfThrowVoiceReplacement(3,0,grenade,0,out,vol));
    CfThrowVoiceEmit(2);
    assert(emits==2); // legacy path already supplied this throw's replacement
}
'''

def main():
    throw = (CORE / "clientux/combat/skeeto_throw_notice.cpp").read_text(encoding="utf-8-sig")
    sound = (CORE / "clientux/system/skeeto_sound_volume_runtime.cpp").read_text(encoding="utf-8-sig")
    start = block(sound, r'^extern "C" void __cdecl SkeetoScaleSoundStartVolume\(')
    assert sound.count("replaced ? replacement : sample") == 3
    production = "\n".join(block(throw, pattern) for pattern in (
        r"^static bool CfThrowVoiceCanReplace\(",
        r"^static void CfThrowVoiceEmit\(",
        r"^bool CfThrowVoiceMuteVanilla\(",
        r"^bool CfThrowVoiceReplacement\(",
    )) + "\n" + start
    with tempfile.TemporaryDirectory(prefix="skeeto-throw-voice-") as directory:
        work = Path(directory)
        cpp = write_cpp(work / "fixture.cpp", PREFIX + production + "\n" + CASES)
        exe = work / "fixture.exe"
        compile_cpp([cpp], exe, flags=("/MT", *CPP17, "/W3", "/WX"), includes=[CORE])
        check_fixture(exe, timeout=10)
    print("PASS throw voice: local actor and kind, native fallback, duplicate, stop flags and map lifecycle")

if __name__ == "__main__":
    main()
