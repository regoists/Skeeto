"""Exercise the production IN_KeyEvent detour and paired key ownership."""
import _fixture_paths
from pathlib import Path
import tempfile

from skeeto_core_paths import CORE, locate
from test_support.harness import CPP17, block, check_fixture, compile_cpp, write_cpp


BOUNDARIES = r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstring>
#include "menu/shell/skeeto_menu_binding.h"
MenuBracketBinding g_menuBinding;
bool g_menuVisible=false,g_menuParked=false;
static int g_menuPage=0, forwarded=0,lastCode=-1,lastEvent=-1;
static constexpr int kMenuPagePluginPage=135,kMenuPageFeedbackPicker=136;
static std::atomic<DWORD> g_menuBracketPendingAt{0};
static constexpr int kMenuPageRoot=0,kMenuPageCfFeedback=137,kMenuPageCfCrosshair=138;
static DWORD g_menuIgnoreOpenUntil=0,g_menuCmdStamp=0;
static int toggles=0, lastTarget=-1;
namespace skmacro {
    static int capture=-1, calls=0;
    bool KeyEvent(int key,int){++calls;return capture>=0 && key==capture;}
}
namespace skeeto_nav {
static bool edit=false,world=false,radar=false;
bool Editing(){return edit;}
bool WorldHudEditing(){return world;}
bool RadarEditing(){return radar;}
}
static int result=1, writes=0, lookups=0, logs=0, threadQueries=0;
static DWORD now=0xfffffe00u, thread=1;
std::atomic<DWORD> g_paintTid{0};
std::atomic<void*> g_baseClient{nullptr};
static void* slots[20]{};
static void** client=nullptr;
static bool available=false, deny=false;
void* GetIface(const char* module,const char* name) {
 assert(!strcmp(module,"client.dll") && !strcmp(name,"VClient016"));
 ++lookups;
 return available ? &client : nullptr;
}
static int __fastcall Original(void* self,void* reg,int eventcode,int keynum,const char* binding) {
 assert(self==&client && reg==&slots);
 ++forwarded;lastCode=keynum;lastEvent=eventcode;
 if (binding && !strcmp(binding,"close")) g_menuVisible=false;
 return result;
}
bool IsExec(void* ptr) {return ptr==(void*)Original;}
void Log(const char*,...) {++logs;}
bool VtProtectWrite(void** slot,void* hook,void** before) {
 assert(slot==&slots[19] && before && thread==g_paintTid);
 ++writes;
 if (deny) return false;
 *before=*slot;
 *slot=hook;
 return true;
}
static void MenuRequestPage(int target,bool toggle) {
 // A real command must consume the fallback and timestamp the press before
 // the page handler cancels a live edit, which can re-enter window handling.
 assert(!g_menuBracketPendingAt && g_menuCmdStamp==now);
 toggles+=toggle;
 lastTarget=target;
}
#define GetTickCount() now
#define GetCurrentThreadId() (++threadQueries,thread)
"""

CASES = r"""
static void Expect(int key,int event,bool eaten,const char* binding=nullptr) {
 const int calls=forwarded;
 auto hook=(InKeyEventFn)slots[19];
 assert(hook(&client,&slots,event,key,binding)==(eaten?0:result));
 assert(forwarded==calls+(eaten?0:1));
 if(!eaten)assert(lastCode==key&&lastEvent==event);
}
static void CheckInstall(const char* mode) {
 InstallClientKeyEventOnce();
 g_paintTid=2;
 InstallClientKeyEventOnce();
 assert(!lookups && !writes);
 g_paintTid=thread;
 client=slots;
 if (!strcmp(mode,"chain")) {
  // Wait for the interface. Reject one protected write, including tick rollover.
  InstallClientKeyEventOnce();
  assert(lookups==1 && !writes);
  available=true;
  slots[19]=(void*)Original; deny=true;
  InstallClientKeyEventOnce();
  assert(lookups==2 && writes==1 && slots[19]==(void*)Original);
  deny=false; now+=999;
  for(int i=0;i<2000;++i) InstallClientKeyEventOnce();
  assert(writes==1 && lookups==2 && logs==1);
  ++now;
  InstallClientKeyEventOnce();
  assert(writes==2 && lookups==2 && slots[19]==(void*)Hooked_InKeyEvent);
  const int before=threadQueries;
  for(int i=0;i<2000;++i) InstallClientKeyEventOnce();
  assert(threadQueries==before && writes==2 && lookups==2);
  return;
 }
 // The host published the same interface while setting up level hooks.
 g_baseClient=&client;
 bool already=!strcmp(mode,"already");
 if (already) slots[19]=(void*)Hooked_InKeyEvent;
 if (!strcmp(mode,"invalid")) slots[19]=&logs;
 InstallClientKeyEventOnce();
 assert(!lookups && writes==!already && slots[19]==(void*)Hooked_InKeyEvent);
 g_cfBoost=CfBoostState::Armed;
 auto hook=(InKeyEventFn)slots[19];
 assert(hook(&client,&slots,1,16,nullptr)==1 && !forwarded && g_cfBoost!=CfBoostState::Pending);
 g_menuVisible=true;
 assert(hook(&client,&slots,1,1,nullptr)==0);
 g_menuVisible=false;
 assert(hook(&client,&slots,0,1,nullptr)==0 && !forwarded);
}
int main(int argc,char** argv){
 g_menuBinding.force=false;
 assert(argc==2);
 CheckInstall(argv[1]);
 if (strcmp(argv[1],"chain")) return 0;
 // Two physical presses at this boundary. The engine owns the first
 // release (slot1 did handle its down), so the hook never sees it.
 Expect(1,1,false,"slot1");
 g_menuVisible=true;
 Expect(1,1,true,"slot1");
 Expect(2,1,true); // ownership is per key
 g_menuVisible=false;
 Expect(1,0,true); // menu-owned release survives menu exit
 Expect(2,0,true);
 Expect(1,0,false); // clearing ownership is one-shot
 Expect(1,1,false);
 Expect(1,0,false);

 // Menu parking, page changes, and overlap do not reassign held keys.
 g_menuVisible=true;g_menuPage=kMenuPagePluginPage;
 Expect(28,1,true);
 g_menuPage=0;g_menuParked=true;
 Expect(28,0,true);
 Expect(46,1,false);
 g_menuParked=false;
 Expect(46,0,false);
 Expect(46,0,false); // release for a key pressed before hook installation

 const char* letters="CFV";
 for(const char* c=letters;*c;++c){
  int key=11+*c-'A';
  Expect(key,1,false);
  g_menuPage=kMenuPageFeedbackPicker;
  Expect(key,0,false); // an unowned up is never stolen
  Expect(key,1,true);
  g_menuPage=0;
  Expect(key,0,true);
 }
 // The picker dropped its I/O/T hotkeys; those keys belong to the game again.
 g_menuVisible=true;g_menuPage=kMenuPageFeedbackPicker;
 for(const char* c="IOT";*c;++c){Expect(11+*c-'A',1,false);Expect(11+*c-'A',0,false);}
 g_menuPage=0;
 Expect(11+'W'-'A',1,false);
 Expect(11+'W'-'A',0,false);

 g_menuVisible=false;
 Expect(88,1,false);
 skeeto_nav::edit=true;
 Expect(88,0,false);
 Expect(88,1,true);
 skeeto_nav::edit=false;skeeto_nav::radar=true;
 Expect(88,0,true);
 Expect(64,1,true);
 skeeto_nav::radar=false;
 Expect(64,0,true);
 Expect(91,0,false);

 // Bound bracket fallback only gets a forwarded down, never an isolated up.
 Expect(53,0,false,"skeeto_menu");
 assert(g_menuBracketPendingAt==0);
 Expect(53,1,false,"skeeto_menu");
 assert(g_menuBracketPendingAt!=0);
 g_menuIgnoreOpenUntil=now+1;
 SkCmd_SkeetoMenu(nullptr);
 assert(!g_menuBracketPendingAt && !toggles && !g_menuCmdStamp);
 ++now;
 Expect(53,1,false,"SKEETO_MENU");
 SkCmd_SkeetoMenu(nullptr);
 assert(!g_menuBracketPendingAt && toggles==1 && g_menuCmdStamp==now);
 g_menuIgnoreOpenUntil=now+100;
 ++now;
 Expect(53,1,false,"skeeto_menu");
 SkCmd_FeedbackPicker(nullptr);
 assert(!g_menuBracketPendingAt && lastTarget==kMenuPageFeedbackPicker);
 ++now;
 Expect(53,1,false,"skeeto_menu");
 SkCmd_CfHudPage(nullptr);
 assert(!g_menuBracketPendingAt && lastTarget==kMenuPageCfFeedback);
 ++now;
 Expect(53,1,false,"skeeto_menu");
 SkCmd_CfXhairPage(nullptr);
 assert(!g_menuBracketPendingAt && lastTarget==kMenuPageCfCrosshair && toggles==1);
 g_menuBinding.force=true;g_menuVisible=true;
 Expect(53,0,false,"skeeto_menu");
 assert(g_menuBracketPendingAt==0);
 Expect(53,1,true);
 g_menuBinding.force=false;g_menuVisible=false;
 Expect(53,0,true);
 Expect(-1,0,false);
 Expect(92,1,false);

 // Repeated press without a release at this boundary reclassifies the key.
 g_menuVisible=true;
 const int macroCalls=skmacro::calls;
 Expect(1,1,true); Expect(1,1,true);
 assert(skmacro::calls==macroCalls);
 g_menuVisible=false;
 Expect(1,1,false); Expect(1,0,false);
 // A macro may consume the bracket before its menu command fallback.
 skmacro::capture=53;
 Expect(53,1,true,"skeeto_menu"); Expect(53,0,true);
 assert(g_menuBracketPendingAt==0);
 skmacro::capture=110;
 Expect(110,1,true,"+attack");
 Expect(110,0,true,"+attack");
 Expect(111,1,false);
 skmacro::capture=-1;
 Expect(110,1,false,"+attack");

 // Challenge mode runs after the predecessor, preserving its exact result.
 Expect(16,1,false);
 assert(g_cfBoost!=CfBoostState::Pending);
 g_cfBoost=CfBoostState::Armed;
 skmacro::capture=16; Expect(16,1,true);
 skmacro::capture=-1; result=0; Expect(16,1,false);
 result=7; Expect(16,0,false);
 g_menuVisible=true; Expect(16,1,false);
 assert(g_cfBoost!=CfBoostState::Pending);
 Expect(16,1,false,"close");
 assert(g_cfBoost==CfBoostState::Pending);
 Expect(16,1,false); Expect(16,0,false); // Repeats coalesce, release still reaches the predecessor.
 assert(g_cfBoost==CfBoostState::Pending);
 g_cfBoost=CfBoostState::Armed;
 Expect(16,0,false);
 assert(g_cfBoost==CfBoostState::Armed);

 // Another hook may now own the slot. Paint must leave that chain alone.
 slots[19]=(void*)Original;
 InstallClientKeyEventOnce();
 assert(slots[19]==(void*)Original && writes==2);
}
"""


def main():
    host = locate("skeeto_client_runtime.cpp").read_text(encoding="utf-8-sig")
    paint = block(host, r"^static void __fastcall Hooked_EnginePaint\([^;\n]*\) \{")
    assert paint.index("PublishPaintThread();") < paint.index("InstallClientKeyEventOnce();")
    assert host.count("InstallClientKeyEventOnce();") == 1
    path = locate("skeeto_menu_input_runtime.cpp")
    menu = path.read_text(encoding="utf-8-sig")
    functions = [block(menu, r"^static bool MenuEatsButtonCode\(", label=path),
                 block(menu, r"^bool MenuOwnsKeyEvent\(", label=path)]
    functions.extend(block(menu, rf"^void {name}\(", label=path) for name in (
        "MenuNoteBoundBracket", "MenuToggle", "MenuToggleFromCommand", "MenuOpenPage"))
    cf = locate("skeeto_cf_feedback_runtime.cpp").read_text(encoding="utf-8-sig")
    functions.append(cf[cf.index("enum class CfBoostState"):cf.index("// --- 事件队列 ---")])
    commands = locate("skeeto_skcmd_menu.cpp").read_text(encoding="utf-8-sig")
    functions.extend(block(commands, rf"^void SkCmd_{name}\(") for name in (
        "SkeetoMenu", "FeedbackPicker", "CfHudPage", "CfXhairPage"))
    with tempfile.TemporaryDirectory(prefix="skeeto-menu-binding-") as tmp:
        folder = Path(tmp)
        fixture = write_cpp(folder / "test.cpp", "\n".join([
            BOUNDARIES, '#include "bus/engine/skeeto_key_event.cpp"', *functions, CASES,
        ]))
        exe = folder / "test.exe"
        compile_cpp([fixture], exe, flags=CPP17, includes=[CORE])
        for mode in ("chain", "missing", "invalid", "already"):
            check_fixture(exe, mode)
    print("PASS menu binding ownership: paired release, menu/macro order, challenge, install retry and hook coexistence")


if __name__ == "__main__":
    main()
