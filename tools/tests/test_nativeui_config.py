"""Exercise native-UI settings without loading game interfaces."""
import _fixture_paths
from pathlib import Path
import os
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
from skeeto_core_paths import CORE, locate
from test_support.harness import CPP17, block, compile_cpp, write_cpp

HEADER = locate("skeeto_nativeui_config.h")


def main():
    assert HEADER.is_file(), "native UI configuration is missing"
    page = locate("skeeto_nativeui_menu.cpp")
    menu = page.read_text(encoding="utf-8-sig")
    rows = re.findall(r"sknativeui::(\w+),\s*(\d+)\}", menu)
    assert rows, "native UI menu registry missing"
    order = []
    coverage = ""
    for target in (0, 1):
        visible = [(field, int(mask)) for field, mask in rows if int(mask) & (1 << target)]
        order.append(", ".join(f"sknativeui::{field}" for field, _ in visible))
        assert visible[0][0] == "Enabled", "master toggle must be first"
        if target == 0:
            assert visible[1][0] == "SayTime", "chat duration must be visible on the first page"
        assert visible[-1][0] == "Count", "reset action must be last"
        assert len({field for field, _ in visible}) == len(visible), "duplicate menu field"
        assert [field for field, _ in visible].count("AlphaStep") == 1, "one opacity step per target"
        assert [field for field, _ in visible].index("AlphaStep") < [field for field, _ in visible].index("BgAlpha")
        coverage += "{ int seen[Count]{};\n"
        for field, _ in visible:
            if field != "Count":
                coverage += f"assert(Applies({field},{target}));\n"
                coverage += f"++seen[{field}];\n"
        if target == 0:
            assert any(field == "X" for field, _ in visible), "chat position editor entry missing"
            assert not any(field == "Y" for field, _ in visible), "Y belongs to the arrow-key editor"
            coverage += "++seen[Y]; // Y is edited with X on the position subpage.\n"
        coverage += f"for(int f=0;f<Count;++f)assert(seen[f] == (Applies((Field)f,{target})?1:0));\n}}\n"
        coverage += f"assert({len(visible)} <= 27);\n"
    source = r'''
#include "menu/pages/skeeto_nativeui_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "nativeui/skeeto_nativeui_runtime.h"
#include "nativeui/skeeto_nativeui_settings.h"
#include "nativeui/skeeto_nativeui_commands.h"
#include "settings/skeeto_settings_registry.h"
#include "test_support/settings_capture.h"
#include <cassert>
#include <initializer_list>
#include <string>
#include <vector>

std::atomic<NativeUiReport> g_nativeUiReport[2]{};
int g_menuPage=0,g_menuSub=2;
void MenuNavigate(int page, int sub, int, int) { g_menuPage=page;g_menuSub=sub; }
static int choice;
int MenuChoiceDigit() { return choice; }
bool MenuSelectChoice(int digit) { choice=digit;return true; }
static unsigned saves;
void RequestDeferredSettingsSave(std::uint32_t) { ++saves; }
static std::initializer_list<const char*> words;
int CmdArgC(const int*) { return (int)words.size(); }
const char* CmdArg(const int*,int i) { return i >= 0 && i < (int)words.size() ? words.begin()[i] : ""; }
void ConEcho(const char*) {}
static void Command(int target,std::initializer_list<const char*> args) {
    words=args;
    if(target) SkCmd_ConsoleUi(nullptr);
    else SkCmd_ChatUi(nullptr);
}
// Use the table order parsed independently in Python. Exercise real route entry
// points so a mismatch between numbered rows and actions fails the fixture.
static int RowFor(int target, sknativeui::Field field) {
    static const sknativeui::Field chat[]{CHAT_FIELDS};
    static const sknativeui::Field console[]{CONSOLE_FIELDS};
    const auto* rows = target ? console : chat;
    int count = target ? (int)_countof(console) : (int)_countof(chat);
    for (int i = 0; i < count; ++i)
        if (rows[i] == field) return i;
    assert(false);
    return -1;
}
static int Step(int target, sknativeui::Field field, int delta, bool clicked) {
    const int index = RowFor(target, field), digit = MenuRowDigit(index);
    MenuNavigate(target ? kMenuPageConsoleUi : kMenuPageChatUi, index / kMenuItemsPerPage);
    if (clicked) assert(NativeUiPagesMenuKey(digit));
    else {
        choice = digit;
        NativeUiMenuAdjust(delta);
    }
    return digit;
}

static std::vector<std::wstring> lines;
static int screenW = 1920, screenH = 1080;
static unsigned colors = 0, outlines = 0;
static sknativeui::Rect preview{};
bool SurfGetScreenSize(int* w, int* h) { *w=screenW; *h=screenH; return screenW>0; }
void SurfColor(int r, int g, int b, int a) {
    assert(r==153 && g==204 && b==255 && a==220);
    ++colors;
}
void SurfOutline(int x, int y, int x1, int y1) {
    preview={x,y,x1-x,y1-y};
    ++outlines;
}
void MenuPagePaint::Line(int, MenuRowStyle, const wchar_t* text, COLORREF) const { lines.emplace_back(text); }
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() { hasFooter=true; }
void MenuPagePaint::PageNav(int pages) { footerPages=pages; }

static void TestMenu() {
    MenuChrome chrome{};
    const auto before = saves;
    for(bool english : {false,true}) {
        g_uiEnglish=english;
        MenuPagePaint ui{chrome,false};
        lines.clear(); MenuNavigate(kMenuPageGameUi);
        GameUiHubMenuPaint(ui);
        assert(lines.size()==5 && ui.hasFooter && GameUiHubMenuPageCount()==1);
        assert(GameUiHubMenuKey(3) && g_menuPage==kMenuPageChatUi);
        for(int page : {kMenuPageChatUi, kMenuPageConsoleUi}) {
            assert(NativeUiMenuPageCount(page)==3);
            const int target = page==kMenuPageConsoleUi;
            for (int sub=0; sub<3; ++sub) {
                MenuNavigate(page,sub); lines.clear(); ui.hasFooter=false; ui.footerPages=0;
                NativeUiPagesMenuPaint(ui);
                int count = RowFor(target, sknativeui::Count)+1 - sub*kMenuItemsPerPage;
                if(count>kMenuItemsPerPage)count=kMenuItemsPerPage;
                assert(ui.hasFooter && ui.footerPages==3 && (int)lines.size()==count+4);
                for(int i=1;i<=count;++i)
                    assert(lines[i].find(L"["+std::to_wstring(i)+L"] ")==0);
            }
        }
    }
    g_uiEnglish=false;
    assert(before==saves);
    MenuNavigate(kMenuPageChatUiPosition);
    assert(ChatUiPositionMenuPageCount()==1);
    NativeUiMenuNudge(1,1,true);
    const auto c=NativeUiConfig(0);
    const auto def=sknativeui::Defaults(0);
    assert(c.v[sknativeui::Geometry] && c.v[sknativeui::X]==def.v[sknativeui::X]+4 && saves==before+1);
    MenuPagePaint ui{chrome,false};
    NativeUiPagesMenuPaint(ui);
    const auto bounds=sknativeui::Bounds(c,screenW,screenH);
    assert(colors==1 && outlines==1 && preview.x==bounds.x && preview.y==bounds.y && preview.w==bounds.w && preview.h==bounds.h);
    screenW=0;
    NativeUiPagesMenuPaint(ui);
    assert(colors==1 && outlines==1 && saves==before+1);
    assert(NativeUiPagesMenuKey(1) && saves==before+2);
    const auto reset=NativeUiConfig(0);
    assert(reset.v[sknativeui::X]==def.v[sknativeui::X] && reset.v[sknativeui::Y]==def.v[sknativeui::Y]);
    assert(reset.v[sknativeui::Geometry]);
    SkeetoSettingsResetAll();
}

#ifdef _MSC_VER
void TestNativeUiPaint();
#endif
int main() {
    using namespace sknativeui;
    TestMenu();
    const Field alphaFields[]={BgAlpha,InputBgAlpha};
    for(int target=0;target<2;++target){
        for(Field alpha:alphaFields){
            NativeUiApplyEdit(target,Defaults(target));
            const int before=NativeUiConfig(target).v[alpha];
            Step(target,alpha,1,false);
            assert(NativeUiConfig(target).v[alpha]==before+5);
            Step(target,alpha,-1,false);
            assert(NativeUiConfig(target).v[alpha]==before);
        }
    }
    SkeetoSettingsResetAll();
    assert(NativeUiConfig(0).v[AlphaStep]==5 && NativeUiConfig(1).v[AlphaStep]==5);
    Config custom=NativeUiConfig(0);custom.v[AlphaStep]=10;NativeUiApplyEdit(0,custom);
    assert(NativeUiConfig(1).v[AlphaStep]==5);
    for(int target=0;target<2;++target){
        const int step=target?5:10;
        for(Field alpha:alphaFields){
            const int before=NativeUiConfig(target).v[alpha];
            Step(target,alpha,1,true);assert(NativeUiConfig(target).v[alpha]==before);
            Step(target,alpha,1,false);assert(NativeUiConfig(target).v[alpha]==before+step);
            Step(target,alpha,-1,false);assert(NativeUiConfig(target).v[alpha]==before);
            auto bounded=NativeUiConfig(target);bounded.v[alpha]=99;NativeUiApplyEdit(target,bounded);
            Step(target,alpha,1,false);assert(NativeUiConfig(target).v[alpha]==100);
            bounded.v[alpha]=1;NativeUiApplyEdit(target,bounded);
            Step(target,alpha,-1,false);assert(NativeUiConfig(target).v[alpha]==0);
        }
        const int font=NativeUiConfig(target).v[FontSize];
        Step(target,FontSize,1,false);assert(NativeUiConfig(target).v[FontSize]==font+1);
        Step(target,AlphaStep,1,false);assert(NativeUiConfig(target).v[AlphaStep]==step+1);
        Step(target,Count,1,true);
        assert(NativeUiConfig(target).v[AlphaStep]==5 && NativeUiConfig(target).v[BgAlpha]==70);
    }
    const Field choices[] = {FontFace, Text};
    for (Field option : choices) {
        const int before=NativeUiConfig(0).v[option];
        choice=0;
        const auto prior=saves;
        const int digit=Step(0,option,1,true);
        assert(choice==digit && NativeUiConfig(0).v[option]==before && saves==prior);
        Step(0,option,-1,false);
        assert(saves==prior+1);
        assert(NativeUiConfig(0).v[option]!=before);
    }
    SkeetoSettingsResetAll();
    const auto beforeEdit=NativeUiConfig(0);
    const auto beforeNavigation=saves;
    const int row=RowFor(0,X);
    MenuNavigate(kMenuPageChatUi,row/kMenuItemsPerPage);
    assert(NativeUiPagesMenuKey(row%kMenuItemsPerPage+1));
    assert(g_menuPage==kMenuPageChatUiPosition && g_menuSub==0);
    assert(NativeUiPagesMenuKey(0));
    assert(g_menuPage==kMenuPageChatUi && g_menuSub==row/kMenuItemsPerPage);
    Step(0,X,1,false);
    assert(NativeUiConfig(0).v[X]==beforeEdit.v[X] && saves==beforeNavigation);
    Command(0,{"chat","color","text","0","128","255"});
    assert(NativeUiConfig(0).v[Text]==0x0080ff && saves==beforeNavigation+1);
    Command(1,{"console","set","alpha_step","10"});
    assert(NativeUiConfig(1).v[AlphaStep]==10 && saves==beforeNavigation+2);
    const auto beforeInvalid=g_nativeUiRevision[1].load();
    for(auto invalid:{"","0","-1","101","12x"," 3 ","987654321012345"})
        Command(1,{"console","set","alpha_step",invalid});
    Command(1,{"console","color","text","255","10","256"});
    Command(1,{"console","color","text","0","10"});
    assert(NativeUiConfig(1).v[AlphaStep]==10 && saves==beforeNavigation+2);
    assert(g_nativeUiRevision[1].load()==beforeInvalid);
    auto revision0=g_nativeUiRevision[0].load(),revision1=g_nativeUiRevision[1].load();
    Config onlyConsole=NativeUiConfig(1);onlyConsole.v[Enabled]=1;NativeUiApplyEdit(1,onlyConsole);
    assert(g_nativeUiRevision[0].load()==revision0 && g_nativeUiRevision[1].load()==revision1+1);
    assert(g_nativeUiWanted.load()==2 && !NativeUiConfig(0).v[Enabled]);
    SkeetoSettingsResetAll();assert(g_nativeUiWanted.load()==0);
    Config chat = Defaults(0), console = Defaults(1);
    assert(ReadLine(chat,0,"chat_ui_alpha_step=8") && chat.v[AlphaStep]==8);
    assert(ReadLine(console,1,"console_ui_alpha_step=12") && console.v[AlphaStep]==12 && chat.v[AlphaStep]==8);
    assert(!ReadLine(console,1,"chat_ui_alpha_step=20"));
    assert(ReadLine(chat,0,"chat_ui_alpha_step=0") && chat.v[AlphaStep]==1);
    assert(ReadLine(chat,0,"chat_ui_alpha_step=999") && chat.v[AlphaStep]==100);
    assert(!ReadLine(chat,0,"chat_ui_alpha_step=5oops") && chat.v[AlphaStep]==100);
    assert(ReadLine(chat,0,"chat_ui_alpha_step=8"));
    assert(chat.v[Enabled] == 0 && console.v[Enabled] == 0);
    assert(chat.v[FontOverride] == 0 && console.v[FontOverride] == 1);
    assert(ReadLine(chat, 0, "chat_ui_say_time=0"));
    assert(chat.v[SayTime] == 0 && kFields[SayTime].lo == 0);
    assert(ReadLine(chat, 0, "chat_ui_say_time=-1"));
    assert(chat.v[SayTime] == 0);
    assert(ReadLine(chat, 0, "chat_ui_font_size=32\n"));
    assert(chat.v[FontSize] == 32);
    assert(!ReadLine(console, 1, "chat_ui_font_size=12"));
    assert(!ReadLine(console, 1, "console_ui_survivor_rgb=1"));
    assert(!ReadLine(chat, 0, "chat_ui_developer_rgb=1"));
    const Field geometryFields[]={Geometry,X,Y,Width,Height};
    for (Field f : geometryFields) assert(!Applies(f,1));
    assert(!ReadLine(console,1,"console_ui_x=20"));
    assert(!ReadLine(console,1,"console_ui_geometry=1"));
    Config moved=Defaults(0);
    assert(Nudge(moved,1,-1,false) && moved.v[X]==3 && moved.v[Y]==59 && moved.v[Geometry]);
    assert(Nudge(moved,1,1,true) && moved.v[X]==7 && moved.v[Y]==63);
    moved.v[X]=99;moved.v[Y]=99;
    assert(Nudge(moved,-1,-1,false));
    assert(moved.v[X]==100-moved.v[Width]-1 && moved.v[Y]==100-moved.v[Height]-1);
    moved.v[X]=0;moved.v[Y]=0;assert(!Nudge(moved,-1,-1,false));
    assert(!ReadLine(chat, 0, "chat_ui_font_size=12oops"));
    assert(chat.v[FontSize] == 32);
    assert(ReadLine(chat, 0, "chat_ui_bg_alpha=0"));
    assert(chat.v[BgAlpha] == 0);
    assert(ReadLine(chat, 0, "chat_ui_bg_alpha=999999"));
    assert(chat.v[BgAlpha] == 100);
    assert(!ReadLine(chat, 0, "chat_ui_enabled=99999999999999999999999"));
    FILE* f = tmpfile(); assert(f);
    SkeetoSettingsSnapshot snapshot;
    Save(snapshot, chat, 0); assert(WriteSnapshotForFixture(f, snapshot)); rewind(f);
    Config restored = Defaults(0); char line[128];
    while (fgets(line, sizeof(line), f)) assert(ReadLine(restored, 0, line));
    fclose(f);
    for (int i=0;i<Count;++i) assert(chat.v[i] == restored.v[i]);
    NativeUiApplyEdit(0,chat);NativeUiApplyEdit(1,console);
    f=tmpfile();assert(f);snapshot.Reset();assert(SkeetoSettingsSaveAll(snapshot));assert(WriteSnapshotForFixture(f, snapshot));rewind(f);SkeetoSettingsResetAll();
    const auto beforeLoad=saves;
    while(fgets(line,sizeof(line),f))SkeetoSettingsLoadLine(line);
    assert(beforeLoad==saves);
    static SkeetoSettingsSnapshot roundTrip;
    assert(SkeetoSettingsSaveAll(roundTrip));
    assert(roundTrip.Size()==snapshot.Size() && !memcmp(roundTrip.Data(),snapshot.Data(),snapshot.Size()));
    fclose(f);
    assert(NativeUiConfig(0).v[AlphaStep]==8 && NativeUiConfig(1).v[AlphaStep]==12);
    chat.v[X]=99; chat.v[Y]=100; chat.v[Width]=100; chat.v[Height]=100;
    Rect r = Bounds(chat, 1920, 1080);
    assert(r.x>=0 && r.y>=0 && r.x+r.w<=1920 && r.y+r.h<=1080);
    chat.v[X]=0; chat.v[Y]=0; r=Bounds(chat,1280,720);
    assert(r.x==0 && r.y==0 && r.w==1280 && r.h==720);
    assert(Pack(0x112233, 100) == 0xff332211u);
    assert(Pack(0x112233, 0) == 0x00332211u);
#ifdef _MSC_VER
    TestNativeUiPaint();
#endif
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-nativeui-") as directory:
        cpp = Path(directory) / "config.cpp"
        exe = Path(directory) / "config.exe"
        source = source.replace("    using namespace sknativeui;", "    using namespace sknativeui;\n" + coverage)
        source = source.replace("CHAT_FIELDS", order[0]).replace("CONSOLE_FIELDS", order[1])
        cpp.write_text(source, encoding="utf-8")
        registry = locate("skeeto_settings_registry.cpp")
        state = locate("skeeto_nativeui_state.cpp")
        commands = locate("skeeto_nativeui_commands.cpp")
        fields = locate("skeeto_settings_fields.cpp")
        labels = locate("skeeto_ui_text.cpp")
        if os.name == "nt":
            runtime = locate("skeeto_nativeui_runtime.cpp").read_text(encoding="utf-8-sig")
            types = runtime[runtime.index("enum Role {"):runtime.index("static const char* kFaces")]
            write_cpp(cpp.parent / "nativeui_targets.inc", types)
            write_cpp(cpp.parent / "nativeui_tick.inc", block(runtime, r"^static void TickTarget\("))
            write_cpp(cpp.parent / "nativeui_pump.inc", block(runtime, r"^void NativeUiPaintPump\("))
            paint = Path(__file__).with_name("test_nativeui_paint.cpp")
            compile_cpp([cpp, state, commands, registry, fields, paint, page, labels], exe,
                        flags=CPP17, includes=[CORE, cpp.parent])
        else:
            compiler = shutil.which("g++") or shutil.which("clang++")
            assert compiler, "C++ compiler required"
            subprocess.run([compiler, "-std=c++17", "-I", str(CORE), str(cpp),
                            str(state), str(commands), str(registry), str(fields), str(page), str(labels), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
    print("native UI config: defaults, isolation, validation, round trip, bounds and alpha passed")


if __name__ == "__main__":
    main()
