"""Exercise mixer registration, Paint sync, slider input and classified sound scaling."""
from pathlib import Path
import subprocess
import tempfile

import _fixture_paths
from skeeto_core_paths import CORE, locate
from test_support.harness import CPP17, block, compile_cpp, required_match, write_cpp


FIXTURE = r"""
#include "menu/pages/skeeto_sound_volume_menu.h"
#include "clientux/system/skeeto_sound_volume_defs.h"
#include "clientux/music/skeeto_safe_music.h"
#include "clientux/music/skeeto_last_music.h"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "settings/skeeto_settings_registry.h"
#include "clientux/system/skeeto_back_items.h"
#include "clientux/listen/skeeto_silent_si.h"
#include <cassert>
#include <string>
#include <vector>
#include <cstring>

int g_menuPage=kMenuPageSoundVolume,g_menuSub=0;
void MenuNavigate(int page,int sub,int,int){g_menuPage=page;g_menuSub=sub;}
bool g_optClientHideBackItems = false;
bool g_optClientBackItemHidden[(int)ClientBackItemCategory::Count]{};
SilentSiSettings g_silentSiSettings{};
static int starts, stops;
void GunFeelStart() { ++starts; }
static bool stoppedBeforeClearing;
void GunFeelStop() { ++stops; stoppedBeforeClearing = g_optGunFeel; }

static void CheckModeChanges() {
    for (int bits = 0; bits < 8; ++bits) {
        const bool lock = bits & 1, feel = bits & 2, reverb = bits & 4;
        auto reset = [&] {
            starts = stops = 0;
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
        assert(g_optGunReverb == reverb && stops == feel && starts == !feel);
        if (stops) assert(!stoppedBeforeClearing);
        reset();
        AudioToggleGunReverb();
        assert(g_optGunReverb != reverb && g_optClientDspLock == (lock && reverb));
        assert(g_optGunFeel == feel && !stops);
    }
    g_optClientDspLock = g_optGunFeel = g_optGunReverb = false;
}
int g_backgroundVolume=62;
bool g_menuLayoutDry=false;
int g_menuContentBottom=200,g_menuFrameDesignH=300;
static int choice;
int MenuChoiceDigit(){return choice;}
bool MenuSelectChoice(int digit){choice=digit;return true;}
static int safe=63,last=64,saves=0;
static int footers,rules,notes,tipDraws;
static const char* cmd;

PRODUCTION_VOLUMES
void SafeMusicAdjustVolume(int delta){safe+=delta;}
void LastMusicAdjustVolume(int delta){last+=delta;}
void SaveSettings(){++saves;}

void Log(const char*,...){}
void EngClientCmd(const char* text){cmd=text;}
void SkeetoBackgroundSetVolume(int){}
#include "menu/shell/skeeto_menu_binding.h"
#include "shared/skeeto_runtime.h"

MenuBracketBinding g_menuBinding{};
std::atomic_bool g_run{true};
static DWORD tick = 900;
#define GetTickCount() tick
#include "clientux/system/skeeto_sound_volume_convars.cpp"
PRODUCTION_BACKGROUND_VOLUME
#undef GetTickCount

static int vars[21], registered, writes, reads, deferred, invalidated, sharedChanges, localChanges;
static std::uint32_t deadline;
static int backgroundVar = 62, g_mainUiBackdrop = 45;
int* LastMusicVolumePtr(){return &last;}
void CfThrowVoiceInvalidate(){++invalidated;}
void RequestDeferredSettingsSave(std::uint32_t at){++deferred;deadline=at;}
void* RegisterSkeetoOwnedIntConVar(const char* name,const char*,int value,const char*,int lo,int hi){
    if (!strcmp(name, "skeeto_background_volume")) {
        assert(value==backgroundVar && lo==0 && hi==100);
        return &backgroundVar;
    }
    int i=registered++;
    assert(i < 21 && lo==0 && hi==(i?100:1));
    if(i==17) assert(!strcmp(name,"skeeto_audio_script_cue_volume"));
    if(i==18) assert(!strcmp(name,"skeeto_audio_hit_sfx_volume"));
    vars[i]=value;
    return &vars[i];
}
int ConVarReadIntBounded(void* var,int lo,int hi){
    ++reads;
    int value=*static_cast<int*>(var);
    return value < lo || value > hi ? -1 : value;
}
bool SkeetoOwnedConVarSetInt(void* var,int value){
    ++writes;
    *static_cast<int*>(var)=value;
    return true;
}
static void MainUiNativeVolumeSet(int,int){assert(false);}
static int* MainUiNativeVolumeValue(int){assert(false);return nullptr;}
static void MainUiSettingsChanged(){++localChanges;}
static void MainUiSharedSettingsChanged(){++sharedChanges;}
PRODUCTION_SLIDERS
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
static std::vector<Row> rows;
void MenuPagePaint::Line(int y,MenuRowStyle color,const wchar_t* text,COLORREF) const {rows.push_back({y,color,text});}
void MenuPagePaint::Rule() const {if(!rows.empty())++rules;}
void MenuPagePaint::Footer() {++footers;}
static std::vector<Row> Draw(int sub,bool dry=false){
 rows.clear();
 g_menuSub=sub;g_menuLayoutDry=dry;
 footers=rules=notes=tipDraws=0;
 MenuChrome chrome{};
 MenuPagePaint ui{chrome,false,0,12,13,14,11,0,0,0,15};
 SoundVolumeMenuPaint(ui);
 if(g_menuPage==kMenuPageSoundVolume){
  assert(footers==1&&rules==1&&notes==1&&tipDraws==(dry?0:1));
 } else assert(rows.empty()&&footers==0&&rules==0);
 return rows;
}
static bool Contains(const Row& row,const wchar_t* text){return row.text.find(text)!=std::wstring::npos;}

static void CheckMixer() {
    assert(!g_optSound && g_optSfxVol==100);
    SkeetoSettingsLoadLine("sfx_volume=-1");
    assert(g_optSfxVol==0);
    SkeetoSettingsLoadLine("sfx_volume=101");
    assert(g_optSfxVol==100);
    SkeetoSettingsLoadLine("SFX_VOLUME=61");
    SkeetoSettingsLoadLine("sfx_volume=bad");
    SkeetoSettingsLoadLine("sound=1");
    assert(g_optSound && g_optSfxVol==61 && !saves && !invalidated);
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out) && strstr(out.Data(),"sound=1\ndebug_log=0\nsfx_volume=61\nicon=0\n"));
    RegisterSkeetoBackgroundVolumeConVar();
    RegisterSkeetoAudioMixerConVars();
    assert(registered==21 && !vars[0] && vars[18]==61 && vars[19]==63 && vars[20]==64);
    assert(!AudioMixerPercentPtr(-1) && !AudioMixerPercentPtr(0) && !AudioMixerPercentPtr(21));
    assert(!AudioMixerEdit(21,0,AudioMixerInput::Menu));
    for(int i=1;i<=17;++i) {
        assert(AudioMixerPercentPtr(i)==&g_classifiedVolumes[i-1]);
        if(i<17)assert(MainUiSliderValue(500+i)==AudioMixerPercentPtr(i));
    }
    assert(MainUiSliderValue(517)==&g_optSfxVol && MainUiSliderValue(518)==&safe);
    assert(AudioMixerPercentPtr(20)==&last && !MainUiSliderValue(520));
    MainUiSetSlider(517,61);
    MainUiSetSlider(520,40);
    assert(!sharedChanges && !g_audioMixerPushPending);
    MainUiSetSlider(517,-5);
    MainUiSetSlider(517,0);
    MainUiSetSlider(516,30);
    MainUiSetSlider(518,34);
    MainUiSetSlider(500,70);
    assert(MainUiSliderValue(519)==&g_mainUiBackdrop);
    MainUiSetSlider(519,101);
    MainUiSetSlider(519,100);
    assert(sharedChanges==4 && localChanges==1 && !saves && !invalidated);
    assert(!g_optSfxVol && safe==34 && g_classifiedVolumes[15]==30 && g_classifiedVolumes[16]==100);
    assert(g_backgroundVolume==70 && g_mainUiBackdrop==100 && !writes);
    MainUiSetSlider(519,-1);
    MainUiSetSlider(519,0);
    assert(!g_mainUiBackdrop && localChanges==2 && sharedChanges==4 && !writes);
    g_run=false;
    AudioMixerSyncFromConVars();
    assert(!reads && !writes && !deferred);
    g_run=true;
    AudioMixerSyncFromConVars();
    assert(writes==22 && reads==22 && !deferred && backgroundVar==70);
    assert(vars[16]==30 && vars[17]==100 && !vars[18] && vars[19]==34);
    vars[0]=1;vars[1]=-1;vars[17]=7;vars[18]=25;vars[20]=35;
    tick+=99;
    AudioMixerSyncFromConVars();
    assert(!deferred && reads==22);
    ++tick;
    AudioMixerSyncFromConVars();
    assert(g_optClientSoundVolume && g_classifiedVolumes[0]==100 && g_classifiedVolumes[16]==7);
    assert(g_optSfxVol==25 && last==35 && deferred==1 && deadline==tick+800 && !saves);
    HitAdjustVolume(-1);
    assert(g_optSfxVol==15 && !invalidated);
    HitAdjustVolume(-1);HitAdjustVolume(-1);
    assert(!g_optSfxVol && invalidated==1);
    AudioMixerSyncFromConVars();
    assert(!vars[18] && reads==44 && writes==43 && deferred==1);
    HitToggleSound();
    assert(!g_optSound && invalidated==2);
    SkeetoSettingsResetAll();
    assert(!g_optClientSoundVolume && !g_optSound && g_optSfxVol==100 && !saves);
    SkeetoSettingsLoadLine("sfx_volume=61");
    g_backgroundVolume=62;safe=63;last=64;
}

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
    assert(!SoundVolumesWanted());
    SkeetoSettingsLoadLine("client_sound_volume=1");
    assert(!SoundVolumesWanted());
    std::string saved;
    for (int i = 0; i < 17; ++i) {
        assert(g_classifiedVolumes[i] == 100);
        const auto key = "client_" + std::string(keys[i]) + "_volume";
        SkeetoSettingsLoadDispatch(key.c_str(), "-99");
        assert(g_classifiedVolumes[i] == 0);
        SkeetoSettingsLoadDispatch(key.c_str(), "101");
        SkeetoSettingsLoadDispatch(key.c_str(), "oops");
        assert(g_classifiedVolumes[i] == 100);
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
    for (int i = 0; i < 17; ++i) assert(g_classifiedVolumes[i] == 100);
}

int main(){
 CheckCategories();
 CheckMixer();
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
 assert(first[1].style.kind==MenuRowStyle::Toggle&&!first[1].style.active&&Contains(first[1],MenuOnOff(false))&&Contains(first[2],L"1%"));
 assert(first[3].style.kind==MenuRowStyle::Adjust&&first[3].style.active&&Contains(first[3],L"[3]")&&Contains(first[3],L"20%"));
 assert(SoundVolumeMenuKey(1)&&g_optClientSoundVolume&&saves==1&&g_audioMixerPushPending);
 AudioMixerSyncFromConVars();
 assert(SoundVolumeMenuKey(2)&&choice==2&&g_optClientSoundVolStep==1&&saves==1);
 assert(SoundVolumeMenuAdjust(1)&&g_optClientSoundVolStep==5&&saves==2);
 assert(Draw(0)[2].style.active&&!Draw(0)[3].style.active);
 choice=0; // Shell clears the selection before dispatching another digit.
 assert(SoundVolumeMenuKey(3)&&Draw(0)[3].style.active&&saves==2);
 assert(SoundVolumeMenuAdjust(-1)&&volumes[0]==15&&saves==3&&g_audioMixerPushPending);
 AudioMixerSyncFromConVars();
 first=Draw(0,true);
 assert(first[1].style.kind==MenuRowStyle::Toggle&&first[1].style.active&&Contains(first[1],MenuOnOff(true))&&first[3].style.active&&Contains(first[3],L"  <"));
 assert(SoundVolumeMenuKey(3)&&volumes[0]==100&&saves==4&&g_audioMixerPushPending);
 AudioMixerSyncFromConVars();
 assert(SoundVolumeMenuAdjust(1)&&volumes[0]==100&&volumes[1]==21);
 volumes[0]=2;
 assert(SoundVolumeMenuAdjust(-1)&&volumes[0]==0&&volumes[1]==21);
 const auto second=Draw(1);
 assert(second.size()==10&&Contains(second[0],L"(2/3)")&&Contains(second[1],L"27%"));
 const auto third=Draw(2);
 assert(third.size()==7&&Contains(third[0],L"(3/3)")&&Contains(third[1],L"36%"));
 assert(Contains(third[2],MenuOnOff(false))&&third[2].style.ink==12);
 assert(Contains(third[3],L"61%")&&Contains(third[4],L"62%")&&Contains(third[5],L"63%")&&Contains(third[6],L"64%"));
 assert(SoundVolumeMenuKey(5)&&Draw(2)[5].style.active);
 assert(!Draw(0)[3].style.active && !SoundVolumeMenuAdjust(1) && volumes[0]==0);
 assert(!Draw(1)[1].style.active && !SoundVolumeMenuAdjust(1) && saves==6);
 assert(Draw(2)[5].style.active && SoundVolumeMenuAdjust(1)&&safe==68&&saves==7);
 assert(SoundVolumeMenuKey(5)&&safe==100&&saves==8);
 assert(Contains(Draw(2)[5],L"100%"));
 assert(SoundVolumeMenuKey(6)&&Draw(2)[6].style.active);
 assert(SoundVolumeMenuAdjust(1)&&last==74&&saves==9);
 assert(SoundVolumeMenuKey(6)&&last==100&&saves==10);
 assert(Contains(Draw(2)[6],L"100%"));
 assert(SoundVolumeMenuKey(3)&&Draw(2)[3].style.active);
 SkeetoSettingsLoadLine("sfx_volume=3");
 assert(SoundVolumeMenuAdjust(-1)&&!g_optSfxVol&&invalidated==2&&saves==11);
 assert(SoundVolumeMenuKey(3)&&g_optSfxVol==100&&saves==12);
 assert(SoundVolumeMenuKey(2)&&g_menuPage==kMenuPageDspLock&&g_menuSub==0);
 g_menuPage=kMenuPageSoundVolume;
 assert(Draw(2)[3].style.active); // Returning from DSP preserves the previous slider.
 // Fresh entry (Home, search or a new settings session) must drop a previously selected
 // auxiliary row. Re-entering the final page cannot make +/- or the first click reset it.
 const int before=saves;
 const int levels[]={g_optSfxVol,g_backgroundVolume,safe,last};
 for(int digit=3;digit<=6;++digit) {
  SoundVolumeMenuResetSelection();
  assert(Draw(0)[3].style.active);
  assert(!Draw(2)[digit].style.active && !SoundVolumeMenuAdjust(-1));
  assert(SoundVolumeMenuKey(digit) && Draw(2)[digit].style.active && saves==before);
  assert(!Draw(0)[3].style.active && !SoundVolumeMenuAdjust(1));
  assert(g_optSfxVol==levels[0] && g_backgroundVolume==levels[1] && safe==levels[2] && last==levels[3]);
 }
 SoundVolumeMenuResetSelection();
 assert(!Draw(2)[6].style.active && !SoundVolumeMenuAdjust(1) && saves==before);
 // Console and main-menu changes share values, never the numbered menu's cursor.
 Draw(0); assert(SoundVolumeMenuKey(1) && !g_optClientSoundVolume);
 Draw(2); assert(SoundVolumeMenuKey(3));
 AudioMixerSyncFromConVars();
 vars[kAudioMixerHit]=48;
 tick+=100; AudioMixerSyncFromConVars();
 assert(g_optSfxVol==48 && Draw(2)[3].style.active);
 assert(SoundVolumeMenuAdjust(-1) && g_optSfxVol==43 && !g_optClientSoundVolume);
 MainUiSetSlider(518,37);
 assert(safe==37 && Draw(2)[3].style.active && !Draw(2)[5].style.active);
 assert(SoundVolumeMenuAdjust(1) && g_optSfxVol==48 && safe==37);
 assert(SoundVolumeMenuKey(0)&&g_menuPage==0&&g_menuSub==0&&strcmp(cmd,"play buttons/button11")==0);
}
"""


def check_gun_feel(folder, runtime, classifier):
    fade = locate("skeeto_screenfade.cpp").read_text(encoding="utf-8-sig")
    fields = [line for line in fade.splitlines() if 'SkeetoField("gun_feel' in line]
    inputs = classifier + block(runtime, r"^static void GunFeelNoteGunfire\(") + "\n"
    inputs += fade[fade.index("struct LocalShotSampler"):fade.index('#include "settings/skeeto_settings_registry.h"')]
    inputs += "static const SkeetoSettingsField fields[] = {\n" + "\n".join(fields) + "\n};\n"
    inputs += 'static const bool registered = SkeetoSettingsRegisterFields("screenfade", fields);\n'
    write_cpp(folder / "gun_feel_inputs.h", inputs)
    exe = folder / "gun_feel.exe"
    compile_cpp([Path(__file__).with_name("test_gun_feel.cpp"), locate("skeeto_audio_modes.cpp"),
                 locate("skeeto_settings_registry.cpp"), locate("skeeto_settings_fields.cpp")],
                exe, flags=CPP17, includes=[folder, CORE])
    subprocess.run([str(exe)], cwd=folder, check=True, timeout=15)


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-sound-menu-") as tmp:
        folder = Path(tmp)
        runtime = locate("skeeto_sound_volume_runtime.cpp").read_text(encoding="utf-8-sig")
        volumes = runtime[runtime.index("static constexpr char SoundPathLower"):runtime.index("static bool SoundVolumesWanted")]
        check_gun_feel(folder, runtime, volumes)
        for fn in ("static bool SoundVolumesWanted", "static int SoundVolumePercent", "static float ScaleClassifiedSoundVolume"):
            volumes += block(runtime, rf"^{fn}\(") + "\n"
        dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
        config = locate("skeeto_mainui_config.cpp").read_text(encoding="utf-8-sig")
        sliders = block(config, r"^void MainUiAdjustBackdropOpacity\(") + "\n"
        sliders += "\n".join(block(dispatch, rf"^{fn}\(") for fn in (
            "static int MainUiMixerChannel", r"const int\* MainUiSliderValue", "static void MainUiSetSlider"))
        feedback = locate("skeeto_hit_feedback_menu.cpp").read_text(encoding="utf-8-sig")
        for function, name, arguments in (("Key", "ToggleSound", ""), ("Adjust", "AdjustVolume", "int dir")):
            handler = block(feedback, rf"^bool HitFeedbackMenu{function}\(")
            marker = f"case HitFeedbackMenuAction::{name}:"
            start = handler.index(marker) + len(marker)
            sliders += f"\nstatic void Hit{name}({arguments}) {{" + handler[start:handler.index("break;", start)] + "}\n"
        controls = locate("skeeto_background_controls.cpp").read_text(encoding="utf-8-sig")
        volume = controls[controls.index("static void* g_backgroundVolumeVar"):]
        settings = locate("skeeto_hit_feedback_settings.cpp").read_text(encoding="utf-8-sig")
        icon = required_match(settings, r"^bool g_optIcon = [^;]+;", label="menu-shell icon field")
        fixture = write_cpp(folder / "fixture.cpp", icon + "\n" + FIXTURE.replace("PRODUCTION_VOLUMES", volumes)
                            .replace("PRODUCTION_SLIDERS", sliders).replace("PRODUCTION_BACKGROUND_VOLUME", volume))
        exe = folder / "fixture.exe"
        compile_cpp([fixture, locate("skeeto_sound_volume_menu.cpp"), locate("skeeto_ui_text.cpp"),
                     locate("skeeto_audio_modes.cpp"), locate("skeeto_clientux_settings.cpp"),
                     locate("skeeto_menu_shell_settings.cpp"),
                     locate("skeeto_settings_registry.cpp"), locate("skeeto_settings_fields.cpp")],
                    exe, flags=CPP17, includes=[CORE])
        subprocess.run([str(exe)], cwd=folder, check=True)
    print("PASS sound menu paint callbacks, visible rows, input, settings, and return")


if __name__ == "__main__":
    main()
