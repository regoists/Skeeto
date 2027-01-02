"""Execute the production loading menu/settings wiring in an x86 fixture.
No VGUI/input rendering is reproduced here; runtime UI remains separate.
"""
import _fixture_paths
from test_support import menu_routes
import test_fast_load as native
from skeeto_core_paths import locate
from test_support.harness import block

source = locate("skeeto_fastload_menu.h").read_text(encoding="utf-8-sig")
draw = source[source.index("void FastLoadMenuPaint("):]
assert 'pageNav(MenuPageSubCount(g_menuPage))' in draw,'multi-page loading settings must draw the shared red navigation hint'

table = source[source.index("enum class FastLoadMenuAction"):source.index("bool FastLoadMenuKey(")]
transition_row = table.split("{UiId::FastLoadLocalTransition,", 1)[1].split("{UiId::FastLoadMapPacks,", 1)[0]
assert "取消本地过关切图等待(Beta)" in transition_row
assert "此功能目前有bug，可能会造成出安全屋后异常触发加载。" not in transition_row
assert "此功能目前有bug，可能会造成出安全屋后异常触发加载。" in draw
assert "RGB(255, 56, 56)" in draw and "FastLoadLocalTransitionBug" in draw
english = locate("skeeto_ui_en.inc").read_text(encoding="utf-8-sig")
assert 'L"[5] Skip local chapter transition wait (Beta) %s"' in english
assert "This feature currently has a bug and may trigger an unexpected load after leaving the safe room." in english
routes = menu_routes.load()
assert all(routes[page].key == "FastLoadMenuKey" for page in ("kMenuPageFastLoad", "kMenuPageFastLoadExperiments"))
keys = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
menu = locate("skeeto_fastload_menu.cpp").read_text(encoding="utf-8-sig")
# Production dispatcher body; the route switch is narrowed to the loading pages.
key = menu[menu.index("bool FastLoadMenuKey("):] + '''
static void MenuRouteKey(int digit) {
    if (g_menuPage == kMenuPageFastLoad || g_menuPage == kMenuPageFastLoadExperiments) FastLoadMenuKey(digit);
}
''' + block(keys, r"^static void MenuProcessKeyImpl\(int digit\) \{")
owner = locate("skeeto_fastload_game_pump.cpp").read_text(encoding="utf-8-sig")
status = "\n".join(block(owner, r"^(?:skload::Status|bool) " + name + r"\(") for name in (
    "FastLoadAttachStatus", "FastLoadDisplayStatus", "FastLoadLocalTransitionActive",
))
assert "skeeto_fast_load.h" not in source + menu
assert "FastLoadLocalTransitionActive()" in draw
chat = locate("skeeto_load_chat.cpp").read_text(encoding="utf-8-sig")
chat_pump = chat[chat.index("void LoadChatTimePump("):]


native.FIXTURE = r'''
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include "clientux/loading/skeeto_fast_load.h"
#include "shared/skeeto_ui_text.cpp"
#include "shared/ui_ids/system.generated.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include "settings/skeeto_settings_registry.cpp"
#include "settings/skeeto_settings_fields.cpp"
#include "test_support/settings_capture.h"
#include "settings/skeeto_fast_load_settings.cpp"
// Registry behaviour for one owner: field rows first, then its custom parser.
static void FastLoadSaveSettings(FILE* f) { WriteSettingFieldsForFixture(f, kFastLoadFields, static_cast<int>(sizeof(kFastLoadFields) / sizeof(kFastLoadFields[0]))); }
static void FastLoadResetSettings() { SkeetoSettingsFieldsReset(kFastLoadFields, static_cast<int>(sizeof(kFastLoadFields) / sizeof(kFastLoadFields[0]))); FastLoadSettingsReset(); }
static bool FastLoadLoadSetting(const char* line) {
    const char* eq = strchr(line, '=');
    char key[64]{};
    if (!eq || eq <= line || static_cast<size_t>(eq - line) >= sizeof(key)) return false;
    memcpy(key, line, eq - line);
    bool known = !strcmp(key, "fast_load_master") || !strcmp(key, "fast_load_async");
    for (const SkeetoSettingsField& field : kFastLoadFields)
        if (field.key && !strcmp(field.key, key)) known = true;
    SkeetoSettingsFieldsLoad(kFastLoadFields, static_cast<int>(sizeof(kFastLoadFields) / sizeof(kFastLoadFields[0])), key, eq + 1, false);
    FastLoadCustomLoad(key, eq + 1);
    return known;
}
static std::atomic_bool g_fastLoadReport{false},g_fastLoadReset{false},g_fastLoadLocalLevel{false};
static int immediatePumps=0;
static void FastLoadPumpIfOwner(){++immediatePumps;}
static bool g_menuVisible=true;
static int g_menuPage=kMenuPageFastLoad,g_menuSub=0;
static void MenuNavigate(int page, int sub = 0, int = -1, int = -2) { g_menuPage = page; g_menuSub = sub; }
static unsigned saves=0,sounds=0;
static void SaveSettings(){++saves;}
static void EngClientCmd(const char*){++sounds;}
static bool MenuDiscoveryPage(int){return false;}
static void MenuDiscoveryKey(int){}
static void require(bool ok,const char* why) {
    if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}
}
''' + table + key + status + block(owner,r'^void FastLoadRequestProbe\(') + r'''
static std::atomic_bool g_run{true};
static DWORD chatTick=0, chatMs=0;
static int chatAttempts=0;
static bool chatReady=false, chatPolicy=true;
static bool SkeetoFeaturesOn(){return chatPolicy;}
static bool LoadChatSay(DWORD ms){++chatAttempts;chatMs=ms;return chatReady;}
#define GetTickCount() chatTick
''' + chat_pump + r'''
#undef GetTickCount
static void CheckChatTiming(){
    g_fastLoadSettings.chatTime=true;
    chatTick=100; LoadChatTimePump(true,false,true);
    chatTick=700; LoadChatTimePump(true,false,true);
    chatTick=1300; LoadChatTimePump(false,false,true);
    require(chatAttempts==0,"wait for in-game HUD without changing measured duration");
    chatTick=1600; LoadChatTimePump(false,true,true);
    require(chatAttempts==1 && chatMs==1200,"retry carries actual loading duration");
    chatReady=true; chatTick=1700; LoadChatTimePump(false,true,true);
    LoadChatTimePump(false,true,true);
    require(chatAttempts==2 && chatMs==1200,"emit once after successful print");

    chatTick=2000; LoadChatTimePump(true,false,true);
    chatTick=2100; LoadChatTimePump(false,false,false);
    chatTick=2200; LoadChatTimePump(false,true,true);
    require(chatAttempts==2,"disconnect clears pending notice");

    chatTick=3000; LoadChatTimePump(true,false,true);
    chatPolicy=false; LoadChatTimePump(true,false,true);
    chatPolicy=true; LoadChatTimePump(false,true,true);
    require(chatAttempts==2,"policy off clears armed load");

    chatTick=4000; LoadChatTimePump(true,false,true);
    chatTick=4050; LoadChatTimePump(false,false,true);
    chatTick=12051; LoadChatTimePump(false,true,true);
    require(chatAttempts==2,"retry expires after eight seconds");

    chatTick=0xfffffff0u; LoadChatTimePump(true,false,true);
    chatTick=0x20u; LoadChatTimePump(false,true,true);
    require(chatAttempts==3 && chatMs==48,"tick rollover retains duration");
}
static unsigned mode(){const bool async=g_fastLoadSettings.asyncMesh||g_fastLoadSettings.asyncCollide||g_fastLoadSettings.asyncAnims;
    return skload::ConfiguredMode(g_fastLoadSettings.enabled,g_fastLoadSettings.pathReuse,
    g_fastLoadSettings.vpkSkip,async,g_fastLoadSettings.wait,g_fastLoadSettings.localReady,g_fastLoadSettings.earlyView,g_fastLoadSettings.diag,(g_fastLoadSettings.lessModelData?1u:0u)|(g_fastLoadSettings.lessTouch?2u:0u)|(g_fastLoadSettings.lessPreload?4u:0u)|(g_fastLoadSettings.lessTextureWarmup?8u:0u),(g_fastLoadSettings.mapPacks?1u:0u)|(g_fastLoadSettings.fileFilter?2u:0u));}
static void CheckMenuStatus(){
    using skload::Status;
    SkeetoSettingsResetAll();
    skload::g_status=Status::Off;
    skload::g_localTransitionWait.status=Status::Ready;
    require(FastLoadAttachStatus()==Status::Off && FastLoadDisplayStatus()==Status::Off,
        "disabled master ignores transition status");
    g_fastLoadSettings.enabled=g_fastLoadSettings.localTransition=true;
    require(FastLoadDisplayStatus()==Status::Off,"transition status requires a local level");
    g_fastLoadLocalLevel=true;
    require(FastLoadDisplayStatus()==Status::Ready && FastLoadLocalTransitionActive(),
        "local transition may be ready independently of attach");
    skload::g_status=Status::Conflict;
    skload::g_localTransitionWait.status=Status::PatchFailed;
    require(FastLoadAttachStatus()==Status::Conflict && FastLoadDisplayStatus()==Status::Conflict
        && !FastLoadLocalTransitionActive(),"attach failure remains primary");
    skload::g_localTransitionWait.owned=true;
    require(FastLoadLocalTransitionActive(),"owned transition remains active on a failed restore");
    skload::g_status=Status::Off;
    skload::g_localTransitionWait={};
    g_fastLoadLocalLevel=false;
}
int main(){
    CheckMenuStatus();
    SkeetoSettingsResetAll();
    require(!mode() && g_fastLoadSettings.asyncMesh && g_fastLoadSettings.asyncCollide
        && !g_fastLoadSettings.asyncAnims && g_fastLoadSettings.chatTime
        && !g_fastLoadSettings.wideDirectories && !g_fastLoadSettings.missSpan && !g_fastLoadSettings.reuseGraphics && !g_fastLoadSettings.keepIndex && !g_fastLoadSettings.readAhead,"published defaults");
    g_fastLoadSettings.asyncMesh = g_fastLoadSettings.asyncCollide = g_fastLoadSettings.chatTime = false;
    for(const char* old:{"fast_load_enabled","fast_load_native_async","fast_load_diagnostics"})
        SkeetoSettingsLoadDispatch(old, "1");
    require(!g_fastLoadSettings.enabled && !g_fastLoadSettings.asyncMesh
        && !g_fastLoadSettings.asyncCollide && !g_fastLoadSettings.diag,"retired keys do not alter live settings");
    bool* page1[]={&g_fastLoadSettings.enabled,&g_fastLoadSettings.pathReuse,&g_fastLoadSettings.vpkSkip,
        &g_fastLoadSettings.asyncMesh,&g_fastLoadSettings.asyncCollide,&g_fastLoadSettings.wait,&g_fastLoadSettings.earlyView,&g_fastLoadSettings.localReady};
    const unsigned expected[]={0,9,25,57,57,61,189,253};
    for(int i=0;i<8;++i){MenuProcessKeyImpl(i+1);require(*page1[i] && saves==unsigned(i+1) && mode()==expected[i],"main row toggles its actual runtime setting and saves");}
    require(_countof(kFastLoadMenuItems)==13 && _countof(kFastLoadExperimentItems)==13 && FastLoadMenuPageCount(kMenuPageFastLoadExperiments)==2
        && !FastLoadMenuItemAt(0,0) && !FastLoadMenuItemAt(0,10) && FastLoadMenuItemAt(1,4)
        && !FastLoadMenuItemAt(1,5) && !FastLoadMenuItemAt(2,1),"main table owns 9+4 bounds");
    require(FastLoadMenuItemAt(0,9)->action==FastLoadMenuAction::OpenExperiments
        && FastLoadMenuItemAt(1,1)->label==UiId::FastLoadChatTime,"experiment entry immediately precedes timer");
    MenuProcessKeyImpl(9);require(g_menuPage==kMenuPageFastLoadExperiments && g_menuSub==0 && saves==8,"white entry opens experiment page without saving");
    bool* choices[]={&g_fastLoadSettings.asyncAnims,&g_fastLoadSettings.lessModelData,&g_fastLoadSettings.lessTouch,&g_fastLoadSettings.lessPreload,&g_fastLoadSettings.localTransition,&g_fastLoadSettings.mapPacks,&g_fastLoadSettings.fileFilter,&g_fastLoadSettings.lessTextureWarmup,
        &g_fastLoadSettings.wideDirectories,&g_fastLoadSettings.missSpan,&g_fastLoadSettings.reuseGraphics,&g_fastLoadSettings.keepIndex,&g_fastLoadSettings.readAhead};
    for(int i=0;i<13;++i){g_menuSub=i/9;MenuProcessKeyImpl(i%9+1);require(*choices[i] && saves==unsigned(9+i),"experimental row toggles and saves independently");}
    MenuProcessKeyImpl(5);require(saves==21,"empty experimental digit does nothing");
    MenuProcessKeyImpl(0);require(g_menuPage==kMenuPageFastLoad && g_menuSub==0,"experiment back returns to its parent entry page");
    g_menuSub=1;MenuProcessKeyImpl(1);MenuProcessKeyImpl(2);MenuProcessKeyImpl(3);MenuProcessKeyImpl(4);
    require(g_fastLoadSettings.chatTime && g_fastLoadSettings.diag && g_fastLoadReport && g_fastLoadReset && immediatePumps==0 && saves==23,"parent timer/diagnostic/actions retain behavior");
    g_menuSub=0;MenuProcessKeyImpl(1);require(mode()==0 && saves==24,"master off suppresses all selected experiments");
    FILE* f=nullptr;require(tmpfile_s(&f)==0 && f,"serialization fixture file");FastLoadSaveSettings(f);rewind(f);
    for(auto* v:page1)*v=false;for(auto* v:choices)*v=false;
    g_fastLoadSettings.wait=g_fastLoadSettings.earlyView=g_fastLoadSettings.chatTime=g_fastLoadSettings.localReady=g_fastLoadSettings.localTransition=g_fastLoadSettings.diag=false;
    char row[256];unsigned count=0;while(std::fgets(row,sizeof(row),f)){require(FastLoadLoadSetting(row),"every emitted key reads back");++count;}std::fclose(f);
    require(count==23 && !g_fastLoadSettings.enabled && mode()==0,"master and 23 settings round trip");
    for(unsigned i=1;i<8;++i)require(*page1[i],"main choices retained with master off");
    for(auto* v:choices)require(*v,"experimental choices round trip independently");
    FastLoadLoadSetting("fast_load_async=0");require(g_fastLoadSettings.asyncMesh && g_fastLoadSettings.asyncCollide && g_fastLoadSettings.asyncAnims,"split keys retain their published meaning");
    FastLoadResetSettings();FastLoadLoadSetting("fast_load_async=0");require(!g_fastLoadSettings.asyncMesh && !g_fastLoadSettings.asyncCollide && !g_fastLoadSettings.asyncAnims,"published combined key remains supported");
    require(FastLoadLoadSetting("fast_load_async_anims=1"), "split key can override combined default");
    require(FastLoadLoadSetting("fast_load_async=1") && !g_fastLoadSettings.asyncMesh
        && !g_fastLoadSettings.asyncCollide && g_fastLoadSettings.asyncAnims,
        "later combined key cannot override any split setting");
    MenuProcessKeyImpl(0);require(g_menuPage==0 && g_menuSub==0,"parent return lands on the root; the shell picks the subpage");
    g_menuPage=kMenuPageFastLoad;g_menuVisible=false;MenuProcessKeyImpl(1);require(!g_fastLoadSettings.enabled && saves==24,"hidden menu ignores numeric input");
    CheckChatTiming();
    std::puts("PASS loading menu and chat timing: main/experimental navigation, controls, master, settings round trip");
}
'''

if __name__ == "__main__":
    native.main()
