"""Run actual main-menu preference/key functions with a fake engine on MSVC x86."""
import _fixture_paths
from test_support.mainui_notices import notice_state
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
    commands = locate("skeeto_skcmd_mainmenu.cpp").read_text(encoding="utf-8-sig")
    editor = locate("skeeto_mainui_editor.cpp").read_text(encoding="utf-8-sig")
    home_view = locate("skeeto_mainui_home_view.cpp").read_text(encoding="utf-8")
    home_paint = locate("skeeto_mainui_home_paint.cpp").read_text(encoding="utf-8-sig")
    services = locate("skeeto_mainui_services.cpp").read_text(encoding="utf-8-sig")
    shortcuts = locate("skeeto_mainui_shortcuts.cpp").read_text(encoding="utf-8")
    dispatch = locate("skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8-sig")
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
static bool keyDown[256]{};
#define GetAsyncKeyState(key) (keyDown[key] ? 0x8000 : 0)
static bool connected=false,inGame=false,loading=false;
static void* g_engine=(void*)1;
static std::atomic_bool g_ready{true};
#include "ui_main/skeeto_mainui_preferences.h"
#include "ui_main/skeeto_mainui_config.h"
#include "ui_main/skeeto_mainui_dispatch.h"
#include "ui_main/skeeto_mainui_shortcuts.h"
#include "platform/skeeto_source_keys.h"
static bool g_mainUiInputSeed=false,g_mainUiEditing=false;
static int g_mainUiEditTextField=0;
static int g_mainUiFlyout=-1,g_mainUiPanel=0,g_mainUiPressed=-1,g_mainUiFocus=0;
static void MainUiEditorSuspendInput(){assert(false);}
static bool MainUiEditorActive(){return g_mainUiEditing;}
static bool MainUiEditorTextActive(){return g_mainUiEditTextField != 0;}
static void RuntimeEvent(const char*,const char*) {}
static std::map<std::string,std::string> bindings;
static std::vector<std::string> commands;
static bool SkeetoFeaturesOn(){return true;}
static bool EngConnected(){return connected;}
static bool EngInGame(){return inGame;}
static bool EngDrawingLoading(){return loading;}
static int bindingReads;
static const char* EngLookupBinding(const char* command){++bindingReads;for(auto& p:bindings)if(p.second==command)return p.first.c_str();return nullptr;}
static void EngClientCmdUnrestricted(const char* command){commands.emplace_back(command);char key[32]{},value[96]{};
 if(sscanf(command,"bind %31s %95s",key,value)==2)bindings[key]=value;
 else if(sscanf(command,"unbind \"%31[^\"]\"",key)==1)bindings.erase(key);
}
static bool Utf8(const char* s,wchar_t* out,int cap){return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,out,cap)>0;}
'''
    source += function(services, "bool MainUiExternalValid(")
    source += f'#include "{locate("skeeto_mainui_services.h").as_posix()}"\n'
    source += '#include "platform/skeeto_text_input.h"\n'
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
    source += function(services, "bool MainUiServicesOpenLogFolder(")
    source += function(services, "bool MainUiServicesOpen(")
    source += function(services, "bool MainUiServicesOpenReport(")

    source += f'#include "{locate("skeeto_ui_text.cpp").as_posix()}"\n'
    source += '#include "shared/ui_ids/common.generated.h"\n#include "shared/ui_ids/main.generated.h"\n'
    source += f'#include "{locate("skeeto_mainui_services.h").as_posix()}"\n'
    source += f'#include "{locate("skeeto_mainui_layout.h").as_posix()}"\n'
    source += shortcuts[shortcuts.index("static MainUiShortcutState") :]
    setup = locate("skeeto_ui_main_menu.h").read_text(encoding="utf-8-sig")
    source += r"""
#include "menu/shell/skeeto_menu_page.h"
static int g_menuPage = kMenuPageMainMenuUi, g_menuSub;
static std::atomic_bool g_mainUiMenuContext{false};
bool MenuSelectChoice(int) { assert(false); return false; }
static void MenuNavigate(int target) { g_menuPage = target; }
static void MainUiSetEnabled(bool) { assert(false); }
static void MainUiShowHome() { assert(false); }
static void MainUiUseNative() { assert(false); }
static void MenuForceClose() { assert(false); }
"""
    source += setup[setup.index("enum class MainUiSetupAction"):setup.index("static constexpr int MainUiSetupItemCount")]
    source += function(locate("skeeto_ui_main_menu.cpp").read_text(encoding="utf-8-sig"), "bool MainUiSetupMenuKey(")
    source += function(home_paint, "COLORREF MainUiBackdropColor(COLORREF accent){")
    source += actions
    source += r"""
static int saves;
static bool busy;
static const char* startupFile;
static int invalidFiles;
int MainUiServicesReadCurrent(char* out, int capacity) {
    if (!startupFile) return 0;
    if (!*startupFile) return -1;
    strcpy_s(out, capacity, startupFile);
    return 1;
}
bool MainUiServicesSaveCurrent(const char*){++saves;return !busy;}
void MainUiServicesMarkCurrentInvalid(){++invalidFiles;}
"""
    config_impl = locate("skeeto_mainui_config.cpp").read_text(encoding="utf-8-sig")
    config_body = config_impl[config_impl.index("static char g_mainUiConfigBody") :]
    source += notice_state(services=True) + config_body
    source += function(dispatch, "void MainUiInterruptInput(")
    source += function(dispatch, "bool MainUiImportHomeProfile(")
    source += '\n#include "ui_main/skeeto_mainui_home_paint.h"\n'
    source += function(home_paint, "COLORREF MainUiAccentColor()")
    source += function(home_view, "COLORREF MainUiSlotColor(int preset)")
    source += function(dispatch, "static bool MainUiAppearanceAction(int action)")
    source += r'''
#include "ui_main/skeeto_mainui_home_view.h"
#include "ui_main/skeeto_mainui_slot_paint.h"
#include "ui_main/skeeto_mainui_hits.h"
static int g_mainUiSw=1920,g_mainUiSh=1080,drawCalls=0;
static MainUiHitList s_homeHits;
static MainUiButton paintedQuit{};
static unsigned long g_mainUiFonts[4]{1,2,3,4};
static bool g_mainUiMouseMode=false;
static std::atomic_bool g_mainUiUnderlay{false};
static bool MainUiMouse(int*,int*){return false;}
static bool MainUiActionAllowed(int, bool){return true;}
'''
    widgets = locate("skeeto_mainui_widgets.h").read_text(encoding="utf-8-sig")
    source += function(widgets, "bool MainUiElementVisible(")
    source += function(widgets, "int MainUiElementPixels(")
    source += r'''
namespace skmain {
struct Box{int x,y,w,h;};
static int banners=0;
static bool Active(){return MainUiTheme()!=0;}
static void Banner(Box){++banners;}
}
void MainUiDrawFriends(const MainUiLayoutSlot&,int,int,int,int,MainUiHitList* reg){if(!reg)++drawCalls;}
void MainUiDrawElement(const MainUiLayoutSlot&,int,int,int,int){++drawCalls;}
void MainUiDrawAccentLine(const MainUiLayoutSlot&,int,int,int,int){++drawCalls;}
static int g_mainUiFontPx[4]{};
void MainUiPaintSlot(const MainUiLayoutSlot&, const MainUiSlotPaintState&, int id, int x, int y,
                     int w, int h, int, const wchar_t*, unsigned) {
    ++drawCalls;
    if (id == 5) paintedQuit = {x,y,x+w,y+h,id};
}
'''
    source += function(dispatch, "int MainUiHit(")
    source += function(home_view, "MainUiLayoutSlot* MainUiLayoutFind(int id)")
    source += function(home_view, "int MainUiSlotHeight(")
    source += function(home_view, "void MainUiDrawSlot(")
    source += function(home_view, "void MainUiDrawLayout(MainUiHitList* registration)")
    source += r'''
static int g_sktFontEpoch=1, measurements, usage;
static wchar_t drawn[192];
static unsigned long MainUiElementFont(int){return 1;}
static void SurfTextAt(unsigned long,int,int,COLORREF,const wchar_t* text){wcscpy_s(drawn,text);}
static int SurfTextWFont(unsigned long,const wchar_t* text){++measurements;return int(wcslen(text))*8;}
static std::vector<const char*> cmdArgs;
static int CmdArgC(int*){return int(cmdArgs.size()+1);}
static const char* CmdArg(int*,int i){return cmdArgs[i-1];}
static void ConEcho(const char*){++usage;}
'''
    source += function(home_paint, "static const wchar_t* MainUiBackdropCaption(")
    source += home_view[home_view.index("namespace {\nstruct TextFit {"):home_view.index("const wchar_t* MainUiSlotTitle(")]
    source += function(commands, "void SkCmd_MainMenuBgRgb(")
    background = function(home_paint, '\t\telse if (g_mainUiPanel==1) {')
    background = background[background.index('{') + 1:background.rfind('}')]
    source += f'#include "{locate("skeeto_background.h").as_posix()}"\n'
    source += r'''
static int g_optBackgroundMp4Advance=SKEETO_BG_MP4_SEQUENTIAL;
static bool g_optBackgroundEngine=true,g_optBackgroundRandomStart=false;
static int g_backgroundFit=0;
static wchar_t backgroundName[]=L"test.mp4";
static unsigned backgroundVersion=1;
static const wchar_t* BackgroundFitNameW(int){return L"Cover";}
static void BackgroundPage(MainUiHitList* registerButtons,int sw,int sh,bool autoScale){
 if (registerButtons) registerButtons->Clear();
 float scale=(sw-48.f)/1040.f;float v=(sh-48.f)/600.f;if(v<scale)scale=v;
 const int bodyFontPx = std::clamp(int(14 * (autoScale ? scale : 1.f) + .5f), 12, 192);
 g_mainUiFontPx[2] = (bodyFontPx + 1) & ~1;
 auto U=[=](int n){return(int)(n*scale+.5f);};int ox=(sw-U(1040))/2,oy=(sh-U(600))/2,rx=ox+U(312),rw=U(728),hover=-1;
 COLORREF white=RGB(244,245,246),muted=RGB(145,155,167);
 auto text=[](int,int,int,COLORREF,const wchar_t*,int,unsigned=0){};
 auto button=[&](int x,int y,int w,int h,int id,const wchar_t*) {
     if (registerButtons) registerButtons->Add(x, y, x+w, y+h, id);
 };
 auto slider=[&](int y,int action,const wchar_t*){button(rx+U(250),y-U(4),U(358),U(30),action,nullptr);};
'''
    source += background + '\n}\n'
    source += r'''
static void FittedLabels() {
    static wchar_t first[64]=L"left", second[64]=L"unchanged";
    auto draw=[](const wchar_t* text, unsigned version=0) {
        MainUiText(g_mainUiFonts[2], 0, 0, 0, text, 300, version, nullptr);
        assert(!wcscmp(drawn,text));
    };
    draw(first);
    draw(second);
    const int warm=measurements;
    wcscpy_s(first,L"right");
    draw(first,1);
    draw(second);
    assert(measurements==warm+1);
    wcscpy_s(first,L"draft");
    MainUiInvalidateTextFits();
    draw(first,1);
    assert(measurements==warm+2);
    MainUiLayoutReset();
    draw(first,1);
    ++g_sktFontEpoch;
    draw(first,1);
    assert(measurements==warm+4);
    wcscpy_s(first,L"another draft");
    for(unsigned i=0;i<65535;++i) MainUiInvalidateTextFits();
    draw(first,1);
    assert(measurements==warm+5);
}

static void BackdropCommands() {
    auto paint = [] {
        const auto* caption = MainUiBackdropCaption();
        MainUiText(g_mainUiFonts[1], 0, 0, 0, caption, 304, g_mainUiBackdropRgb, nullptr);
        assert(!wcscmp(drawn, caption));
    };
    for (bool english : {false,true}) for (int theme : {0,kMainUiDefaultTheme}) {
        g_uiEnglish.store(english);
        MainUiApplyEditorAppearance(theme, false);
        paint();
        const int warm = measurements;
        const int errors = usage;
        cmdArgs = {"256","2","3"};
        SkCmd_MainMenuBgRgb(nullptr);
        paint();
        assert(!g_mainUiBackdropRgb && usage == errors + 1 && measurements == warm);
        cmdArgs = {"1","2","3"};
        SkCmd_MainMenuBgRgb(nullptr);
        paint();
        assert(g_mainUiBackdropRgb == RGB(1,2,3) && wcsstr(drawn,L"1 2 3"));
        assert(g_mainUiConfigDirty && g_mainUiConfigSaveAt == clockNow + 400);
        SkCmd_MainMenuBgRgb(nullptr);
        paint();
        assert(measurements == warm + 1); // Same color retains the fitted text.
        assert(MainUiAppearanceAction(587));
        paint();
        cmdArgs = {"reset"};
        SkCmd_MainMenuBgRgb(nullptr);
        paint();
        assert(!g_mainUiBackdropRgb && wcsstr(drawn,L"0 0 0"));
    }
    g_uiEnglish.store(false);
}

static void DefaultQuitBounds() {
    const int screens[][2]={{640,360},{640,480},{1024,768},{1280,720},{1920,1080},{2560,1080}};
    for (const auto& screen : screens) {
        g_mainUiSw = screen[0];
        g_mainUiSh = screen[1];
        s_homeHits.count = 0;
        paintedQuit = {};
        MainUiDrawLayout(&s_homeHits);
        MainUiDrawLayout(nullptr);
        const auto& q = paintedQuit;
        assert(q.action == 5 && q.x0 >= 0 && q.y0 >= 0 && q.x1 <= g_mainUiSw && q.y1 < g_mainUiSh);
        assert(MainUiHit(q.x0,q.y0) == 5 && MainUiHit(q.x1-1,q.y1-1) == 5);
        assert(MainUiHit(q.x0,q.y0-1) != 5 && MainUiHit(q.x1-1,q.y1) != 5);
        int above = 0, below = g_mainUiSh;
        for (int i = 0; i < s_homeHits.count; ++i) {
            const auto& b = s_homeHits.rows[i];
            if (b.action == 5 || b.x1 <= q.x0 || b.x0 >= q.x1) continue;
            assert(b.y1 < q.y0 || b.y0 > q.y1);
            if (b.y1 < q.y0) above = (std::max)(above,b.y1);
            else below = (std::min)(below,b.y0);
        }
        assert(above && above < q.y0 && below > q.y1);
    }
    g_mainUiSw = 1920;
    g_mainUiSh = 1080;
    drawCalls = s_homeHits.count = skmain::banners = 0;
}

static void ProfileDefaults() {
    MainUiConfigResetDefaults();
    MainUiLayoutReset(); // Rebuilt after launch language selection.
    static char fresh[kMainUiProfileBytes], actual[kMainUiProfileBytes], shared[kMainUiProfileBytes];
    MainUiConfigValues defaults{};
    defaults.difficulty = 1;
    assert(MainUiConfigWriteProfile(fresh, defaults));
    MainUiConfigStartupLoad();
    assert(!g_mainUiNotice && !invalidFiles && !g_mainUiConfigDirty);
    for (const char* invalid : {"", "broken profile"}) {
        startupFile = invalid;
        MainUiConfigStartupLoad();
        assert(g_mainUiNotice == 5 && !g_mainUiConfigDirty);
        assert(MainUiConfigCapture(actual) && !strcmp(fresh, actual));
        MainUiReportAction(MainUiOperation::Command, true);
    }
    startupFile = fresh;
    MainUiConfigStartupLoad();
    assert(!g_mainUiNotice && invalidFiles == 2 && !g_mainUiConfigDirty);
    assert(MainUiConfigCapture(actual) && !strcmp(fresh, actual));
    DefaultQuitBounds();
    assert(MainUiConfigApply(fresh, true));
    assert(MainUiConfigCapture(actual) && !strcmp(fresh, actual)); // A restart preserves every slot.
    DefaultQuitBounds();
    auto* quit = MainUiLayoutFind(5);
    assert(quit);
    quit->x = 16; quit->y = 542; quit->w = 132; quit->h = 34;
    assert(MainUiConfigCapture(shared) && MainUiConfigApply(shared, true));
    assert(MainUiConfigCapture(actual) && !strcmp(shared, actual));
    assert(MainUiConfigApply(fresh, true));
    MainUiConfigValues custom{1,5,70,6,3,1,1,1,1,int(RGB(25,98,124)),512,0,0,0,0,0,0,0,2,0};
    assert(MainUiConfigWriteProfile(shared, custom));
    g_mainUiPanel = 7; g_mainUiFlyout = 10; g_mainUiPressed = 536; g_mainUiFocus = 123;
    g_mainUiInputSeed = false;
    assert(MainUiConfigApply(shared, true) && !g_mainUiConfigDirty);
    assert(MainUiConfigCapture(actual) && !strcmp(shared, actual));
    assert(MainUiStartKeyCapture(1));
    const unsigned revision = g_mainUiAppliedLayout.revision;
    const DWORD deadline = g_mainUiConfigSaveAt;
    std::string duplicate = std::string(fresh) + "show_logo=1\n";
    assert(!MainUiImportHomeProfile(duplicate.c_str()));
    assert(!g_mainUiConfigDirty && g_mainUiConfigSaveAt == deadline && g_mainUiAppliedLayout.revision == revision);
    assert(g_mainUiPanel == 7 && g_mainUiFlyout == 10 && g_mainUiPressed == 536);
    assert(g_mainUiFocus == 123 && !g_mainUiInputSeed && g_mainUiShortcuts.capture == 1);
    assert(MainUiImportHomeProfile(fresh) && g_optMainMenuUi && !g_mainUiShortcuts.fixed);
    assert(g_mainUiPanel == 0 && g_mainUiFlyout == -1 && g_mainUiPressed == -1);
    assert(g_mainUiFocus == 208 && g_mainUiInputSeed && g_mainUiShortcuts.capture == -1);
    assert(g_mainUiAppliedLayout.revision == revision + 1);
    assert(!g_optMainUiRememberServers && !g_optMainUiServerQuery && !g_optMainUiBattleArchive);
    assert(g_mainUiConfigDirty && g_mainUiConfigSaveAt == clockNow + 400);
    clockNow += 399;
    MainUiConfigPersistPump();
    assert(!saves);
    busy = true;
    ++clockNow;
    MainUiConfigPersistPump();
    assert(saves == 1 && g_mainUiConfigDirty && g_mainUiConfigSaveAt == clockNow + 200);
    busy = false;
    clockNow += 200;
    MainUiConfigPersistPump();
    assert(saves == 2 && !g_mainUiConfigDirty);
    assert(MainUiConfigApply(fresh, true) && !g_optMainMenuUi && g_mainUiShortcuts.fixed);
    MainUiToggleServerHistory();
    MainUiToggleServerQuery();
    MainUiToggleBattleArchive();
    assert(g_optMainUiRememberServers && g_optMainUiServerQuery && g_optMainUiBattleArchive);
    assert(g_mainUiConfigDirty && g_mainUiConfigSaveAt == clockNow + 400);
    MainUiConfigRequestImmediateSave();
    assert(saves == 3 && !g_mainUiConfigDirty);
    assert(MainUiConfigApply(fresh, true));

    const int slotCount = g_mainUiAppliedLayout.count;
    assert(MainUiNextButtonLimit() == 512);
    MainUiToggleButtonLimit();
    assert(g_mainUiButtonLimit == 512 && g_mainUiConfigDirty);
    const DWORD due = g_mainUiConfigSaveAt;
    ++clockNow;
    g_mainUiAppliedLayout.count = 257;
    assert(!MainUiNextButtonLimit());
    MainUiToggleButtonLimit();
    assert(g_mainUiButtonLimit == 512 && g_mainUiConfigSaveAt == due);
    g_mainUiAppliedLayout.count = 256;
    assert(MainUiNextButtonLimit() == 256);
    MainUiToggleButtonLimit();
    assert(g_mainUiButtonLimit == 256 && g_mainUiConfigSaveAt == clockNow + 400);
    g_mainUiAppliedLayout.count = slotCount;
    ++clockNow;
    MainUiToggleBackdropFollow();
    assert(g_mainUiBackdropFollow && g_mainUiConfigSaveAt == clockNow + 400);
    MainUiToggleBackdropFollow();
    MainUiAdjustBackdropOpacity(80);
    ++clockNow;
    MainUiAdjustBackdropOpacity(80);
    assert(g_mainUiBackdrop == 80 && g_mainUiConfigSaveAt == clockNow + 399);
    MainUiAdjustBackdropOpacity(0);
    assert(MainUiConfigCapture(actual) && !strcmp(fresh, actual));
}

static void FixedShortcutSwitchDuringCapture() {
    // The numbered menu can take focus over an unfinished homepage rebind.
    // Resume with a held key, then press a new one. Neither may replace F6.
    const auto saved = bindings;
    const auto count = commands.size();
    assert(!g_mainUiShortcuts.fixed && g_mainUiShortcuts.homeKey == VK_F6);
    for (int switches : {1, 2, 3}) {
        assert(MainUiStartKeyCapture(1));
        for (int i = 0; i < switches; ++i) assert(MainUiSetupMenuKey(7));
        assert(MainUiSetupMenuKey(0) && g_menuPage == kMenuPageGameUi);
        assert(g_mainUiShortcuts.fixed == (switches % 2 != 0));
        assert(g_mainUiShortcuts.capture < 0);
        MainUiRefreshBindings();
        assert(g_mainUiShortcuts.homeKey == (g_mainUiShortcuts.fixed ? VK_F4 : VK_F6));
        assert(MainUiCaptureInput(true) == MainUiCaptureResult::Inactive);
        keyDown[VK_F8] = true;
        assert(MainUiCaptureInput(false) == MainUiCaptureResult::Inactive);
        keyDown[VK_F8] = false;
        g_menuPage = kMenuPageMainMenuUi;
        if (g_mainUiShortcuts.fixed) assert(MainUiSetupMenuKey(7));
        MainUiRefreshBindings();
        assert(g_mainUiShortcuts.homeKey == VK_F6 && commands.size() == count && bindings == saved);
    }
}

static void DisplayPreferences() {
    MainUiConfigResetDefaults();
    MainUiConfigRequestImmediateSave();
    static char actual[kMainUiProfileBytes];
    assert(MainUiConfigCapture(actual));
    const std::string defaults = actual;
    std::string expected = defaults;
    auto slot = MainUiLayoutBlank();
    slot.font = 1028;
    const struct { int action, element; const char* key; } options[] = {
        {530,935,"show_hints"}, {531,933,"show_version"}, {532,934,"show_game_name"},
        {580,0,"text_auto_scale"}, {581,932,"show_logo"}, {582,938,"show_accent_line"},
    };
    auto enabled = [&](int element) {
        return element ? MainUiElementVisible(element) : MainUiElementPixels(slot, .5f) == 14;
    };
    clockNow = 0xffffff00u;
    for (const auto& option : options) {
        ++clockNow;
        assert(enabled(option.element));
        assert(MainUiToggleDisplayOption(option.action) && !enabled(option.element));
        assert(g_mainUiConfigDirty && g_mainUiConfigSaveAt == clockNow + 400u);
        const std::string key = std::string(option.key) + "=";
        const auto offset = expected.find(key + "1\n");
        assert(offset != std::string::npos);
        expected[offset + key.size()] = '0';
        assert(MainUiConfigCapture(actual) && expected == actual);
    }
    assert(MainUiElementPixels(slot, .5f) == 28);
    const int completed = saves;
    clockNow += 399;
    assert(!MainUiToggleDisplayOption(533) && !MainUiToggleDisplayOption(583));
    std::string invalid = defaults + "show_logo=1\n";
    assert(!MainUiImportHomeProfile(invalid.data()) && MainUiConfigCapture(actual) && expected == actual);
    MainUiConfigPersistPump();
    assert(saves == completed);
    busy = true;
    ++clockNow;
    MainUiConfigPersistPump();
    assert(saves == completed + 1 && g_mainUiConfigDirty);
    busy = false;
    clockNow += 199;
    MainUiConfigPersistPump();
    assert(saves == completed + 1);
    ++clockNow;
    MainUiConfigPersistPump();
    assert(saves == completed + 2 && !g_mainUiConfigDirty);

    MainUiConfigResetDefaults();
    assert(MainUiConfigCapture(actual) && defaults == actual && !g_mainUiConfigDirty);
    assert(MainUiConfigApply(expected.data(), true) && !g_mainUiConfigDirty);
    for (const auto& option : options) assert(!enabled(option.element));
    const auto first = expected.find("show_hints=");
    expected.erase(first, expected.find("backdrop_follow=") - first);
    assert(MainUiImportHomeProfile(expected.data()) && g_mainUiConfigDirty);
    for (const auto& option : options) assert(enabled(option.element));
    assert(MainUiConfigCapture(actual) && defaults == actual);
}

int main(int argc,char**){
 ProfileDefaults();
 FittedLabels();
 BackdropCommands();
 MainUiCareerReport career{};career.stats.infectedKills={true,12345};strcpy_s(career.weaponNames[0],"AK-47");
 assert(MainUiServicesOpenReport(career)&&queuedOpen==4&&queuedCareer.stats.infectedKills.value==12345);
 career.stats.infectedKills.value=9;career.weaponNames[0][0]='x';assert(queuedCareer.stats.infectedKills.value==12345&&!strcmp(queuedCareer.weaponNames[0],"AK-47"));
 assert(MainUiServicesOpenLogFolder()&&queuedOpen==5);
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
 bindings["F3"]="my_existing_action";auto original=bindings;MainUiRefreshBindings();
 assert(g_mainUiShortcuts.nativeKey==VK_F3&&g_mainUiShortcuts.homeKey==VK_F4&&g_mainUiShortcuts.editorKey==VK_F5);
 assert(commands.empty()&&bindings==original);
 bindings["F6"]="skeeto_mainmenu_home";clockNow+=250;MainUiRefreshBindings();assert(g_mainUiShortcuts.homeKey==VK_F4);
 assert(!MainUiStartKeyCapture(0) && MainUiCaptureInput(false) == MainUiCaptureResult::Inactive);
 assert(!bindingReads);
 MainUiShortcutPresses({}, false);
 MainUiToggleFixedShortcuts();
 assert(!g_mainUiShortcuts.fixed && !MainUiShortcutPresses({true,false,false}, false).native && commands.empty());
 g_ready = false;
 assert(!MainUiRefreshBindings() && !bindingReads);
 g_ready = true;
 assert(MainUiRefreshBindings() && bindingReads == 3 && g_mainUiShortcuts.homeKey == VK_F6);
 assert(!MainUiShortcutPresses({false,true,false}, false).home);
 clockNow += 199;
 assert(!MainUiRefreshBindings() && bindingReads == 3);
 ++clockNow;
 assert(!MainUiRefreshBindings() && bindingReads == 6);
 assert(MainUiBindShortcut(1,0));clockNow+=250;MainUiRefreshBindings();assert(!g_mainUiShortcuts.homeKey&&bindings.count("F6")==0);
 assert(MainUiBindShortcut(1,VK_F7));clockNow+=250;MainUiRefreshBindings();assert(g_mainUiShortcuts.homeKey==VK_F7);
 // Capture ignores held keys and modifiers; Escape cancels without changing binds.
 keyDown[VK_F7]=true;
 assert(MainUiStartKeyCapture(1));
 auto preCapture=bindings;
 assert(MainUiCaptureInput(false) == MainUiCaptureResult::Listening);
 assert(g_mainUiShortcuts.capture==1&&bindings==preCapture);
 keyDown[VK_LSHIFT]=true;
 assert(MainUiCaptureInput(false) == MainUiCaptureResult::Listening);
 assert(g_mainUiShortcuts.capture==1);
 keyDown[VK_ESCAPE]=true;
 assert(MainUiCaptureInput(false) == MainUiCaptureResult::Cancelled);
 assert(g_mainUiShortcuts.capture==-1&&bindings==preCapture);
 keyDown[VK_ESCAPE]=keyDown[VK_LSHIFT]=keyDown[VK_F7]=false;
 assert(MainUiStartKeyCapture(1));
 keyDown[VK_F6]=true;
 assert(MainUiCaptureInput(false) == MainUiCaptureResult::Changed);
 assert(g_mainUiShortcuts.capture==-1&&bindings["F6"]=="skeeto_mainmenu_home"&&bindings.count("F7")==0);
 clockNow+=250;MainUiRefreshBindings();assert(g_mainUiShortcuts.homeKey==VK_F6);
 assert(MainUiStartKeyCapture(1));
 keyDown[VK_F7]=true;
 assert(MainUiCaptureInput(true) == MainUiCaptureResult::Listening);
 assert(MainUiCaptureInput(false) == MainUiCaptureResult::Listening);
 MainUiCancelKeyCapture();
 assert(MainUiCaptureInput(false) == MainUiCaptureResult::Inactive && bindings["F6"]=="skeeto_mainmenu_home");
 FixedShortcutSwitchDuringCapture();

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
  const unsigned previous=g_mainUiAppliedLayout.revision;
  g_mainUiConfigDirty=false;
  assert(MainUiAppearanceAction(587)&&g_mainUiConfigDirty);
  assert(g_mainUiBackdropRgb==(i==12 ? 0 : int(MainUiSlotColor(i))));
  assert(g_mainUiAppliedLayout.revision==previous);
 }
 g_mainUiBackdropRgb=originalRgb;
 assert(!MainUiAppearanceAction(588)&&!MainUiAppearanceAction(600));
 MainUiApplyEditorAppearance(0, false);MainUiToggleMotion();
 static char body[kMainUiProfileBytes]{};assert(MainUiConfigCapture(body));
 assert(strstr(body,"\ntheme=0\nmotion=0\n"));
 std::string legacy=body;
 legacy.erase(legacy.find("theme="),strlen("theme=0\nmotion=0\n"));
 assert(MainUiConfigApply(legacy.data(),true) && MainUiTheme()==kMainUiDefaultTheme && MainUiMotionEnabled());
 assert(MainUiImportHomeProfile(body) && MainUiTheme()==0 && !MainUiMotionEnabled());
 for(int theme=1;theme<kMainUiThemeCount;++theme){
  auto variant=legacy+"theme="+std::to_string(theme)+"\nmotion=1\n";
  assert(MainUiImportHomeProfile(variant.data())&&MainUiTheme()==theme&&MainUiMotionEnabled());
  static char persisted[kMainUiProfileBytes]{};
  assert(MainUiConfigCapture(persisted)&&MainUiImportHomeProfile(body)&&MainUiTheme()==0);
  assert(MainUiImportHomeProfile(persisted)&&MainUiTheme()==theme&&MainUiMotionEnabled());
 }
 assert(MainUiImportHomeProfile(body)&&MainUiTheme()==0&&!MainUiMotionEnabled());
 const auto beyond="theme="+std::to_string(kMainUiThemeCount)+"\nmotion=1\n";
 for(const char* bad:{beyond.c_str(),"theme=1\nmotion=2\n","theme=1\ntheme=2\n"}){
  auto corrupt=legacy+bad;
  assert(!MainUiImportHomeProfile(corrupt.data()) && MainUiTheme()==0 && !MainUiMotionEnabled());
 }
 g_mainUiBackdropRgb=0;g_mainUiBackdropFollow=false;assert(MainUiImportHomeProfile(body));
 assert(g_mainUiBackdropRgb==(int)RGB(30,60,90)&&g_mainUiBackdropFollow&&g_mainUiBackdrop==35);
 assert(MainUiBackdropColor(RGB(4,8,12))==RGB(1,2,3));g_mainUiBackdropFollow=false;assert(MainUiBackdropColor(RGB(1,2,3))==RGB(30,60,90));
 assert(MainUiConfigCapture(body));std::string invalid=body;auto pos=invalid.find("backdrop_rgb=");auto end=invalid.find('\n',pos);invalid.replace(pos,end-pos,"backdrop_rgb=16777216");
 static char decorProfile[kMainUiProfileBytes];
 assert(!g_mainUiAppliedLayout.hideDecor);
 MainUiLayoutToggleDecor();
 assert(MainUiConfigCapture(decorProfile));
 MainUiLayoutToggleDecor();
 assert(MainUiImportHomeProfile(decorProfile)&&g_mainUiAppliedLayout.hideDecor);
 g_mainUiAppliedLayout.hideDecor=false;
 static char beforeFailure[kMainUiProfileBytes], afterFailure[kMainUiProfileBytes];
 assert(MainUiConfigCapture(beforeFailure));
 int count=g_mainUiAppliedLayout.count;assert(!MainUiImportHomeProfile(invalid.data()));assert(g_mainUiAppliedLayout.count==count&&g_mainUiBackdropRgb==(int)RGB(30,60,90));
 assert(MainUiConfigCapture(afterFailure)&&!strcmp(beforeFailure,afterFailure));
 // Importing someone's scheme must never import their keyboard bindings.
 int key=g_mainUiShortcuts.homeKey;auto before=bindings;MainUiApplyShortcutProfile(true, false);assert(MainUiImportHomeProfile(body));assert(g_mainUiShortcuts.homeKey==key&&bindings==before&&!g_mainUiShortcuts.fixed);
 // Local opt-out persists across startup; an older development file missing the key uses fixed defaults.
 MainUiApplyShortcutProfile(true, false);assert(MainUiConfigCapture(body));MainUiApplyShortcutProfile(true, true);assert(MainUiConfigApply(body,true));assert(!g_mainUiShortcuts.fixed);
 std::string missing=body;pos=missing.find("fixed_shortcuts=");end=missing.find('\n',pos);missing.erase(pos,end-pos+1);assert(MainUiConfigApply(missing.data(),true));assert(g_mainUiShortcuts.fixed);
 // Use the production draw/registration function: transparent flyouts suppress every root item.
 MainUiApplyEditorAppearance(3, false);
 g_mainUiFlyout=-1;MainUiDrawLayout(nullptr);MainUiDrawLayout(&s_homeHits);assert(drawCalls>0&&s_homeHits.count>0);
 assert(skmain::banners==1);
 auto* tool=MainUiLayoutFind(208);assert(tool);const int toolY=tool->y;
 tool->y=96;MainUiDrawLayout(nullptr);tool->y=toolY;assert(skmain::banners==1);
 auto* welcome=MainUiLayoutFind(700);assert(welcome);++welcome->x;
 MainUiDrawLayout(nullptr);--welcome->x;assert(skmain::banners==1);
 g_mainUiAppliedLayout.hideDecor=true;MainUiDrawLayout(nullptr);
 g_mainUiAppliedLayout.hideDecor=false;assert(skmain::banners==1);
 // A compact profile leaves a header band above two columns. An occupied band must not be painted.
 MainUiLayoutSlot compact[]={*welcome,MainUiLayoutBlank(),MainUiLayoutBlank()};
 compact[0].x=0;compact[0].y=16;compact[1].y=compact[2].y=120;compact[2].x=264;
 memcpy(g_mainUiAppliedLayout.slots,compact,sizeof(compact));g_mainUiAppliedLayout.count=3;
 MainUiDrawLayout(nullptr);MainUiDrawLayout(&s_homeHits);assert(skmain::banners==2);
 g_mainUiAppliedLayout.slots[2].y=12;MainUiDrawLayout(nullptr);assert(skmain::banners==2);
 MainUiLayoutReset();
 drawCalls=s_homeHits.count=0;g_mainUiFlyout=12;g_mainUiBackdrop=0;MainUiDrawLayout(nullptr);MainUiDrawLayout(&s_homeHits);assert(!drawCalls&&!s_homeHits.count);
 g_mainUiBackdrop=100;MainUiDrawLayout(nullptr);MainUiDrawLayout(&s_homeHits);assert(!drawCalls&&!s_homeHits.count);
 g_mainUiFlyout=-1;MainUiDrawLayout(nullptr);MainUiDrawLayout(&s_homeHits);assert(drawCalls>0&&s_homeHits.count>0);
 DisplayPreferences();
 puts("PASS: display controls and retry timing, fixed keys without bind mutation, opt-out/custom bind/unbind, action grouping, appearance roundtrip and invalid-color rollback, imported scheme key isolation, local opt-out persistence, transparent submenu draw/hit suppression and restore.");
 if(argc>1)return 0;
 // Actual background-page branch: one pause/progress row and disjoint hitboxes.
 const int screens[][2]={{640,480},{1024,768},{1920,1080},{2560,1080}};
 for (const auto& screen : screens) for (bool autoScale : {false,true}) {
    BackgroundPage(&s_homeHits,screen[0],screen[1],autoScale);
    bool pause=false,progress=false;
    for (int i=0; i<s_homeHits.count; ++i) {
        const auto& a = s_homeHits.rows[i];
        assert(a.x0<a.x1 && a.y0<a.y1 && a.x0>=0 && a.y0>=0 && a.x1<=screen[0] && a.y1<=screen[1]);
        if (a.action==928) {assert(!pause);pause=true;}
        if (a.action==929) {assert(!progress);progress=true;}
        for (int j=i+1; j<s_homeHits.count; ++j) {
            const auto& b = s_homeHits.rows[j];
            if (!(a.x1<=b.x0 || b.x1<=a.x0 || a.y1<=b.y0 || b.y1<=a.y0)) {
                fprintf(stderr,"Overlapping background hitboxes at %d x %d: %d and %d\n",screen[0],screen[1],a.action,b.action);
                return 1;
            }
        }
    }
    assert(pause && progress);
    const auto registered = s_homeHits;
    BackgroundPage(nullptr,screen[0],screen[1],autoScale);
    assert(s_homeHits.count==registered.count);
    assert(!memcmp(s_homeHits.rows,registered.rows,sizeof(MainUiButton)*registered.count));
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
