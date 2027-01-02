"""Compile the owned sound-volume painter and key handlers with shell stubs."""
from pathlib import Path
import subprocess
import tempfile

import _fixture_paths
from skeeto_core_paths import CORE, locate
from test_support.harness import CPP17, block, compile_cpp, write_cpp


FIXTURE = r"""
#include "menu/pages/skeeto_sound_volume_menu.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <string>
#include <vector>
#include <cstring>

int g_menuPage=kMenuPageSoundVolume,g_menuSub=0;
void MenuNavigate(int page,int sub,int,int){g_menuPage=page;g_menuSub=sub;}
int g_clientFlashlightBrightnessQ=0;
static int stops;
static bool stoppedBeforeClearing;
void GunFeelStop() { ++stops; stoppedBeforeClearing = g_optGunFeel; }

static void CheckModeChanges() {
    for (int bits = 0; bits < 8; ++bits) {
        const bool lock = bits & 1, feel = bits & 2, reverb = bits & 4;
        auto reset = [&] {
            stops = 0;
            g_optClientDspLock = lock;
            g_optGunFeel = feel;
            g_optGunReverb = reverb;
        };
        reset();
        AudioModesFinishLoad();
        assert(g_optClientDspLock == lock && g_optGunFeel == (feel && !lock));
        assert(g_optGunReverb == reverb && !stops);
        reset();
        AudioToggleDspLock();
        assert(g_optClientDspLock != lock && g_optGunFeel == (lock && feel));
        assert(g_optGunReverb == (lock && reverb) && stops == (!lock && feel));
        if (stops) assert(stoppedBeforeClearing);
        reset();
        AudioToggleGunFeel();
        assert(g_optGunFeel != feel && g_optClientDspLock == (lock && feel));
        assert(g_optGunReverb == reverb && stops == feel);
        if (stops) assert(!stoppedBeforeClearing);
        reset();
        AudioToggleGunReverb();
        assert(g_optGunReverb != reverb && g_optClientDspLock == (lock && reverb));
        assert(g_optGunFeel == feel && !stops);
    }
    g_optClientDspLock = g_optGunFeel = g_optGunReverb = false;
}
int g_optSfxVol=61,g_backgroundVolume=62;
bool g_menuLayoutDry=false;
int g_menuContentBottom=200,g_menuFrameDesignH=300;
static int choice;
int MenuChoiceDigit(){return choice;}
bool MenuSelectChoice(int digit){choice=digit;return true;}
static int safe=63,last=64,saves=0,pushes=0;
static int footers,rules,notes,tipDraws;
static const char* cmd;

PRODUCTION_VOLUMES
void MenuShellClampSfxVol(){}
void SafeMusicAdjustVolume(int delta){safe+=delta;}
void LastMusicAdjustVolume(int delta){last+=delta;}
void CycleSoundVolStep(int dir){g_optClientSoundVolStep+=dir*4;}
void AudioMixerPushConVars(){++pushes;}
void SaveSettings(){++saves;}

void Log(const char*,...){}
void EngClientCmd(const char* text){cmd=text;}
void SkeetoBackgroundSetVolume(int){}
void BackgroundPushVolumeConVar(int){}
SafeMusicMenuState SafeMusicOptions(){return {true,false,safe,5};}
int* SafeMusicVolumePtr(){return &safe;}
LastMusicMenuState LastMusicMenuOptions(){LastMusicMenuState s{};s.volume=last;s.volumeStep=10;return s;}
void LastMusicResetVolume(){last=100;}
int MenuDesignLineH(){return 16;}
int MenuHintGap(){return 3;}
int SurfWrapDesign(int y,COLORREF,const wchar_t*,int afterPad){return y+9+afterPad;}
void MenuNoteBottom(int y){assert(y==226);++notes;}
unsigned long MenuOutlineTipFont(){return 7;}
int MenuFooterReserve(){return 24;}
int MenuFrameDesignW(){return 320;}
int MenuSx(int x){return x+2;}
int MenuSy(int y){return y+3;}
int SurfTextWFont(unsigned long font,const wchar_t*){assert(font==7);return 32;}
void SurfTextAt(unsigned long font,int x,int y,COLORREF c,const wchar_t*){
 assert(font==7&&x==16&&y==263&&c==RGB(255,56,56));++tipDraws;
}

struct Row { int y; MenuRowStyle style; std::wstring text; };
static std::vector<Row> Draw(int sub,bool dry=false){
 std::vector<Row> rows;
 g_menuSub=sub;g_menuLayoutDry=dry;
 footers=rules=notes=tipDraws=0;
 int footer=0;
 SoundVolumeMenuPaint(
   [&](int y,MenuRowStyle color,const wchar_t* text){rows.push_back({y,color,text});},
   [&]{if(!rows.empty())++rules;},
   [&]{++footer;++footers;},
   []{},11,12,13,14,15,
   [](bool enabled){return enabled ? L"TEST_ON" : L"TEST_OFF";},
   MenuToggleStyle);
 if(g_menuPage==kMenuPageSoundVolume){
  assert(footer==1&&footers==1&&rules==1&&notes==1&&tipDraws==(dry?0:1));
 } else assert(rows.empty()&&footer==0&&rules==0);
 return rows;
}
static bool Contains(const Row& row,const wchar_t* text){return row.text.find(text)!=std::wstring::npos;}

static void CheckCategories() {
    const char* keys[] = {"gunfire", "weapon_handling", "melee", "chainsaw", "footstep",
        "survivor_voice", "special_infected", "common_infected", "tank", "witch", "explosion",
        "throwable", "ambient", "ui", "vehicle", "item", "script_cue"};
    const char* samples[] = {
        "weapons/rifle/gunfire/foo", "weapons/smg/gunother/foo", "player/survivor/swing/foo",
        "weapons/chainsaw/foo", "player/footsteps/foo", "player/survivor/voice/foo", ")player/hunter/voice/foo",
        "npc/infected/action/foo", "player/tank/voice/foo", "npc/witch/voice/foo",
        "weapons/grenade_launcher/grenadefire/grenade_launcher_explode_2.wav", "weapons/molotov/fire_loop_1.wav",
        "ambient/atmosphere/foo", "ui/menu_click01.wav", "vehicles/helicopter_start.wav",
        "player/items/pain_pills/pills_deploy_1.wav", "emsc/dryfire_rifle.mp3"};
    static_assert(_countof(keys) == 17 && _countof(samples) == 17);
    assert(!SoundVolumesWanted() && !SoundVolumePercentPtr(-1) && !SoundVolumePercentPtr(17));
    SkeetoSettingsLoadLine("client_sound_volume=1");
    assert(!SoundVolumesWanted());
    std::string saved;
    for (int i = 0; i < 17; ++i) {
        assert(*SoundVolumePercentPtr(i) == 100);
        const auto key = "client_" + std::string(keys[i]) + "_volume";
        for (const char* input : {"-99", "oops", "101"}) {
            SkeetoSettingsLoadDispatch(key.c_str(), input);
            assert(*SoundVolumePercentPtr(i) == (input[0] == '1' ? 100 : 0));
        }
        auto line = key + "=" + std::to_string(20 + i);
        SkeetoSettingsLoadLine(line.c_str());
        saved += line + "\n";
    }
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out) && strstr(out.Data(), saved.c_str()));
    assert(SoundVolumesWanted());
    for (int i = 0; i < 17; ++i)
        assert(ScaleClassifiedSoundVolume(samples[i], 1.f) == (20 + i) / 100.f);
    assert(ScaleClassifiedSoundVolume("custom/server/alert.wav", .75f) == .75f);
    SkeetoSettingsLoadLine("client_sound_volume=0");
    assert(ScaleClassifiedSoundVolume(samples[0], .75f) == .75f);
    SkeetoSettingsResetAll();
    for (int i = 0; i < 17; ++i) assert(*SoundVolumePercentPtr(i) == 100);
}

int main(){
 CheckCategories();
 g_soundVolumeMenuSel=-1;
 auto& volumes=g_classifiedVolumes;
 CheckModeChanges();
 g_uiEnglish=true;
 for(int i=0;i<17;++i)volumes[i]=20+i;
 g_menuPage=-1;
 Draw(0);
 assert(!SoundVolumeMenuKey(1)&&!SoundVolumeMenuAdjust(1)&&saves==0);
 g_menuPage=kMenuPageSoundVolume;
 auto first=Draw(0);
 assert(first.size()==10&&first[0].y==10&&first[0].style.ink==11&&Contains(first[0],L"(1/3)"));
 assert(first[1].style.kind==MenuRowStyle::Toggle&&!first[1].style.active&&Contains(first[1],L"TEST_OFF")&&Contains(first[2],L"1%"));
 assert(first[3].style.kind==MenuRowStyle::Adjust&&!first[3].style.active&&Contains(first[3],L"[3]")&&Contains(first[3],L"20%"));
 assert(SoundVolumeMenuKey(1)&&g_optClientSoundVolume&&saves==1&&pushes==1);
 assert(SoundVolumeMenuKey(2)&&choice==2&&g_optClientSoundVolStep==1&&saves==1);
 assert(SoundVolumeMenuAdjust(1)&&g_optClientSoundVolStep==5&&saves==2);
 choice=0; // Shell clears the selection before dispatching another digit.
 assert(SoundVolumeMenuKey(3)&&g_soundVolumeMenuSel==0&&saves==2);
 assert(SoundVolumeMenuAdjust(-1)&&volumes[0]==15&&saves==3&&pushes==2);
 first=Draw(0,true);
 assert(first[1].style.kind==MenuRowStyle::Toggle&&first[1].style.active&&Contains(first[1],L"TEST_ON")&&first[3].style.active&&Contains(first[3],L"  <"));
 assert(SoundVolumeMenuKey(3)&&volumes[0]==100&&saves==4&&pushes==3);
 assert(SoundVolumeMenuAdjust(1)&&volumes[0]==100&&volumes[1]==21);
 volumes[0]=2;
 assert(SoundVolumeMenuAdjust(-1)&&volumes[0]==0&&volumes[1]==21);
 const auto second=Draw(1);
 assert(second.size()==10&&Contains(second[0],L"(2/3)")&&Contains(second[1],L"27%"));
 const auto third=Draw(2);
 assert(third.size()==7&&Contains(third[0],L"(3/3)")&&Contains(third[1],L"36%"));
 assert(Contains(third[2],L"TEST_OFF")&&third[2].style.ink==12);
 assert(Contains(third[3],L"61%")&&Contains(third[4],L"62%")&&Contains(third[5],L"63%")&&Contains(third[6],L"64%"));
 assert(SoundVolumeMenuKey(5)&&g_soundVolumeAuxSel==2&&g_soundVolumeMenuSel==-1);
 assert(SoundVolumeMenuAdjust(1)&&safe==68&&saves==7);
 assert(SoundVolumeMenuKey(5)&&safe==100&&saves==8);
 assert(Contains(Draw(2)[5],L"100%"));
 assert(SoundVolumeMenuKey(6)&&g_soundVolumeAuxSel==3);
 assert(SoundVolumeMenuAdjust(1)&&last==74&&saves==9);
 assert(SoundVolumeMenuKey(6)&&last==100&&saves==10);
 assert(Contains(Draw(2)[6],L"100%"));
 assert(SoundVolumeMenuKey(2)&&g_menuPage==kMenuPageDspLock&&g_menuSub==0);
 g_menuPage=kMenuPageSoundVolume;
 Draw(2);
 assert(SoundVolumeMenuKey(0)&&g_menuPage==0&&g_menuSub==0&&strcmp(cmd,"play buttons/button11")==0);
}
"""


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-sound-menu-") as tmp:
        folder = Path(tmp)
        runtime = locate("skeeto_sound_volume_runtime.cpp").read_text(encoding="utf-8-sig")
        volumes = runtime[runtime.index("static constexpr char SoundPathLower"):runtime.index("int* SoundVolumePercentPtr")]
        for fn in ("int\\* SoundVolumePercentPtr", "static bool SoundVolumesWanted",
                   "static int SoundVolumePercent", "static float ScaleClassifiedSoundVolume"):
            volumes += block(runtime, rf"^{fn}\(") + "\n"
        fixture = write_cpp(folder / "fixture.cpp", FIXTURE.replace("PRODUCTION_VOLUMES", volumes))
        exe = folder / "fixture.exe"
        compile_cpp([fixture, locate("skeeto_sound_volume_menu.cpp"), locate("skeeto_ui_text.cpp"),
                     locate("skeeto_audio_modes.cpp"), locate("skeeto_clientux_settings.cpp"),
                     locate("skeeto_settings_registry.cpp"), locate("skeeto_settings_fields.cpp")],
                    exe, flags=CPP17, includes=[CORE])
        subprocess.run([str(exe)], cwd=folder, check=True)
    print("PASS sound menu paint callbacks, visible rows, input, settings, and return")


if __name__ == "__main__":
    main()
