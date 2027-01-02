"""Exercise the independently linked homepage editor with its live-layout adapter."""
import _fixture_paths
from test_support.mainui_notices import notice_state
from pathlib import Path
from test_support.harness import CORE, CPP17, block, compile_cpp, write_cpp, check_fixture
import tempfile

from test_support.harness import ROOT

CORE = ROOT / "src/skeeto/core"

HOST = r"""
#include <atomic>
#include "ui_main/skeeto_mainui_editor.h"
#include "ui_main/skeeto_mainui_dispatch.h"
#include "ui_main/skeeto_mainui_editor_host.h"
#include "ui_main/skeeto_mainui_preferences.h"
#include "ui_main/skeeto_mainui_skin.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.cpp"
#include "ui_main/skeeto_mainui_layout.h"
#include "ui_main/skeeto_mainui_home_paint.h"
#include "ui_main/skeeto_mainui_services.h"
#include "platform/skeeto_inline_edit.h"

#include <cassert>
#include <initializer_list>

int g_mainUiButtonLimit = 256, g_mainUiBackdrop = 40;
static int g_mainUiSw = 1024, g_mainUiSh = 768, g_mainUiFocus = 0;
static int g_mainUiPanel = 0, g_mainUiFlyout = -1, g_mainUiPressed = -1;
static bool g_mainUiInputSeed = false;
static unsigned fitInvalidations = 0;
void MainUiInvalidateTextFits() { ++fitInvalidations; }
static unsigned long g_mainUiFonts[4]{};
static int g_mainUiFontPx[4]{};
static std::atomic_bool g_mainUiInputReady{false}, g_mainUiUnderlay{false};
#include "ui_main/skeeto_mainui_hits.h"
static MainUiHitList s_homeHits;
static int saves = 0;

static int s_mainUiTheme=3, previewTheme=-1, banners=0, plates=0;
const wchar_t* MainUiThemeLabel(int index){assert(index>=0&&index<kMainUiThemeCount);return L"Theme";}
namespace skmain {
bool BeginPreview(int index,float scale){assert(scale>0);previewTheme=index;return index!=0;}
COLORREF Accent(){return RGB(105,222,235);}
void Banner(Box b){assert(b.w>0&&b.h>0);++banners;}
bool Masthead(Box,int){return true;}
void Panel(Box){}
Label Button(const MainUiLayoutSlot&,Box b,COLORREF ink,bool,bool,bool,bool,bool) {
    ++plates; return {b.x,b.w,ink};
}
}
void MainUiSettingsChanged() { assert(!MainUiEditorActive()); ++saves; }
static int mouseX=-1,mouseY=-1,key=-1;
short EditorTestKey(int vk){return key==vk?short(0x8000):0;}
bool MainUiMouse(int* x,int* y){*x=mouseX;*y=mouseY;return mouseX>=0;}
bool MainUiActionAllowed(int action,bool){return MainUiEditorActive()&&MainUiEditorHitAllowed(action);}
void MainUiSound(bool) {}
COLORREF MainUiAccentColor() { return RGB(105, 222, 235); }
COLORREF MainUiSlotColor(int) { return RGB(255, 255, 255); }
const wchar_t* MainUiSlotTitle(const MainUiLayoutSlot& slot) { return slot.text; }
unsigned long MainUiElementFont(int) { return 0; }
int MainUiElementPixels(const MainUiLayoutSlot&, float) { return 0; }
void MainUiText(unsigned long, int, int, COLORREF, const wchar_t*, int, unsigned, int*) {}
int SurfUiFontEpoch() { return 1; }
unsigned long HudAcquireLayoutFont(int, SurfOwnedHudFont&, int) { return 0; }
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) {}
void SurfLine(int, int, int, int) {}
bool MainUiExternalValid(int, const char*) { return true; }
namespace skedit {
unsigned current=0, sequence=0;
int capacity=0, paints=0, suspends=0;
wchar_t input[384]{};
Result result=Result::Editing;
unsigned Begin(const wchar_t* seed, int limit) {
    if (current) return 0;
    capacity=limit;
    wcscpy_s(input,seed);
    result=Result::Editing;
    return current=++sequence;
}
void Suspend(unsigned ticket) { assert(current && ticket==current); ++suspends; }
void End(unsigned ticket) { assert(current && ticket==current); current=0; }
bool Paste(unsigned ticket) {
    assert(current && ticket==current);
    wcscpy_s(input,L"联机开黑");
    return true;
}
Result Read(unsigned ticket,wchar_t* out,int cap,bool focused) {
    assert(focused);
    assert(current && ticket==current && cap>capacity);
    wcscpy_s(out,cap,input);
    auto next=result;
    result=Result::Editing;
    return next;
}
void Paint(unsigned ticket,int x,int y,int w,int h,unsigned long font,int tall,COLORREF,COLORREF,const wchar_t*) {
    assert(current && ticket==current && font==g_mainUiFonts[2] && tall==g_mainUiFontPx[2]);
    assert(x>=0 && y>=0 && w>0 && h>=tall && x+w<=g_mainUiSw && y+h<=g_mainUiSh);
    ++paints;
}
}
"""

CASES = r"""
int main() {
    MainUiLayoutReset();
    const int savedCount = g_mainUiAppliedLayout.count;
    const int savedWidth = g_mainUiAppliedLayout.slots[0].w;
    assert(savedCount > 0);

    MainUiEditorBegin();
    assert(!MainUiEditorActive() && saves == 0);
    g_mainUiInputReady = true;
    MainUiEditorBegin();
    assert(MainUiEditorActive() && g_mainUiFocus == kMainUiEditorHitBase && fitInvalidations == 1);
    MainUiDrawEditor(&s_homeHits);
    assert(s_homeHits.count > 0 && MainUiEditorHitAllowed(kMainUiEditorHitBase));
    assert(!MainUiEditorHitAllowed(kMainUiEditorHitBase + savedCount));

    // All theme tabs are usable on an empty canvas too. Registration
    // cannot bake textures. Only the preview sees a draft until Apply is pressed.
    for(int width:{640,1024,1920,3440}) {
        g_mainUiSw=width;g_mainUiSh=width==640?480:width==1024?768:1080;
        MainUiDrawEditor(&s_homeHits);
        int tabs=0,right=0;
        for(int i=0;i<s_homeHits.count;++i){
            auto& hit=s_homeHits.rows[i];
            if(hit.action<kMainUiFirstThemeAction||hit.action>=kMainUiFirstThemeAction+kMainUiThemeCount)continue;
            assert(hit.action==kMainUiFirstThemeAction+tabs&&MainUiEditorHitAllowed(hit.action));
            assert(hit.x0>=right&&hit.x1<=g_mainUiSw&&hit.x1>hit.x0&&hit.y0>=0&&hit.y1>hit.y0);
            right=hit.x1;++tabs;
        }
        assert(tabs==kMainUiThemeCount&&previewTheme==-1);
    }
    // Drive the registered rectangles through Poll, including the press and
    // release edges. Calling EditorAction directly missed the old ID cutoff.
    auto frame=[](int tab,int pressed) {
        MainUiDrawEditor(&s_homeHits);
        mouseX=mouseY=-1;
        if(tab>=0) {
            for(int i=0;i<s_homeHits.count;++i) {
                const auto& hit=s_homeHits.rows[i];
                if(hit.action!=kMainUiFirstThemeAction+tab)continue;
                mouseX=(hit.x0+hit.x1)/2;mouseY=(hit.y0+hit.y1)/2;
                break;
            }
            assert(mouseX>=0&&MainUiHit(mouseX,mouseY)==kMainUiFirstThemeAction+tab);
        }
        key=pressed;
        MainUiEditorPoll();
        banners=plates=0;
        MainUiDrawEditor(nullptr);
    };
    frame(-1,-1); // Seed the editor's first input sample.
    frame(0,VK_LBUTTON);frame(1,-1);
    assert(previewTheme==3); // Releasing on another tab cancels the click.
    for(int i=0;i<kMainUiThemeCount;++i){
        frame(i,VK_LBUTTON);frame(i,-1);
        assert(g_mainUiFocus==kMainUiFirstThemeAction+i);
        assert(previewTheme==i&&MainUiTheme()==3&&saves==0);
        assert(i ? banners==1&&plates>4 : !banners&&!plates);
    }
    frame(1,VK_LBUTTON);frame(1,-1);
    frame(-1,VK_TAB);frame(-1,-1);
    assert(g_mainUiFocus==kMainUiFirstThemeAction+2&&previewTheme==1);
    frame(-1,VK_RETURN);frame(-1,-1);
    assert(previewTheme==2&&MainUiTheme()==3&&saves==0);
    MainUiEditorAction(703);
    assert(MainUiEditorActive() && MainUiEditorHitAllowed(892) && !MainUiEditorHitAllowed(700));
    assert(!MainUiEditorHitAllowed(kMainUiFirstThemeAction));
    MainUiEditorAction(kMainUiFirstThemeAction);
    MainUiEditorBack();
    MainUiDrawEditor(nullptr);assert(previewTheme==2);
    assert(MainUiEditorActive() && MainUiEditorHitAllowed(700));
    MainUiEditorAction(702);
    assert(MainUiEditorTextActive() && MainUiEditorHitAllowed(732) && !MainUiEditorHitAllowed(724));
    assert(!MainUiEditorHitAllowed(kMainUiFirstThemeAction+1) && !MainUiEditorHitAllowed(733) && !MainUiEditorHitAllowed(737));
    g_mainUiFonts[2]=37;g_mainUiFontPx[2]=18;
    for (int width:{640,1024,1920,3440}) {
        g_mainUiSw=width;g_mainUiSh=width==640?360:width==1024?768:1080;
        int before=skedit::paints;
        MainUiDrawEditor(&s_homeHits);
        assert(s_homeHits.count==3 && skedit::paints==before);
        for (int i=0;i<s_homeHits.count;++i) {
            const auto& hit=s_homeHits.rows[i];
            assert(MainUiEditorHitAllowed(hit.action));
            assert(hit.x0>=0 && hit.y0>=0 && hit.x1<=width && hit.y1<=g_mainUiSh);
        }
        MainUiDrawEditor(nullptr);
        assert(skedit::paints==before+1);
    }
    MainUiEditorAction(kMainUiFirstThemeAction+1);
    MainUiEditorAction(732);
    MainUiDrawEditor(nullptr);assert(previewTheme==2);
    assert(!MainUiEditorTextActive());
    MainUiEditorAction(710);
    assert(g_mainUiAppliedLayout.slots[0].w == savedWidth);
    MainUiEditorBack();
    assert(!MainUiEditorActive() && saves == 0 && g_mainUiAppliedLayout.slots[0].w == savedWidth);

    MainUiEditorBegin();
    MainUiDrawEditor(nullptr);assert(previewTheme==3&&MainUiTheme()==3);
    MainUiEditorAction(kMainUiFirstThemeAction+1);
    MainUiEditorAction(710);
    MainUiEditorAction(724);
    assert(!MainUiEditorActive() && saves == 1 && MainUiTheme() == 1);
    assert(g_mainUiAppliedLayout.count == savedCount && g_mainUiAppliedLayout.slots[0].w == savedWidth + 10);
    assert(g_mainUiInputSeed && g_mainUiFocus == -1 && g_mainUiPressed == -1);

    MainUiEditorBegin();
    MainUiEditorAction(kMainUiFirstThemeAction+2);
    MainUiEditorAction(725);
    assert(MainUiTheme()==1&&saves==1);
    MainUiEditorBegin();
    MainUiEditorAction(723);
    MainUiEditorAction(725);
    assert(MainUiTheme() == 1 && saves == 1 && g_mainUiBackdrop == 40);
    assert(g_mainUiAppliedLayout.slots[0].w == savedWidth + 10);
    MainUiEditorBegin();
    MainUiEditorAction(723);
    MainUiDrawEditor(nullptr);assert(previewTheme==kMainUiDefaultTheme&&MainUiTheme()==1);
    assert(g_mainUiBackdrop == 40);
    MainUiEditorAction(724);
    assert(!MainUiEditorActive() && saves == 2 && g_mainUiBackdrop == 0 && MainUiTheme() == kMainUiDefaultTheme);
    assert(g_mainUiAppliedLayout.slots[0].w == savedWidth);
    // A text/decor element must never be parented under a submenu.
    int element = -1, button = -1;
    for (int i = 0; i < g_mainUiAppliedLayout.count; ++i) {
        if (MainUiIsElement(g_mainUiAppliedLayout.slots[i].action)) element = i;
        else button = i;
    }
    assert(element >= 0 && button >= 0);
    g_mainUiAppliedLayout.slots[button].action = 903;
    g_mainUiAppliedLayout.slots[button].parameter[0] = 0;
    MainUiEditorBegin();
    MainUiEditorAction(kMainUiEditorHitBase + element);
    MainUiEditorAction(717);
    MainUiEditorAction(724);
    assert(g_mainUiAppliedLayout.slots[element].parent == -1);

    // A file already saved with a parented element still loads, detached.
    g_mainUiAppliedLayout.slots[element].parent = g_mainUiAppliedLayout.slots[button].id;
    static char profile[kMainUiProfileBytes];
    MainUiConfigValues values{};
    assert(MainUiConfigWriteProfile(profile, values));
    MainUiConfigValues restored{};
    assert(MainUiConfigReadProfile(profile, restored));
    assert(g_mainUiAppliedLayout.slots[element].parent == -1);
    // Click paste/apply, type Chinese, cancel a replacement and re-open the draft.
    auto& slot=g_mainUiAppliedLayout.slots[button];
    slot.action=910;
    strcpy_s(slot.parameter,"volume 0 1 0.01");
    wcscpy_s(slot.paramText,L"volume 0 1 0.01");
    MainUiEditorBegin();
    MainUiEditorAction(kMainUiEditorHitBase+button);
    MainUiEditorAction(702);
    assert(skedit::capacity==63 && !MainUiEditorHitAllowed(733));
    MainUiEditorAction(730);
    unsigned ticket=skedit::current;
    MainUiEditorSuspendInput();
    assert(skedit::suspends==1 && skedit::current==ticket);
    MainUiEditorAction(731);
    assert(!skedit::current && !MainUiEditorTextActive() && wcscmp(slot.text,L"联机开黑"));
    MainUiEditorAction(702);
    assert(!wcscmp(skedit::input,L"联机开黑"));
    wcscpy_s(skedit::input,L"放弃");
    skedit::result=skedit::Result::Cancelled;
    MainUiEditorPoll();
    assert(!skedit::current && MainUiEditorActive());

    MainUiEditorAction(738);
    const unsigned rgbTicket=skedit::current;
    wcscpy_s(skedit::input,L"256 2 3");
    skedit::result=skedit::Result::Accepted;
    MainUiEditorPoll();
    assert(MainUiEditorTextActive() && skedit::current==rgbTicket);
    wcscpy_s(skedit::input,L"33 127 255");
    skedit::result=skedit::Result::Accepted;
    MainUiEditorPoll();
    assert(!skedit::current);
    MainUiEditorAction(704);
    MainUiDrawEditor(&s_homeHits);
    assert(s_homeHits.count==7 && skedit::capacity==383);
    wcscpy_s(skedit::input,L"volume 0 5 0.25");
    MainUiEditorAction(734);
    assert(!wcscmp(skedit::input,L"0"));
    wcscpy_s(skedit::input,L"invalid");
    MainUiEditorAction(735);
    assert(!wcscmp(skedit::input,L"invalid"));
    wcscpy_s(skedit::input,L"1");
    MainUiEditorAction(735);
    assert(!wcscmp(skedit::input,L"5"));
    MainUiEditorAction(731);
    MainUiEditorAction(724);
    assert(!skedit::current && !wcscmp(slot.text,L"联机开黑"));
    assert(slot.color==(0x1000000|RGB(33,127,255)) && !strcmp(slot.parameter,"volume 1 5 0.25"));

    MainUiEditorBegin();
    MainUiEditorAction(kMainUiEditorHitBase+element);
    MainUiEditorAction(702);
    assert(skedit::capacity==383);
    MainUiEditorBack();
    assert(!skedit::current && MainUiEditorActive());
    MainUiEditorAction(739);
    skedit::result=skedit::Result::Failed;
    MainUiEditorPoll();
    assert(!skedit::current && !MainUiEditorTextActive());
    MainUiEditorAction(739);
    MainUiEditorAbort();
    assert(!skedit::current);

    // A server address uses a generic parameter field, retaining the existing validator.
    slot.action=900;
    strcpy_s(slot.parameter,"127.0.0.1:27015");
    wcscpy_s(slot.paramText,L"127.0.0.1:27015");
    MainUiEditorBegin();
    MainUiEditorAction(kMainUiEditorHitBase+button);
    MainUiEditorAction(704);
    assert(!wcscmp(skedit::input,slot.paramText));
    wcscpy_s(skedit::input,L"invalid address");
    MainUiEditorAction(731);
    assert(MainUiEditorTextActive());
    wcscpy_s(skedit::input,L"127.0.0.1:27016");
    MainUiEditorAction(731);
    MainUiEditorAction(724);
    assert(!strcmp(slot.parameter,"127.0.0.1:27016"));

    unsigned other=skedit::Begin(L"busy",63);
    MainUiEditorBegin();
    MainUiEditorAction(702);
    assert(!MainUiEditorTextActive() && skedit::current==other);
    MainUiEditorAbort();
    skedit::End(other);

    // A slider makes a five-row page, including a narrower first row. A hidden
    // server cannot force the two-column grid. A visible one takes precedence.
    auto& slots=g_mainUiAppliedLayout.slots;
    g_mainUiAppliedLayout.count=11;
    for(int i=0;i<11;++i){
        auto& item=slots[i];item=MainUiLayoutBlank();item.id=600+i;
        item.parent=i?600:-1;item.action=i?902:903;
    }
    slots[1].action=910;slots[10].action=900;slots[10].visible=0;
    auto page=[&](int selected,int first,int count,bool wide) {
        MainUiEditorAction(kMainUiEditorHitBase+selected);
        MainUiDrawEditor(&s_homeHits);
        int seen=0;
        MainUiButton left{};
        for(int i=0;i<s_homeHits.count;++i) {
            auto hit=s_homeHits.rows[i];
            if(hit.action<kMainUiEditorHitBase)continue;
            assert(hit.action==kMainUiEditorHitBase+first+seen);
            if(!seen)left=hit;
            if(seen==1){
                if(wide)assert(hit.y0==left.y0&&hit.x0>left.x1);
                else assert(hit.y0>left.y1&&hit.x0==left.x0);
                if(slots[first].action==910&&!wide)assert(hit.x1>left.x1);
            }
            ++seen;
        }
        assert(seen==count);
    };
    MainUiEditorBegin();page(1,1,5,false);page(6,6,4,false);MainUiEditorAbort();
    slots[1].action=902;
    MainUiEditorBegin();page(1,1,9,false);MainUiEditorAbort();
    slots[1].action=910;slots[10].visible=1;
    MainUiEditorBegin();page(1,1,10,true);MainUiEditorAbort();

    g_mainUiAppliedLayout.count=0;
    MainUiEditorBegin();
    MainUiEditorAction(kMainUiFirstThemeAction);MainUiDrawEditor(nullptr);
    assert(previewTheme==0&&MainUiTheme()==kMainUiDefaultTheme);
    MainUiEditorAction(724);assert(MainUiTheme()==0);
    puts("PASS: editor theme tabs, draft preview, inline editing, validation, modal isolation, cancel, apply, reset and empty layout");
}
"""


def main():
    runtime = (CORE / "ui_main/skeeto_mainui_dispatch.cpp").read_text(encoding="utf-8")
    start = runtime.index("bool MainUiEditorCopyLayout(")
    navigation = runtime[runtime.index("int MainUiFocusStep("):runtime.index("bool MainUiMouse(")]
    config = (CORE / "ui_main/skeeto_mainui_config.cpp").read_text(encoding="utf-8")
    adapter = notice_state() + block(runtime, r"^void MainUiInterruptInput\(") + navigation + runtime[start:]
    adapter += block(config, r"^int MainUiTheme\(")
    adapter += block(config, r"^void MainUiApplyEditorAppearance\(")
    with tempfile.TemporaryDirectory(prefix="skeeto-mainui-editor-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", HOST + adapter + CASES)
        exe = folder / "fixture.exe"
        editor = write_cpp(folder / "editor.cpp", """
#include <Windows.h>
short EditorTestKey(int);
#define GetAsyncKeyState EditorTestKey
#include "ui_main/skeeto_mainui_editor.cpp"
""")
        compile_cpp([cpp, editor,
                     CORE / "ui_main/skeeto_mainui_layout_model.cpp", CORE / "ui_main/skeeto_mainui_layout.cpp"], exe, flags=(*CPP17, "/W3", "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE], libs=["user32.lib"])
        check_fixture(exe)

if __name__ == "__main__":
    main()
