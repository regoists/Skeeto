"""Run actual main-menu preference/key functions with a fake engine on MSVC x86."""
import _fixture_paths
import argparse
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture
import tempfile
from skeeto_core_paths import locate

ROOT = Path(__file__).resolve().parents[2]
CORE = ROOT / "src/skeeto/core"


def function(source, marker):
    start = source.index(marker)
    opening = source.index("{", start)
    depth = 1
    at = opening + 1
    while depth:
        if source[at] == "{":
            depth += 1
        elif source[at] == "}":
            depth -= 1
        at += 1
    return source[start:at] + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preferences-only", action="store_true",
                        help="Omit the separate background hitbox layout check.")
    args = parser.parse_args()
    proxy = locate("skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    editor = locate("skeeto_mainui_editor.cpp").read_text(encoding="utf-8-sig")
    home_view = locate("skeeto_mainui_home_view.cpp").read_text(encoding="utf-8")
    home_paint = locate("skeeto_mainui_home_paint.cpp").read_text(encoding="utf-8-sig")
    services = locate("skeeto_mainui_services.cpp").read_text(encoding="utf-8-sig")
    shortcuts = locate("skeeto_mainui_shortcuts.cpp").read_text(encoding="utf-8")
    dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
    declarations = shortcuts[shortcuts.index("static const char* kMainUiShortcutCommands"):shortcuts.index("bool MainUiRefreshBindings")]
    actions = editor[editor.index("struct MainUiActionDef"):editor.index("const wchar_t* MainUiActionTitle")]
    source = r'''
#define NOMINMAX
#include <Windows.h>
#include <atomic>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <map>
#include <vector>
static DWORD clockNow=1000;
#define GetTickCount() clockNow
static bool keyDown[256]{}, g_mainUiCaptureKeys[256]{};
#define GetAsyncKeyState(key) (keyDown[key] ? 0x8000 : 0)
static bool connected=false,inGame=false,loading=false;
static void* g_engine=(void*)1;
static std::atomic_bool g_ready{true};
static bool g_optMainMenuUi=true,g_optMainUiRememberServers=false,g_optMainUiServerQuery=false,g_optMainUiBattleArchive=false;
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "platform/skeeto_source_keys.h"
MainUiShortcutState g_mainUiShortcuts;
static bool g_mainUiBackdropFollow=false,g_mainUiHotkeySeed=false,g_mainUiInputSeed=false,g_mainUiEditing=false;
static bool g_mainUiShowHints=true,g_mainUiShowVersion=true,g_mainUiShowGameName=true,g_mainUiShowLogo=true,g_mainUiShowAccentLine=true,g_mainUiTextAutoScale=true;
static int g_mainUiBackdropRgb=0,g_mainUiAccent=0,g_mainUiBackdrop=0,g_mainUiQuickMode=0,g_mainUiQuickDifficulty=1;
static int g_mainUiEditTextField=0;
static int g_mainUiFlyout=-1,g_mainUiPanel=0,g_mainUiPressed=-1,g_mainUiFocus=0,g_mainUiNotice=0;
static bool MainUiEditorActive(){return g_mainUiEditing;}
static bool MainUiEditorTextActive(){return g_mainUiEditTextField != 0;}
static DWORD g_mainUiBindingsAt=0,g_mainUiShortcutStamp=0,g_mainUiConfigSaveAt=0;
static unsigned g_mainUiTextRevision=0;
static bool g_mainUiConfigDirty=false;
static std::atomic_int g_mainUiRequest{0};
static std::map<std::string,std::string> bindings;
static std::vector<std::string> commands;
static void MainUiSettingsChanged(){g_mainUiConfigDirty=true;}
static void MainUiSetEnabled(bool v){g_optMainMenuUi=v;}
static bool SkeetoFeaturesOn(){return true;}
static bool EngConnected(){return connected;}
static bool EngInGame(){return inGame;}
static bool EngDrawingLoading(){return loading;}
static const char* EngLookupBinding(const char* command){for(auto& p:bindings)if(p.second==command)return p.first.c_str();return nullptr;}
static void EngClientCmdUnrestricted(const char* command){commands.emplace_back(command);char key[32]{},value[96]{};
 if(sscanf(command,"bind %31s %95s",key,value)==2)bindings[key]=value;
 else if(sscanf(command,"unbind \"%31[^\"]\"",key)==1)bindings.erase(key);
}
static bool Utf8(const char* s,wchar_t* out,int cap){return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,out,cap)>0;}
'''
    source += function(services, "bool MainUiExternalValid(")
    source += f'#include "{locate("skeeto_mainui_services.h").as_posix()}"\n'
    source += function(services, "struct Job {").strip() + ';\n'
    source += """
char g_mainUiAvatarUri[kMainUiAvatarUriChars]{};
static int queuedOpen=-1;
static MainUiCareerReport queuedCareer{};
static bool Post(const Job& j,const char* = nullptr,size_t = 0) {
    queuedOpen=j.kind;
    queuedCareer=j.career;
    return true;
}
"""
    source += function(services, "bool MainUiServicesOpen(")
    source += function(services, "bool MainUiServicesOpenReport(")

    source += f'#include "{locate("skeeto_ui_text.cpp").as_posix()}"\n'
    source += f'#include "{locate("skeeto_mainui_services.h").as_posix()}"\n'
    source += f'#include "{locate("skeeto_mainui_layout.h").as_posix()}"\n'
    source += 'static int g_mainUiButtonLimit=256;\n'
    source += declarations
    source += function(shortcuts, "bool MainUiRefreshBindings(")
    source += function(shortcuts, "static bool MainUiBindShortcut(")
    source += function(shortcuts, "static void MainUiSeedCapturedKeys(")
    source += function(shortcuts, "void MainUiStartKeyCapture(")
    source += function(shortcuts, "bool MainUiCaptureInput(")
    for marker in ["void MainUiShortcutRequest(", "static void MainUiShortcutsPump("]:
        source += function(dispatch, marker)
    source += function(home_paint, "COLORREF MainUiBackdropColor(COLORREF accent){")
    source += actions
    source += 'int MainUiServicesReadCurrent(char*,int){return 0;} bool MainUiServicesSaveCurrent(const char*){return true;} void MainUiServicesMarkCurrentInvalid(){}\n'
    source += f'#include "{locate("skeeto_mainui_config.h").as_posix()}"\n'
    config_impl = locate("skeeto_mainui_config.cpp").read_text(encoding="utf-8-sig")
    config_body = config_impl[config_impl.index("static char g_mainUiConfigBody") :]
    config_body = config_body.replace("static bool g_mainUiConfigDirty = false;", "").replace("static DWORD g_mainUiConfigSaveAt = 0;", "")
    source += config_body
    source += '\n#include "ui_main/skeeto_mainui_home_paint.h"\n'
    source += function(home_paint, "COLORREF MainUiAccentColor()")
    source += function(home_view, "COLORREF MainUiSlotColor(int preset)")
    source += function(dispatch, "static bool MainUiAppearanceAction(int action)")
    source += r'''
static int g_mainUiSw=1920,g_mainUiSh=1080,drawCalls=0,registerCalls=0;
static bool g_mainUiMouseMode=false;
static std::atomic_bool g_mainUiUnderlay{false};
static bool MainUiMouse(int*,int*){return false;}
static int MainUiHit(int,int){return -1;}
static bool MainUiElementVisible(int){return !g_mainUiAppliedLayout.hideDecor;}
namespace skmain {
struct Box{int x,y,w,h;};
static int banners=0;
static bool Active(){return MainUiTheme()!=0;}
static void Banner(Box){++banners;}
}
static void MainUiDrawFriends(const MainUiLayoutSlot&,int,int,int,int,bool reg){if(reg)++registerCalls;else ++drawCalls;}
static void MainUiDrawElement(const MainUiLayoutSlot&,int,int,int,int){++drawCalls;}
static void MainUiDrawAccentLine(const MainUiLayoutSlot&,int,int,int,int){++drawCalls;}
struct Region{int x,y,w,h,id;};static std::vector<Region> regions;
static int g_mainUiFontPx[4]{};
int MainUiSlotHeight(int action, int height, int bodyFontPx, bool titleOverride = false);
static void MainUiDrawSlot(const MainUiLayoutSlot& b,int x,int y,int w,int h,bool reg,int) {
    h = MainUiSlotHeight(b.action, h, g_mainUiFontPx[2]);
    if (reg) { ++registerCalls; regions.push_back({x,y,w,h,b.id}); }
    else ++drawCalls;
}
'''
    source += function(home_view, "MainUiLayoutSlot* MainUiLayoutFind(int id)")
    draw = function(home_view, "void MainUiDrawLayout(bool registration)")
    for field, fixture in {"flyout": "Flyout", "width": "Sw", "height": "Sh", "mouseMode": "MouseMode", "underlay": "Underlay"}.items():
        draw = draw.replace(f"g_mainUiHomeState.{field}", f"g_mainUi{fixture}")
    source += draw
    source += function(home_view, "int MainUiSlotHeight(")
    source += function(home_paint, "static skmain::Box MainUiSupportEntry(")
    source += '#include "menu/pages/skeeto_support.h"\n'
    source += "static int g_mainUiFlyAnchor=-1; static void MainUiCustomBack(){assert(false);}\n"
    source += function(dispatch, "static void MainUiFlyoutBack(")
    source += function(dispatch, "static bool MainUiSupportDispatch(")
    background = function(home_paint, '\t\telse if (g_mainUiPanel==1) {')
    background = background[background.index('{') + 1:background.rfind('}')]
    source += f'#include "{locate("skeeto_background.h").as_posix()}"\n'
    source += r'''
static int g_optBackgroundMp4Advance=SKEETO_BG_MP4_SEQUENTIAL;
static bool g_optBackgroundEngine=true,g_optBackgroundRandomStart=false;
static int g_backgroundFit=0;
static wchar_t g_mainUiBgName[]=L"test.mp4";
static const wchar_t* BackgroundFitNameW(int){return L"Cover";}
static const wchar_t* MainUiBackgroundFitNameW(int){return L"Cover";}
static void BackgroundPage(bool registerButtons,int sw,int sh,bool autoScale){
 float scale=(sw-48.f)/1040.f;float v=(sh-48.f)/600.f;if(v<scale)scale=v;
 const int bodyFontPx = std::clamp(int(14 * (autoScale ? scale : 1.f) + .5f), 12, 192);
 g_mainUiFontPx[2] = (bodyFontPx + 1) & ~1;
 auto U=[=](int n){return(int)(n*scale+.5f);};int ox=(sw-U(1040))/2,oy=(sh-U(600))/2,rx=ox+U(312),rw=U(728),hover=-1;
 COLORREF white=RGB(244,245,246),muted=RGB(145,155,167);
 auto text=[](int,int,int,COLORREF,const wchar_t*,int){};
 auto button=[&](int x,int y,int w,int h,int id,const wchar_t*){if(registerButtons)regions.push_back({x,y,w,h,id});};
 auto slider=[&](int y,int action,const wchar_t*){if(registerButtons)regions.push_back({rx+U(250),y-U(4),U(358),U(30),action});};
'''
    source += background + '\n}\n'
    source += r'''
int main(int argc,char**){
 MainUiCareerReport career{};career.stats.infectedKills={true,12345};strcpy_s(career.weaponNames[0],"AK-47");
 assert(MainUiServicesOpenReport(career)&&queuedOpen==4&&queuedCareer.stats.infectedKills.value==12345);
 career.stats.infectedKills.value=9;career.weaponNames[0][0]='x';assert(queuedCareer.stats.infectedKills.value==12345&&!strcmp(queuedCareer.weaponNames[0],"AK-47"));
 assert(MainUiServicesOpen(4,nullptr)&&queuedOpen==4);
 assert(MainUiServicesOpen(3,nullptr)&&queuedOpen==3);
 assert(!MainUiServicesOpen(5,nullptr)&&!MainUiServicesOpen(-1,nullptr));
 MainUiLayoutReset();assert(!MainUiLayoutHasNavigationHint());
 auto& hint=g_mainUiAppliedLayout.slots[g_mainUiAppliedLayout.count++];hint=MainUiLayoutBlank();hint.action=935;
 assert(MainUiLayoutHasNavigationHint());hint.visible=0;assert(!MainUiLayoutHasNavigationHint());
 hint.visible=1;hint.opacity=0;assert(!MainUiLayoutHasNavigationHint());
 MainUiLayoutReset();

 // Shared mapping preserves legacy aliases and the prior reverse preference.
 assert(SourceBindingVirtualKey("enter")==VK_RETURN&&SourceBindingVirtualKey("KP_ENTER")==VK_RETURN);
 assert(!strcmp(SourceBindingKeyName(VK_RETURN),"KP_ENTER"));
 assert(SourceBindingVirtualKey("CTRL")==VK_CONTROL&&!SourceBindingKeyName(VK_CONTROL));
 assert(SourceBindingVirtualKey(nullptr)==0&&SourceBindingVirtualKey("NUMLOCK")==0);
 assert(!SourceBindingKeyName(0)&&!SourceBindingKeyName(VK_NUMLOCK)&&!SourceBindingKeyName(VK_MBUTTON));

 // Fixed defaults must never issue bind commands or alter occupied engine keys.
 bindings["F3"]="my_existing_action";auto original=bindings;MainUiShortcutsPump();
 assert(g_mainUiShortcuts.nativeKey==VK_F3&&g_mainUiShortcuts.homeKey==VK_F4&&g_mainUiShortcuts.editorKey==VK_F5);
 assert(commands.empty()&&bindings==original);
 bindings["F6"]="skeeto_mainmenu_home";clockNow+=250;MainUiShortcutsPump();assert(g_mainUiShortcuts.homeKey==VK_F4);
 g_mainUiShortcuts.fixed=false;clockNow+=250;MainUiShortcutsPump();assert(g_mainUiShortcuts.homeKey==VK_F6);
 assert(MainUiBindShortcut(1,0,MainUiSettingsChanged));clockNow+=250;MainUiShortcutsPump();assert(!g_mainUiShortcuts.homeKey&&bindings.count("F6")==0);
 assert(MainUiBindShortcut(1,VK_F7,MainUiSettingsChanged));clockNow+=250;MainUiShortcutsPump();assert(g_mainUiShortcuts.homeKey==VK_F7);
 // Capture ignores held keys and modifiers; Escape cancels without changing binds.
 keyDown[VK_F7]=true;
 MainUiStartKeyCapture(1,g_mainUiInputSeed,g_mainUiPressed);
 auto preCapture=bindings;
 assert(MainUiCaptureInput(g_mainUiInputSeed,g_mainUiHotkeySeed,g_mainUiTextRevision,MainUiSettingsChanged));
 assert(g_mainUiShortcuts.capture==1&&bindings==preCapture);
 keyDown[VK_LSHIFT]=true;
 assert(MainUiCaptureInput(g_mainUiInputSeed,g_mainUiHotkeySeed,g_mainUiTextRevision,MainUiSettingsChanged));
 assert(g_mainUiShortcuts.capture==1);
 keyDown[VK_ESCAPE]=true;
 assert(MainUiCaptureInput(g_mainUiInputSeed,g_mainUiHotkeySeed,g_mainUiTextRevision,MainUiSettingsChanged));
 assert(g_mainUiShortcuts.capture==-1&&bindings==preCapture);
 keyDown[VK_ESCAPE]=keyDown[VK_LSHIFT]=keyDown[VK_F7]=false;
 MainUiStartKeyCapture(1,g_mainUiInputSeed,g_mainUiPressed);
 keyDown[VK_F6]=true;
 assert(MainUiCaptureInput(g_mainUiInputSeed,g_mainUiHotkeySeed,g_mainUiTextRevision,MainUiSettingsChanged));
 assert(g_mainUiShortcuts.capture==-1&&bindings["F6"]=="skeeto_mainmenu_home"&&bindings.count("F7")==0);
 clockNow+=250;MainUiShortcutsPump();assert(g_mainUiShortcuts.homeKey==VK_F6);

 g_mainUiRequest=0;connected=true;MainUiShortcutRequest(1);assert(g_mainUiRequest==0);connected=false;
 inGame=true;MainUiShortcutRequest(2);assert(g_mainUiRequest==0);inGame=false;
 loading=true;MainUiShortcutRequest(0);assert(g_mainUiRequest==0);loading=false;
 g_mainUiEditTextField=1;MainUiShortcutRequest(0);assert(g_mainUiRequest==0);g_mainUiEditTextField=0;
 MainUiShortcutRequest(2);assert(g_mainUiRequest==3);g_mainUiRequest=0;MainUiShortcutRequest(2);assert(g_mainUiRequest==0);
 clockNow+=100;g_mainUiEditing=true;MainUiShortcutRequest(2);assert(g_mainUiRequest==5);g_mainUiEditing=false;
 assert(MainUiLayoutParamValid(900,"[2001:db8::1]:27015@27016"));assert(MainUiLayoutParamValid(900,"::1"));
 assert(!MainUiLayoutParamValid(900,"[::1]:0"));assert(!MainUiLayoutParamValid(900,"[::1]:27015;quit"));assert(!MainUiLayoutParamValid(900,"[::1"));
 // All four numeric variable actions are contiguous in the actual picker.
 int indices[128]{};int n=MainUiActionGroupIndices(5,indices);int at=-1;
 for(int i=0;i<n;++i)if(kMainUiActions[indices[i]].action==919)at=i;
 assert(at>=0&&at+3<n);assert(kMainUiActions[indices[at+1]].action==920&&kMainUiActions[indices[at+2]].action==921&&kMainUiActions[indices[at+3]].action==910);
 assert(MainUiActionGroup(27)==MainUiActionGroup(3));
 assert(MainUiActionGroup(928)==MainUiActionGroup(3)&&MainUiActionGroup(929)==MainUiActionGroup(3));
 // Shareable appearance roundtrip, invalid colors leave the active layout intact.
 MainUiLayoutReset();for(int i=0;i<g_mainUiAppliedLayout.count;++i)assert(g_mainUiAppliedLayout.slots[i].action!=935);g_mainUiBackdropRgb=RGB(30,60,90);g_mainUiBackdropFollow=true;g_mainUiBackdrop=35;
 for(int action:{928,929}){assert(MainUiActionKnown(action));for(int i=0;i<g_mainUiAppliedLayout.count;++i)assert(g_mainUiAppliedLayout.slots[i].action!=action);}
 // A fresh menu and a profile without a theme both start on REGALIA.
 assert(MainUiTheme()==4 && MainUiMotionEnabled());
 g_mainUiConfigDirty=false;
 assert(MainUiAppearanceAction(kMainUiFirstThemeAction+kMainUiDefaultTheme)&&!g_mainUiConfigDirty);
 for(int i=0;i<kMainUiThemeCount;++i){
  assert(MainUiAppearanceAction(kMainUiFirstThemeAction+i)&&MainUiTheme()==i&&g_mainUiConfigDirty);
  g_mainUiConfigDirty=false;
 }
 assert(MainUiAppearanceAction(kMainUiMotionAction)&&!MainUiMotionEnabled());
 assert(MainUiAppearanceAction(kMainUiMotionAction)&&MainUiMotionEnabled());
 assert(MainUiAppearanceAction(kMainUiFirstAccentAction+5)&&g_mainUiAccent==5);
 assert(MainUiAppearanceAction(23)&&g_mainUiAccent==0);
 // The RGB caption is cached by pointer. Each click needs fresh text as well as a saved value.
 const int originalRgb=g_mainUiBackdropRgb;
 for(int i=0;i<=12;++i){
  const unsigned previous=g_mainUiTextRevision;
  g_mainUiConfigDirty=false;
  assert(MainUiAppearanceAction(587)&&g_mainUiConfigDirty);
  assert(g_mainUiBackdropRgb==(i==12 ? 0 : int(MainUiSlotColor(i))));
  assert(g_mainUiTextRevision!=previous);
 }
 g_mainUiBackdropRgb=originalRgb;
 assert(!MainUiAppearanceAction(588)&&!MainUiAppearanceAction(600));
 MainUiSetTheme(0);MainUiToggleMotion();
 static char body[kMainUiProfileBytes]{};assert(MainUiConfigCapture(body));
 assert(strstr(body,"\ntheme=0\nmotion=0\n"));
 std::string legacy=body;
 legacy.erase(legacy.find("theme="),strlen("theme=0\nmotion=0\n"));
 assert(MainUiConfigApply(legacy.data(),true) && MainUiTheme()==kMainUiDefaultTheme && MainUiMotionEnabled());
 assert(MainUiConfigApply(body) && MainUiTheme()==0 && !MainUiMotionEnabled());
 for(int theme=1;theme<kMainUiThemeCount;++theme){
  auto variant=legacy+"theme="+std::to_string(theme)+"\nmotion=1\n";
  assert(MainUiConfigApply(variant.data())&&MainUiTheme()==theme&&MainUiMotionEnabled());
  static char persisted[kMainUiProfileBytes]{};
  assert(MainUiConfigCapture(persisted)&&MainUiConfigApply(body)&&MainUiTheme()==0);
  assert(MainUiConfigApply(persisted)&&MainUiTheme()==theme&&MainUiMotionEnabled());
 }
 assert(MainUiConfigApply(body)&&MainUiTheme()==0&&!MainUiMotionEnabled());
 const auto beyond="theme="+std::to_string(kMainUiThemeCount)+"\nmotion=1\n";
 for(const char* bad:{beyond.c_str(),"theme=1\nmotion=2\n","theme=1\ntheme=2\n"}){
  auto corrupt=legacy+bad;
  assert(!MainUiConfigApply(corrupt.data()) && MainUiTheme()==0 && !MainUiMotionEnabled());
 }
 g_mainUiBackdropRgb=0;g_mainUiBackdropFollow=false;assert(MainUiConfigApply(body));
 assert(g_mainUiBackdropRgb==(int)RGB(30,60,90)&&g_mainUiBackdropFollow&&g_mainUiBackdrop==35);
 assert(MainUiBackdropColor(RGB(4,8,12))==RGB(1,2,3));g_mainUiBackdropFollow=false;assert(MainUiBackdropColor(RGB(1,2,3))==RGB(30,60,90));
 assert(MainUiConfigCapture(body));std::string invalid=body;auto pos=invalid.find("backdrop_rgb=");auto end=invalid.find('\n',pos);invalid.replace(pos,end-pos,"backdrop_rgb=16777216");
 static char decorProfile[kMainUiProfileBytes];
 assert(!g_mainUiAppliedLayout.hideDecor);
 g_mainUiAppliedLayout.hideDecor=true;
 assert(MainUiConfigCapture(decorProfile));
 g_mainUiAppliedLayout.hideDecor=false;
 assert(MainUiConfigApply(decorProfile)&&g_mainUiAppliedLayout.hideDecor);
 g_mainUiAppliedLayout.hideDecor=false;
 static char beforeFailure[kMainUiProfileBytes], afterFailure[kMainUiProfileBytes];
 assert(MainUiConfigCapture(beforeFailure));
 int count=g_mainUiAppliedLayout.count;assert(!MainUiConfigApply(invalid.data()));assert(g_mainUiAppliedLayout.count==count&&g_mainUiBackdropRgb==(int)RGB(30,60,90));
 assert(MainUiConfigCapture(afterFailure)&&!strcmp(beforeFailure,afterFailure));
 // Importing someone's scheme must never import their keyboard bindings.
 int key=g_mainUiShortcuts.homeKey;auto before=bindings;g_mainUiShortcuts.fixed=false;assert(MainUiConfigApply(body));assert(g_mainUiShortcuts.homeKey==key&&bindings==before&&!g_mainUiShortcuts.fixed);
 // Local opt-out persists across startup; an older development file missing the key uses fixed defaults.
 g_mainUiShortcuts.fixed=false;assert(MainUiConfigCapture(body));g_mainUiShortcuts.fixed=true;assert(MainUiConfigApply(body,true));assert(!g_mainUiShortcuts.fixed);
 std::string missing=body;pos=missing.find("fixed_shortcuts=");end=missing.find('\n',pos);missing.erase(pos,end-pos+1);assert(MainUiConfigApply(missing.data(),true));assert(g_mainUiShortcuts.fixed);
 // Use the production draw/registration function: transparent flyouts suppress every root item.
 MainUiSetTheme(3);
 g_mainUiFlyout=-1;MainUiDrawLayout(false);MainUiDrawLayout(true);assert(drawCalls>0&&registerCalls>0);
 assert(skmain::banners==1);
 // Support is a transient control. It must yield to saved layouts and other panels.
 assert(!MainUiActionKnown(kMainUiSupportAction));
 for (auto size:{POINT{640,360},POINT{800,600},POINT{1280,720},POINT{2560,1440},POINT{3440,1440}}) {
  float scale=std::min((size.x-48.f)/1040.f,(size.y-48.f)/600.f);
  auto U=[=](int v){return int(v*scale+.5f);};
  int ox=(size.x-U(1040))/2,oy=(size.y-U(600))/2;
  for (bool english:{false,true}) {
   auto dock=MainUiSupportEntry(scale,ox,oy,english);
   assert(dock.x+dock.w==ox+U(1040) && dock.y+dock.h+2<=oy+U(34));
   assert(dock.y>=0 && dock.h>=28 && dock.w>=112);
  }
 }
 // A compact two-column scheme has a footer notice and a low server row.
 // Both used to displace the entry into a 20px strip, even without a notice.
 auto& server=g_mainUiAppliedLayout.slots[g_mainUiAppliedLayout.count++];
 server=MainUiLayoutBlank();server.x=264;server.y=440;server.h=40;
 auto* notice=MainUiLayoutFind(706);assert(notice);
 const int savedX=notice->x;notice->x=232;
 auto live=MainUiSupportEntry(2.32f,73,24,false);
 assert(live.x==2124 && live.y==15 && live.w==362 && live.h==79);
 notice->x=savedX;--g_mainUiAppliedLayout.count;
 auto& obstacle=g_mainUiAppliedLayout.slots[g_mainUiAppliedLayout.count++];
 obstacle=MainUiLayoutBlank();obstacle.x=884;obstacle.y=0;obstacle.w=156;
 auto shifted=MainUiSupportEntry(1,24,24,false);
 assert(shifted.x+shifted.w<24+884 && shifted.h==34);
 obstacle.x=0;obstacle.w=1040;
 auto safe=MainUiSupportEntry(1,24,24,false);assert(safe.y>=0 && safe.y+safe.h<=24);
 --g_mainUiAppliedLayout.count;
 assert(sksupport::Layout(2560,1440).w==2048 && sksupport::Layout(2560,1440).h==1105);
 assert(sksupport::Layout(7680,4320).w==sksupport::kMaxWidth);
 for(auto size:{POINT{640,480},POINT{1280,720},POINT{1920,1080},POINT{3440,1440}}) {
  const auto p=sksupport::Layout(size.x,size.y);
  assert(p.w<=size.x*80/100 && p.h<=size.y*78/100 && p.h==p.w*54/100);
  assert(p.x==(size.x-p.w)/2 && p.y==(size.y-p.h)/2);
 }
 g_mainUiPanel=4;assert(MainUiSupportDispatch(kMainUiSupportAction)&&g_mainUiFlyout==-1);
 g_mainUiPanel=0;g_mainUiFlyout=12;
 assert(MainUiSupportDispatch(kMainUiSupportAction)&&g_mainUiFlyout==12);
 g_mainUiFlyout=-1;assert(MainUiSupportDispatch(kMainUiSupportAction));
 assert(g_mainUiFlyout==kMainUiSupportFlyout && g_mainUiFocus==13);
 const int hits=registerCalls,paints=drawCalls;
 MainUiDrawLayout(true);MainUiDrawLayout(false);
 assert(registerCalls==hits && drawCalls==paints);
 assert(MainUiSupportDispatch(208)&&g_mainUiFlyout==kMainUiSupportFlyout);
 assert(MainUiSupportDispatch(13)&&g_mainUiFlyout==-1&&g_mainUiFocus==kMainUiSupportAction);
 assert(MainUiSupportDispatch(kMainUiSupportAction));MainUiFlyoutBack();
 assert(g_mainUiFlyout==-1&&g_mainUiFocus==kMainUiSupportAction);
 auto* tool=MainUiLayoutFind(208);assert(tool);const int toolY=tool->y;
 tool->y=96;MainUiDrawLayout(false);tool->y=toolY;assert(skmain::banners==1);
 auto* welcome=MainUiLayoutFind(700);assert(welcome);++welcome->x;
 MainUiDrawLayout(false);--welcome->x;assert(skmain::banners==1);
 g_mainUiAppliedLayout.hideDecor=true;MainUiDrawLayout(false);
 g_mainUiAppliedLayout.hideDecor=false;assert(skmain::banners==1);
 // A compact profile leaves a header band above two columns. An occupied band must not be painted.
 MainUiLayoutSlot compact[]={*welcome,MainUiLayoutBlank(),MainUiLayoutBlank()};
 compact[0].x=0;compact[0].y=16;compact[1].y=compact[2].y=120;compact[2].x=264;
 memcpy(g_mainUiAppliedLayout.slots,compact,sizeof(compact));g_mainUiAppliedLayout.count=3;
 MainUiDrawLayout(false);MainUiDrawLayout(true);assert(skmain::banners==2);
 g_mainUiAppliedLayout.slots[2].y=12;MainUiDrawLayout(false);assert(skmain::banners==2);
 MainUiLayoutReset();
 drawCalls=registerCalls=0;g_mainUiFlyout=12;g_mainUiBackdrop=0;MainUiDrawLayout(false);MainUiDrawLayout(true);assert(!drawCalls&&!registerCalls);
 g_mainUiBackdrop=100;MainUiDrawLayout(false);MainUiDrawLayout(true);assert(!drawCalls&&!registerCalls);
 g_mainUiFlyout=-1;MainUiDrawLayout(false);MainUiDrawLayout(true);assert(drawCalls>0&&registerCalls>0);
 puts("PASS: fixed keys without bind mutation, opt-out/custom bind/unbind, in-game/loading/text gates, duplicate-edge suppression, action grouping, appearance roundtrip and invalid-color rollback, imported scheme key isolation, local opt-out persistence, transparent submenu draw/hit suppression and restore.");
 if(argc>1)return 0;
 // Actual background-page branch: one pause/progress row and disjoint hitboxes.
 const int screens[][2]={{640,480},{1024,768},{1920,1080},{2560,1080}};
 for(const auto& screen:screens)for(bool autoScale:{false,true}){regions.clear();BackgroundPage(true,screen[0],screen[1],autoScale);bool pause=false,progress=false;
  for(size_t i=0;i<regions.size();++i){const auto& a=regions[i];assert(a.w>0&&a.h>0&&a.x>=0&&a.y>=0&&a.x+a.w<=screen[0]&&a.y+a.h<=screen[1]);
   if(a.id==928){assert(!pause);pause=true;}if(a.id==929){assert(!progress);progress=true;}
   for(size_t j=i+1;j<regions.size();++j){const auto& b=regions[j];
     if(!(a.x+a.w<=b.x||b.x+b.w<=a.x||a.y+a.h<=b.y||b.y+b.h<=a.y)){
       fprintf(stderr,"Overlapping background hitboxes at %d x %d: %d and %d\n",screen[0],screen[1],a.id,b.id);
       return 1;
     }
   }
  }assert(pause&&progress);regions.clear();BackgroundPage(false,screen[0],screen[1],autoScale);assert(regions.empty());
 }
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-mainui-preferences-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", source)
        exe = folder / "fixture.exe"
        compile_cpp([cpp, locate("skeeto_mainui_layout_model.cpp"), locate("skeeto_mainui_layout.cpp"),
                     locate("skeeto_source_keys.cpp")], exe, flags=(*CPP17, "/W3", "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE], libs=["user32.lib"])
        check_fixture(exe, *(["preferences-only"] if args.preferences_only else []))
        if not args.preferences_only:
            ui = CORE / "ui_main"
            art = folder / "art.exe"
            compile_cpp([Path(__file__).with_name("test_mainui_art.cpp"), ui / "skeeto_mainui_skin.cpp",
                         *sorted((ui / "art").glob("*.cpp")),
                         *sorted((CORE / "menu/shell/art").glob("*.cpp"))], art,
                        flags=(*CPP17, "/MT", "/DNOMINMAX", "/D_CRT_SECURE_NO_WARNINGS"),
                        includes=[CORE], libs=["gdiplus.lib", "gdi32.lib", "user32.lib", "ole32.lib"])
            check_fixture(art)

if __name__ == "__main__":
    main()
