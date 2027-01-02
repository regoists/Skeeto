"""Exercise the production ESC context gate on MSVC x86; no game process needed."""
import _fixture_paths
import sys
from pathlib import Path
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp, check_fixture

ROOT = Path(__file__).resolve().parents[2]
from skeeto_core_paths import locate
import tempfile

def function(source, marker):
    assert marker in source, "ESC context gate has not been implemented"
    start = source.index(marker)
    opening = source.index("{", start)
    while ";" in source[start:opening]:
        start = source.index(marker, start + len(marker))
        opening = source.index("{", start)
    depth, at = 1, opening + 1
    while depth:
        depth += (source[at] == "{") - (source[at] == "}")
        at += 1
    return source[start:at]


def section(unit, start, end):
    return unit[unit.index(start):unit.index(end, unit.index(start))]


def main():
    editor = locate("skeeto_escui_editor.cpp").read_text(encoding="utf-8")
    gate = function(editor, "static bool EscUiContext(")
    layout = locate("skeeto_escui_layout.h")
    assert layout.exists(), "ESC editable layout model has not been implemented"
    source = '#define NOMINMAX\n#include <Windows.h>\n#include <cassert>\n#include <cstring>\n#include "' + layout.as_posix() + '"\n#include "' + (layout.parent / 'skeeto_escui_io.h').as_posix() + '"\n' + gate + r'''
int main() {
    // Every ownership-domain combination: off/exit/policy/disconnect/loading releases ownership.
    for (int bits=0;bits<64;++bits) {
        bool enabled=bits&1, running=bits&2, allowed=bits&4, connected=bits&8;
        bool inGame=bits&16, loading=bits&32;
        bool expected=(bits&31)==31 && !(bits&32);
        assert(EscUiContext(enabled,running,allowed,connected,inGame,loading)==expected);
    }
    static skesc::Layout model{};model=skesc::Defaults(); assert(skesc::Valid(model));
    int first=0;while(model.items[first].action!=8)++first;
    assert(skesc::Hit(model,150,210,false)==first);
    model.items[first].visible=false; assert(skesc::Valid(model));
    assert(skesc::Hit(model,150,210,false)==-1);
    model=skesc::Defaults(); assert(skesc::Erase(model,0));
    assert(skesc::Add(model,1)); assert(skesc::Erase(model,0));
    assert(skesc::Valid(model));
    while(model.count<skesc::kMaxItems)assert(skesc::Add(model,2));
    assert(!skesc::Add(model,2));
    model=skesc::Defaults();
    std::strcpy(model.items[0].zh,u8"音量调节"); std::strcpy(model.items[0].en,"Audio & music");
    model.items[0].color=4; model.items[3].visible=false;
    static char text[skesc::kFileBytes]{}; auto size=skesc::Format(model,text,sizeof(text)); assert(size>0);
    static skesc::Layout loaded{};assert(skesc::Parse(text,size,loaded));
    assert(loaded.count==model.count && loaded.items[0].color==4 && !loaded.items[3].visible);
    assert(std::strcmp(loaded.items[0].zh,u8"音量调节")==0);
    assert(std::strcmp(loaded.items[0].en,"Audio & music")==0);
    static skesc::Layout original{};original=loaded;
    assert(!skesc::Parse(text,size-4,loaded)); assert(std::memcmp(&loaded,&original,sizeof(loaded))==0);
    assert(!skesc::Parse("SKEETO_ESC_UI 9\n",16,loaded));
    model.items[0].x=-1;assert(!skesc::Valid(model));
    skesc::ClampItem(model,0);assert(skesc::Valid(model));
    model.items[0].zh[0]=-64;model.items[0].zh[1]=-128;model.items[0].zh[2]=0;
    assert(!skesc::Valid(model));
    model=skesc::Defaults();model.items[3].visible=false;
    assert(skesc::NextAction(model,2,1)==4);
    int lastRoot=0;for(int i=0;i<model.count;++i)if(model.items[i].parent<0&&model.items[i].visible&&model.items[i].action)lastRoot=i;
    assert(skesc::NextAction(model,0,-1)==lastRoot);
    assert(skesc::Move(model,model.count-1,1)==model.count-1); assert(skesc::Move(model,7,-1)==6);
    int integers[2]{}; assert(!skesc::Numbers("count 4294967297","count",integers,1));
    assert(!skesc::Numbers("count 1 garbage","count",integers,1));
    static skesc::Layout geo{};geo=skesc::Defaults();geo.count=3;
    for(int i=0;i<3;++i){auto& b=geo.items[i];skesc::SetAction(b,2);b.x=32+i*200;b.y=200+i*12;b.w=100;b.h=56;b.parent=-1;}
    bool chosen[skesc::kMaxItems]{};chosen[0]=chosen[1]=chosen[2]=true;
    assert(skesc::Valid(geo));assert(skescgeo::Arrange(geo,chosen,1,0));
    assert(geo.items[0].x==232&&geo.items[2].x==232);
    geo.items[0].y=100;geo.items[1].y=190;geo.items[2].y=400;
    assert(skescgeo::Arrange(geo,chosen,1,10));assert(geo.items[1].y==250&&geo.items[2].y==400);
    geo.items[1].y=120;geo.items[2].y=140;static skesc::Layout unchanged{};unchanged=geo;
    assert(!skescgeo::Arrange(geo,chosen,1,10));assert(!memcmp(&geo,&unchanged,sizeof(geo)));
    geo=unchanged;skescgeo::Move(geo,chosen,-1000,0);assert(geo.items[0].x==0&&geo.items[1].x==0);
    geo.items[0].x=35;geo.items[1].x=200;geo.items[1].y=200;geo.items[2].x=400;
    bool single[skesc::kMaxItems]{};single[0]=true;int visible[]={0,1,2};
    geo.items[0].x=203;auto snap=skescgeo::Align(geo,0,single,visible,3,false);
    assert(snap.x==200&&snap.dx==-3);
    chosen[1]=chosen[2]=false;unchanged=geo;assert(!skescgeo::Arrange(geo,chosen,0,0));assert(!memcmp(&geo,&unchanged,sizeof(geo)));
    wchar_t folder[1024]{},path[1024]{};assert(GetCurrentDirectoryW(1024,folder));
    swprintf_s(path,L"%s\\left4dead2\\skeeto\\escmenu\\current.hud",folder);
    loaded=original;assert(skescio::Load(path,loaded)==0);
    assert(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES);
    model=skesc::Defaults();assert(skescio::Save(path,model));
    assert(skescio::Load(path,loaded)==1);
    HANDLE held=CreateFileW(path,GENERIC_READ,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);assert(held!=INVALID_HANDLE_VALUE);
    model.backdrop=80;assert(!skescio::Save(path,model));CloseHandle(held);
    assert(skescio::Load(path,loaded)==1 && loaded.backdrop==0);
    HANDLE corrupt=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    DWORD written=0;assert(WriteFile(corrupt,"bad",3,&written,nullptr));CloseHandle(corrupt);
    original=loaded;assert(skescio::Load(path,loaded)==-1 && std::memcmp(&loaded,&original,sizeof(loaded))==0);
}
'''
    source = source.replace("int main() {", '#include "' + (layout.parent / "skeeto_escui_geometry.h").as_posix() + '"\nint main() {')
    harness = '#include <atomic>\n#include "' + locate("skeeto_ui_text.cpp").as_posix() + '"\n'
    harness += '#include "ui_esc/skeeto_escui_editor.h"\n#include "ui_esc/skeeto_escui_controls.h"\n#include "settings/skeeto_escmenu_settings.h"\n'
    settings = locate("skeeto_escmenu_settings.cpp").read_text(encoding="utf-8-sig")
    harness += """
static int settingsSaves=0;
static void RequestDeferredSettingsSave(unsigned deadline){assert(deadline==144u);++settingsSaves;}
"""
    # ESC edits replace the existing deadline with a 400 ms save, even across rollover.
    harness += "\n#define GetTickCount() 0xffffff00u\n"
    harness += section(settings, "static int s_theme", "static const SkeetoSettingsField") + "\n#undef GetTickCount\n"
    harness += section(editor, "static int g_escUiDraftTheme=", "static std::atomic_int g_escUiRequest")
    harness += function(editor, "enum class EscUiStatus") + ';\n'
    harness += r'''
static skesc::Layout g_escUiLayout{},g_escUiDraft{},g_escUiIoLayout{};
static bool g_escUiIoBusy=false,g_escUiWritable=true,g_escUiEditing=false,g_escUiEditRequested=false;
static bool g_escUiTextDirty=false,g_escUiSeed=false,g_escUiDraftAvailable=false;
static bool g_escUiConfirmCurrent=false,g_escUiConfirmProfile=false;
static bool g_escUiOwned=false,g_escUiDraw=false;
static unsigned int g_escUiHome=0,g_escUiParent=0;
static void EscUiNativeRelease(){}
static int g_escUiTextIndex=-1,g_escUiTextLanguage=0,g_escUiDrag=-1,g_escUiPressed=-1;
static int g_escUiSliderDrag=-1,g_escUiPick=0,g_escUiPickPage=0;
static int g_escUiFlyout=-1,g_escUiFlyoutPage=0,g_escUiFocus=0;
static wchar_t g_escUiCvarFields[4][64]{};
static int g_escUiSelected=0,g_escUiIoKind=0,g_escUiIoProfile=1,g_escUiProfile=1;
static std::atomic_int g_escUiIoJob{0},g_escUiIoResult{0};
static EscUiStatus g_escUiStatus=EscUiStatus::Ready;
static unsigned g_escUiTextRequest=0;
#include "platform/skeeto_text_input.h"
static unsigned MainUiServicesText(const wchar_t*,const char*){return 1;}
static int openedFolders=0;
static bool MainUiServicesOpen(int,const char*){++openedFolders;return true;}

static bool g_optEscMenuUi=true;
static void EscUiSetEnabled(bool enabled){g_optEscMenuUi=enabled;}
static void EscUiRequestEditor(){}
static void EscUiShow(bool){}
static bool g_escUiMulti[skesc::kMaxItems]{};
static bool g_escUiMapInfoWanted=false;
#include "test_support/hud_visibility.h"
static XhairSettings fixtureXhair;
const XhairSettings& g_xhairSettings = fixtureXhair;
static int extrasClosed=0;
static void EscUiExtrasClose(){++extrasClosed;}

'''
    harness += '#include "shared/ui_ids/common.generated.h"\n'
    harness += function(editor, "static void EscUiSelectOne(") + "\n"
    harness += function(editor, "static void EscUiRefreshMapWanted(") + "\n"
    for marker in ["static bool EscUiPostIo(", "static void EscUiConfigPump(",
                   "static void EscUiCancelText(", "static void EscUiAbortEditor(",
                   "static void EscUiLayoutChanged(", "static void EscUiBeginEditor(",
                   "static void EscUiSuspendInput(", "static void EscUiRestore("]:
        harness += function(editor, marker) + '\n'
    harness += function(editor, "static void EscUiRevealSelected(")
    harness += function(editor, "static void EscUiOpenFlyout(")
    for marker in ["static COLORREF EscUiColor(", "static COLORREF EscUiTextColor(", "static COLORREF EscUiItemColor("]:
        harness += function(editor, marker)
    harness += function(editor, "static void EscUiTextStart(")
    harness += function(editor, "static void EscUiPickOpen(")
    harness += function(editor, "void EscUiEditorAction(")
    harness += function(editor, "void EscUiApplySetup(")
    # Exercise the actual tab dispatch and Paint choice without a game window.
    harness += "static void click_theme(int action) {" + function(editor, "if(EscUiThemeTab(action))") + "}\n"
    harness += "static int shown_theme() {" + section(editor, "const int theme=", "EscUiFrame frame(") + "return theme;}\n"
    harness += r'''
// Inject only the Win32 key source. The actual edge logic is shared by both
// menus, while each owner retains a separate sample and back-key choice.
static short asyncKeys[256]{};
static int samples=0;
static short sampleKey(int vk){++samples;return asyncKeys[vk];}
#define GetAsyncKeyState sampleKey
#include "shared/skeeto_ui_keys.h"
#undef GetAsyncKeyState
static void check_keys(){
    UiMenuKeys home{},editor{},pause{};
    asyncKeys[VK_BACK]=asyncKeys[VK_LBUTTON]=asyncKeys[VK_UP]=-32768;
    editor.PollAsync(VK_ESCAPE,true);
    assert(samples==1 && editor.click.pressed && !editor.up.held);
    home.PollAsync(VK_ESCAPE);
    pause.PollAsync(VK_BACK);
    assert(home.up.pressed && !home.back.pressed && pause.back.pressed && pause.up.pressed);
    pause.PollAsync(VK_BACK);
    assert(pause.click.held && !pause.click.pressed && !pause.up.pressed);
    asyncKeys[VK_LBUTTON]=0;
    pause.PollAsync(VK_BACK);
    assert(pause.click.released && home.click.held && editor.click.held);
    pause.PollAsync(VK_BACK);assert(!pause.click.released);
}

static void check_controls(){
    skesc::Layout l{};
    auto add=[&](int action,int x,int parent=-1) {
        assert(skesc::Add(l,action,parent));
        auto& b=l.items[l.count-1];b.x=x;b.y=260;b.w=230;b.h=65;
    };
    add(skesc::kResume,30);add(0,30);add(skesc::kResume,1460);
    for(int i=0;i<10;++i)add(skesc::kResume,1460,0);
    EscUiFrame home(l,false,1,1920,1080);
    home.Collect(-1,0);home.Panel(false,true,false);home.Cursor(40,270);
    assert(home.hasResume);
    assert(home.HitTest(false,false)==0 && home.HitTest(true,false)==-1);
    assert(home.Focus(-1)==0 && home.StepFocus(0,1)==2 && home.StepFocus(2,-1)==0);
    EscUiFrame flyout(l,false,1,1920,1080);
    flyout.Collect(0,1);flyout.Panel(true,false,false);
    assert(!flyout.hasResume);
    assert(flyout.pages==2 && flyout.count==4); // Two children and the unobstructed rail.
    flyout.Cursor(1470,262);assert(flyout.HitTest(false,false)==12);
    flyout.Cursor(1712,960);assert(flyout.HitTest(false,false)==905);
    EscUiFrame editor(l,true,1,1920,1080);
    editor.Collect(0,0);editor.Panel(true,false,false);
    assert(editor.controlCount==EscUiFrame::capacity);
    int tabs=0;
    for(int i=0;i<editor.controlCount;++i){
        const auto& tab=editor.controls[i];
        if(!EscUiThemeTab(tab.id))continue;
        assert(tab.id==kEscThemeFirst+tabs++ && tab.w>=180);
        assert(tab.x>=184 && tab.x+tab.w<1280 && tab.y>=72 && tab.y+tab.h<editor.cy);
        editor.Cursor(tab.x+tab.w/2,tab.y+tab.h/2);
        assert(editor.HitTest(false,false)==tab.id);
    }
    assert(tabs==kEscUiThemeCount);
    editor.Cursor(1536,502);assert(editor.HitTest(false,false)==kEscOpacity && editor.OpacityAt(kEscOpacity)==100);
    // An IO job finishing between mouse-down and mouse-up cannot turn a
    // blocked opacity drag into a click on the newly loaded draft.
    assert(editor.HitTest(false,true)==-1);
    assert(!EscUiProperty(kEscOpacity) && !EscUiProperty(kEscUniformOpacity) && !EscUiProperty(kEscInherit));
    assert(!EscUiProperty(kEscPropertyFirst-1) && !EscUiProperty(kEscPropertyFirst+int(_countof(kEscUiEditItems))));
    for(int i=0;i<int(_countof(kEscUiEditItems));++i){
        const auto row=EscUiFrame::Property(i);
        assert(EscUiProperty(row.id)==&kEscUiEditItems[i]);
        if(kEscUiEditItems[i].action==EscUiEditAction::Opacity)continue;
        editor.Cursor(row.x+1,row.y+1);
        assert(editor.HitTest(false,false)==row.id);
        assert(editor.HitTest(false,true)==(kEscUiEditItems[i].action==EscUiEditAction::Cancel?row.id:-1));
    }
    editor.Cursor(1656,502);assert(editor.OpacityAt(kEscOpacity)==50);
    editor.Cursor(1790,502);assert(editor.HitTest(false,false)==kEscInherit && editor.OpacityAt(kEscOpacity)==0);
    assert(editor.HitTest(false,true)==-1);
    EscUiFrame picker(l,true,1,1920,1080);
    picker.Collect(-1,0);picker.Picker(11,0,0);
    picker.Cursor(736,358);assert(picker.HitTest(true,false)==kEscUniformOpacity && picker.OpacityAt(kEscUniformOpacity)==50);
    assert(picker.HitTest(true,true)==-1);
    picker.Cursor(1030,156);assert(picker.HitTest(true,true)==2000);
    picker.Cursor(25,367);assert(picker.HitTest(false,false)==1 && picker.HitTest(true,false)==-1);
    bool selected[skesc::kMaxItems]={true,true};
    EscUiDrag drag;drag.Start(picker,1);picker.Cursor(89,431);drag.Move(picker,1,selected,false);
    assert(l.items[0].x==130 && l.items[1].x==130 && l.items[1].y==360);
    picker.mx=359;picker.my=424;drag.Start(picker,1);
    picker.mx+=30;picker.my+=12;drag.Move(picker,1,selected,false);
    assert(l.items[1].w==260 && l.items[1].h==77 && l.items[0].w==230);
}

static void check_editor(){
    check_keys();
    check_controls();
    // These IDs are stored in player layouts. Native commands include both flyouts.
    const char* expected[] = {
        nullptr,"ReturnToGame","Audio","Video","KeyboardMouse",nullptr,nullptr,nullptr,
        "GoIdle","InviteUI_Steam","BootPlayer","ChangeChapter","StatsAndAchievements","Addons",
        nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,
        "ChangeDifficulty","ChangeScenario","RestartScenario","ReturnToLobby","ChangeAllTalk",
        "FlmVoteFlyout",nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,"FlmOptionsFlyout"
    };
    static_assert(_countof(expected)==skesc::kActionCount);
    for(int lang=0;lang<2;++lang){
        g_uiEnglish=lang!=0;
        for(int i=0;i<skesc::kActionCount;++i){
            const char* cmd=skesc::NativeCommand(i);
            assert(expected[i] ? cmd&&!strcmp(cmd,expected[i]) : !cmd);
            skesc::Item row{};row.action=i;
            wchar_t out[128]{};
            assert(*skesc::ActionLabel(i));
            const auto* caption=i==0?UiText(UiId::EscUiTitle,L"游戏菜单")
                :skesc::ActionLabel(i==skesc::kPinnedSlider?skesc::kSlider:i);
            assert(!wcscmp(skesc::ItemLabel(row,out),caption));
            strcpy_s(row.zh,"custom");strcpy_s(row.en,"override");
            assert(!wcscmp(skesc::ItemLabel(row,out),lang?L"override":L"custom"));
        }
    }
    g_uiEnglish=false;
    using State = skesc::CommandState;
    skesc::Item toggle{};
    assert(skesc::ItemCommandState(toggle) == State::None);
    toggle.action = skesc::kCommand;
    assert(skesc::ItemCommandState(toggle) == State::None);
    for (int state = 0; state < 8; ++state) {
        const bool paused = (state & 4) != 0;
        const bool world = (state & 2) != 0, custom = (state & 1) != 0;
        testHudVisibility = {custom, paused};
        testWorldDisplay.hidden = world;
        auto expectLayer = [&](const char* command, bool hidden) {
            strcpy_s(toggle.parameter, command);
            auto expected = paused ? (hidden ? State::HiddenPaused : State::ShownPaused)
                                   : (hidden ? State::Hidden : State::Shown);
            assert(skesc::ItemCommandState(toggle) == expected);
            assert(*skesc::StateLabel(expected));
        };
        expectLayer("skeeto_hud_toggle", custom);
        expectLayer("skeeto_world_hud_toggle", world);
        strcpy_s(toggle.parameter, "skeeto_hud_pause");
        assert(skesc::ItemCommandState(toggle) == (paused ? State::Paused : State::Running));
        assert(WorldHudHidden() == (paused || world));
    }
    testHudVisibility = {};
    testWorldDisplay = {};
    strcpy_s(toggle.parameter,"skeeto_xhair_toggle");
    assert(skesc::ItemCommandState(toggle)==State::Shown);
    fixtureXhair.hideAll=true;assert(skesc::ItemCommandState(toggle)==State::Hidden);
    fixtureXhair.hideAll=false;
    g_escUiLayout=skesc::Defaults();EscUiBeginEditor();g_escUiDraft.items[0].x=500;
    const int original=EscUiTheme();
    assert(original==6 && EscUiMotionEnabled()); // BLOOM
    for(int i=0;i<kEscUiThemeCount;++i){
        click_theme(kEscThemeFirst+i);
        assert(shown_theme()==i&&EscUiTheme()==original&&!settingsSaves);
    }
    click_theme(kEscThemeFirst+1);
    EscUiEditorAction(EscUiEditAction::Cancel);assert(g_escUiLayout.items[0].x==32&&!g_escUiDraftAvailable);
    EscUiBeginEditor();assert(shown_theme()==original&&!settingsSaves);
    click_theme(kEscThemeFirst); // Classic is a valid draft, not the unset sentinel.
    g_escUiDraft.items[0].x=600;EscUiAbortEditor();
    assert(shown_theme()==original&&!settingsSaves);
    EscUiBeginEditor();assert(shown_theme()==0&&EscUiTheme()==original);
    assert(extrasClosed>0);
    assert(g_escUiDraft.items[0].x==600); // Leaving GameUI keeps this session's draft.
    g_escUiDrag=2;g_escUiPressed=2;g_escUiOwned=true;g_escUiDraw=true;
    static skesc::Layout suspended{};suspended=g_escUiDraft;EscUiRestore();
    assert(g_escUiDrag==-1&&g_escUiPressed==-1&&g_escUiSeed&&!g_escUiOwned&&!g_escUiDraw);
    assert(g_escUiEditing&&std::memcmp(&suspended,&g_escUiDraft,sizeof(suspended))==0);
    g_escUiSelected=0;EscUiEditorAction(EscUiEditAction::Visible);
    assert(!g_escUiDraft.items[0].visible); // All default buttons can be hidden.
    EscUiEditorAction(EscUiEditAction::Action);assert(g_escUiPick==2&&g_escUiDraft.items[0].action==skesc::kMapInfo);
    g_escUiWritable=false;EscUiEditorAction(EscUiEditAction::Apply);
    assert(g_escUiEditing&&g_escUiConfirmCurrent&&g_escUiLayout.items[0].x==32);
    assert(EscUiTheme()==original&&!settingsSaves);
    click_theme(kEscThemeFirst+2);
    assert(!g_escUiConfirmCurrent&&shown_theme()==2);
    EscUiEditorAction(EscUiEditAction::Apply);
    assert(g_escUiConfirmCurrent&&EscUiTheme()==original&&!settingsSaves);
    EscUiEditorAction(EscUiEditAction::Apply);
    assert(!g_escUiEditing&&g_escUiWritable&&g_escUiLayout.items[0].x==600);
    assert(EscUiTheme()==2&&settingsSaves==1);
    assert(!g_escUiMapInfoWanted);
    assert(g_escUiIoBusy&&g_escUiIoKind==1&&g_escUiIoLayout.items[0].x==600);
    static skesc::Layout snapshot{};snapshot=g_escUiIoLayout;assert(!EscUiPostIo(2));
    assert(std::memcmp(&snapshot,&g_escUiIoLayout,sizeof(snapshot))==0); // Busy job is immutable.
    g_escUiIoResult=1;EscUiConfigPump();assert(!g_escUiIoBusy);
    EscUiBeginEditor();g_escUiDraft.items[0].x=700;EscUiEditorAction(EscUiEditAction::SaveProfile);
    assert(!g_escUiIoBusy&&g_escUiConfirmProfile);
    EscUiEditorAction(EscUiEditAction::SaveProfile);assert(g_escUiIoKind==2&&g_escUiIoLayout.items[0].x==700);
    g_escUiIoResult=1;EscUiConfigPump();EscUiEditorAction(EscUiEditAction::LoadProfile);
    static skesc::Layout before{};before=g_escUiDraft;EscUiEditorAction(EscUiEditAction::Delete);
    assert(std::memcmp(&before,&g_escUiDraft,sizeof(before))==0); // Pending load blocks edits.
    g_escUiMulti[7]=true;
    g_escUiIoLayout=skesc::Defaults();g_escUiIoLayout.items[0].x=800;g_escUiIoResult=1;EscUiConfigPump();
    assert(g_escUiMulti[0]&&!g_escUiMulti[7]);
    assert(g_escUiDraft.items[0].x==800&&g_escUiLayout.items[0].x==600); // Import is a draft, not live.
    EscUiEditorAction(EscUiEditAction::LoadProfile);EscUiAbortEditor(true);g_escUiIoLayout.items[0].x=900;
    g_escUiIoResult=1;EscUiConfigPump();assert(!g_escUiEditing&&g_escUiLayout.items[0].x==600);
    EscUiBeginEditor();EscUiEditorAction(EscUiEditAction::OpenProfiles);
    assert(g_escUiIoBusy&&g_escUiIoKind==4&&openedFolders==0);
    g_escUiIoResult=1;EscUiConfigPump();assert(openedFolders==1&&!g_escUiIoBusy);
    click_theme(kEscThemeFirst+1);
    EscUiAbortEditor();
    const int last=kEscUiThemeCount-1;
    EscUiApplySetup(EscUiSetupAction::Theme,last); // A newer numbered-menu choice wins.
    EscUiBeginEditor();assert(shown_theme()==last&&EscUiTheme()==last);
    EscUiEditorAction(EscUiEditAction::Apply);
    assert(!g_escUiEditing&&EscUiTheme()==last&&settingsSaves==1);
}
'''
    source = source.replace("int main() {", "void check_editor();\nint main() {\ncheck_editor();")
    harness = harness.replace("static void check_editor(){", "void check_editor(){")
    source += '\n#include "' + locate("skeeto_xhair_style.h").as_posix() + '"\n' + harness
    # Exercise the real ESC lifetime checks with a serial-changing VGUI table.
    native = locate("skeeto_escui_native.h").read_text(encoding="utf-8-sig")
    lifetime = section(editor, "using EscUiHandleFn", "static bool g_escUiOwned")
    lifetime += section(native, "using EscUiFlagFn", "using EscUiActiveWindowFn")
    lifetime += section(native, "static unsigned int g_escUiMaskedHandle", "static std::atomic_bool")
    lifetime += r"""
static bool g_hvPanelFaulted=false, input=true;
static unsigned serial=1, parentSerial=2, reads=0, writes=0, parentReads=0;
void* g_ipanel=nullptr;
static unsigned HudVguiParent(unsigned p){assert(p==10);++parentReads;return 20;}
static unsigned __fastcall Capture(void*,void*,unsigned panel){
    assert(panel==10||panel==20);
    return panel==10?serial:parentSerial;
}
static unsigned __fastcall Resolve(void*,void*,unsigned id){
    assert(id!=kEscInvalidHandle);
    return id==serial?10u:id==parentSerial?20u:0u;
}
static bool __fastcall Read(void*,void*,unsigned p){assert(p==10);++reads;return input;}
static void __fastcall Write(void*,void*,unsigned p,bool state){assert(p==10);++writes;input=state;}
static EscUiFlagFn g_escUiKeyboardEnabled=(EscUiFlagFn)Read;
static EscUiKeyboardFn g_escUiKeyboardSet=(EscUiKeyboardFn)Write;
"""
    lifetime += function(editor, "static bool EscUiHomeMatches(")
    lifetime += section(native, "static void EscUiNativeKeyboard(", "static void* EscUiNativeFlyoutObject")
    lifetime += r"""
void check_lifetime(){
    g_escUiToHandle=(EscUiHandleFn)Capture;
    g_escUiResolve=(EscUiHandleFn)Resolve;
    g_escUiHome=10;g_escUiParent=20;
    g_escUiHomeHandle=EscUiCapture(10);g_escUiParentHandle=EscUiCapture(20);
    assert(EscUiHomeMatches());
    // Repeated Paint and native flyout toggles preserve the initial state.
    assert(EscUiRememberKeyboard(10));EscUiNativeKeyboard(10,false);
    assert(EscUiRememberKeyboard(10));EscUiNativeKeyboard(10,true);
    EscUiNativeKeyboard(10,false);EscUiRestoreKeyboard();
    assert(input&&writes==4);
    EscUiRestoreKeyboard();assert(writes==4);
    assert(EscUiRememberKeyboard(10));EscUiNativeKeyboard(10,false);
    unsigned before=reads;
    serial=3; // Same address and name, different generation.
    assert(!EscUiHomeMatches()&&parentReads==1);
    EscUiRestoreKeyboard();assert(reads==before&&writes==5);
    assert(EscUiRememberKeyboard(10));EscUiNativeKeyboard(10,true);
    EscUiRestoreKeyboard();assert(!input&&writes==7);
    g_escUiHomeHandle=EscUiCapture(10);parentSerial=4;
    assert(!EscUiHomeMatches()&&parentReads==1);
    assert(EscUiRememberKeyboard(10));before=reads;
    serial=kEscInvalidHandle;
    EscUiRestoreKeyboard();
    assert(!EscUiRememberKeyboard(10)&&reads==before&&writes==7);
    g_escUiHome=g_escUiParent=0;
}
"""
    source = source.replace("int main() {", "void check_lifetime();\nint main() {\ncheck_lifetime();") + lifetime
    with tempfile.TemporaryDirectory(prefix="skeeto-escui-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", source)
        exe = folder / "fixture.exe"
        compile_cpp([cpp, layout.parent / "skeeto_escui_actions.cpp",
                     layout.parent / "skeeto_escui_controls.cpp", CORE / "platform/skeeto_text_input.cpp"], exe, flags=('/O2', *CPP17, '/W4', '/WX', '/D_CRT_SECURE_NO_WARNINGS'), includes=[CORE], libs=['shell32.lib'])
        check_fixture(exe)
        art = folder / "art.exe"
        compile_cpp([Path(__file__).with_name("test_esc_art.cpp"), layout.parent / "skeeto_esc_skin.cpp",
                     *sorted((layout.parent / "art").glob("*.cpp"))], art,
                    flags=('/O2', '/MT', '/DNOMINMAX', '/D_CRT_SECURE_NO_WARNINGS', *CPP17),
                    includes=[CORE], libs=['gdiplus.lib', 'gdi32.lib', 'user32.lib', 'ole32.lib'])
        check_fixture(art)
    print("ESC context / layout / UTF-8 / parser / selection / themed atlas checks passed")


if __name__ == "__main__":
    main()
