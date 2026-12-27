"""Exercise the production IN_KeyEvent detour and paired key ownership."""
import _fixture_paths
from pathlib import Path
import subprocess
import tempfile

from skeeto_core_paths import locate
from test_support.harness import CPP17, block, compile_cpp, write_cpp


BOUNDARIES = r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
static bool g_menuVisible=false,g_menuParked=false,g_optForceMenuBind=false;
static int g_menuPage=0, forwarded=0,lastCode=-1,lastEvent=-1;
static constexpr int kMenuPagePluginPage=135,kMenuPageFeedbackPicker=136;
static std::atomic<DWORD> g_menuBracketPendingAt{0};
static std::atomic_bool g_cfBoostArmed{false},g_cfBoostRequest{false};
namespace skmacro {
    static bool capture=false;
    bool KeyEvent(int key,int){return capture && key==110;}
}
namespace skeeto_nav {
static bool edit=false,world=false,radar=false;
bool Editing(){return edit;}
bool WorldHudEditing(){return world;}
bool RadarEditing(){return radar;}
}
static int __fastcall Original(void*,void*,int eventcode,int keynum,const char*) {
 ++forwarded;lastCode=keynum;lastEvent=eventcode;return 1;
}
static decltype(&Original) g_origInKeyEvent=Original;
static void* g_hookInKeyEvent=nullptr;
"""

CASES = r"""
static void Expect(int key,int event,bool eaten,const char* binding=nullptr) {
 const int calls=forwarded;
 assert(Hooked_InKeyEvent(nullptr,nullptr,event,key,binding)==(eaten?0:1));
 assert(forwarded==calls+(eaten?0:1));
 if(!eaten)assert(lastCode==key&&lastEvent==event);
}
int main(){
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
 g_menuBracketPendingAt=0;
 g_optForceMenuBind=true;g_menuVisible=true;
 Expect(53,0,false,"skeeto_menu");
 assert(g_menuBracketPendingAt==0);
 Expect(53,1,true);
 g_optForceMenuBind=false;g_menuVisible=false;
 Expect(53,0,true);
 Expect(-1,0,false);
 Expect(92,1,false);

 skmacro::capture=true;
 Expect(110,1,true,"+attack");
 Expect(110,0,true,"+attack");
 Expect(111,1,false);
 skmacro::capture=false;
 Expect(110,1,false,"+attack");

 g_cfBoostArmed=true;
 Expect(16,1,false);
 assert(g_cfBoostRequest);
}
"""


def main():
    path = locate("skeeto_sound_volume_runtime.cpp")
    source = path.read_text(encoding="utf-8-sig")
    names = ("MenuEatsButtonCode", "MenuOwnsKeyEvent")
    functions = [block(source, rf"^static bool {name}\(", label=path) for name in names]
    functions.append(block(source, r"^static int __fastcall Hooked_InKeyEvent\(", label=path))
    with tempfile.TemporaryDirectory(prefix="skeeto-menu-binding-") as tmp:
        folder = Path(tmp)
        fixture = write_cpp(folder / "test.cpp", "\n".join([BOUNDARIES, *functions, CASES]))
        exe = folder / "test.exe"
        compile_cpp([fixture], exe, flags=CPP17)
        subprocess.run([str(exe)], cwd=folder, check=True)
    print("PASS menu binding ownership: engine-owned release routing, paired release, page exit, navigation edit and forwarding")


if __name__ == "__main__":
    main()
