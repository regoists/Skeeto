"""Replay the disconnected Paint path with a visible native parent and popup."""
import subprocess
import tempfile
from pathlib import Path

def test_return():
    ui = Path(__file__).resolve().parents[2] / "src/skeeto/core/ui_main"
    src = (ui/"skeeto_mainui_paint_frame.cpp").read_text(encoding="utf8")
    predicate = src[src.index("static bool MainUiPopupOwnsInput"):src.index("struct BrowserClick")]
    gesture = src[src.index("struct BrowserClick"):src.index("static unsigned s_browserPanel")]
    recovery = src[src.index("static BrowserClick click;"):src.index("const bool blocked = console")]
    block = src[src.index("const bool blocked = console"):src.index("if (ready && homeTransition")]
    quit_gate = src[src.index("if (g_mainUiQuitting)"):src.index("const HWND game = ResolveGameWindow()")]
    with tempfile.TemporaryDirectory() as tmp:
        code = Path(tmp)/"return.cpp"
        code.write_text("""
#include <atomic>
#include <cstdio>
#include <cassert>
#include <cstring>
using DWORD=unsigned long;
DWORD now=1000, g_mainUiQuitAt=1000;
DWORD GetTickCount(){return now;}
DWORD g_mainUiPopupAt=0;
bool g_mainUiQuitting=false,g_mainUiServerHandoff=true,g_mainUiModal=true;
bool g_mainUiOwned=false,g_mainUiDraw=false,g_mainUiInputSeed=false;
bool g_hvPanelFaulted=false,g_mainUiFault=false,home=true;
int g_mainUiHome=1,g_mainUiPressed=9,g_mainUiHideCount=0,g_mainUiSw=800,g_mainUiSh=600;
std::atomic_bool g_mainUiUnderlay{false},g_mainUiInputReady{false};
void RuntimeEvent(const char*,const char*){}
void MainUiGate(const char*){}
bool SurfGetScreenSize(int*w,int*h){*w=800;*h=600;return true;}
bool MainUiEnsureFonts(){return true;}
bool childVisible=false;
unsigned HudVguiChild(unsigned panel,int i){return panel ? 2+i : 0;}
bool HudVguiIsVisible(int id){return id==1 ? home : childVisible;}
""" + gesture + predicate + """
void HudVguiSetVisible(int,bool v){home=v;}
void MainUiRestore(){home=true;g_mainUiOwned=false;g_mainUiDraw=false;}
void MainUiEditorSuspendInput(){}
namespace skmacro{void SuspendEditorInput(){}}
unsigned s_browserPanel=0,g_mainUiPaintCount=0,live=1;
bool typing=false,g_menuVisible=false,heldNow=false;
int mxNow=0,reactivations=0;
bool MainUiEditorActive(){return false;}
int VK_LBUTTON=1;
int polls=0;
int GetAsyncKeyState(int){++polls;return heldNow?0x8000:0;}
using LONG=long;
bool MainUiScanPopups(){s_browserPanel=live;g_mainUiModal=live!=0;return true;}
void HudVguiGetPos(unsigned,int*x,int*y){*x=*y=100;}
void HudVguiGetSize(unsigned,int*w,int*h){*w=*h=300;}
bool MainUiMouse(int*x,int*y){*x=mxNow;*y=200;return true;}
bool MainUiOpenNative(const char*cmd){assert(!strcmp(cmd,"OpenServerBrowser"));++reactivations;return true;}
void sample(bool down,int x,bool foreground=true,bool console=false){
 ++g_mainUiPaintCount;heldNow=down;mxNow=x;
 """ + recovery + """
}
bool BackgroundOnly(){return false;}
void frame(bool foreground,bool console,bool startup=false){
 g_mainUiDraw=false;g_mainUiUnderlay=false;g_mainUiInputReady=false;
""" + quit_gate + block + """
}
int main(){
 g_mainUiOwned=true;
 sample(false,20);sample(true,200);sample(false,20);
 sample(true,95);sample(false,95);
 sample(true,20);sample(false,20,false);sample(false,20);
 sample(true,20);sample(false,20,true,true);sample(false,20);
 sample(true,20);live=0;sample(false,20);
 assert(!reactivations);
 int before=polls;
 for(int i=0;i<60;++i){now+=16;sample(i%2,20);}
 assert(polls==before);
 now+=101;live=1;sample(false,20);sample(true,20);sample(false,20);
 sample(true,20);sample(false,20);sample(false,20);
 assert(reactivations==1);
 g_mainUiOwned=false;g_mainUiModal=true;
 BrowserClick c;
 assert(!c.edge(1,1,true,true) && !c.edge(2,1,false,true)); // opener
 assert(!c.edge(3,1,true,false) && !c.edge(4,1,false,true)); // drag
 assert(!c.edge(5,1,true,true) && !c.edge(6,1,false,false));
 assert(!c.edge(7,1,true,true) && !c.edge(8,2,false,true)); // replacement
 assert(!c.edge(9,2,true,true) && !c.edge(11,2,false,true)); // focus gap
 assert(!c.edge(12,2,true,true) && !c.edge(13,0,false,true)); // closed
 assert(!c.edge(14,1,false,true) && !c.edge(15,1,true,true));
 assert(!c.edge(16,1,true,true) && c.edge(17,1,false,true));
 assert(!c.edge(18,1,false,true));
 assert(!MainUiPopupOwnsInput(1,false,false,3));
 assert(MainUiPopupOwnsInput(1,true,false,0));
 assert(MainUiPopupOwnsInput(1,false,true,0));
 assert(MainUiPopupOwnsInput(1,false,false,33));
 assert(MainUiPopupOwnsInput(0,false,false,1));
 childVisible=true;
 assert(MainUiPopupOwnsInput(1,false,false,1));
 childVisible=false;
 g_hvPanelFaulted=true;
 assert(MainUiPopupOwnsInput(1,false,false,1));
 g_hvPanelFaulted=false;
 frame(true,false);
 bool lost=home || !g_mainUiDraw || !g_mainUiUnderlay || g_mainUiInputReady;
 g_mainUiModal=false; frame(false,false);
 lost |= home || !g_mainUiDraw || g_mainUiInputReady;
 frame(true,false);
 assert(g_mainUiInputReady && g_mainUiDraw && !home);
 g_mainUiQuitting=true;
 int draws=0;
 for(int i=0;i<60;++i){now+=16;frame(true,false);assert(!g_mainUiInputReady);draws+=g_mainUiDraw;}
 printf("lost custom home=%d preserved exit frames=%d\\n",lost,draws);
 now+=3001; frame(true,false);
 assert(!g_mainUiQuitting && g_mainUiInputReady);
 g_mainUiModal=true; frame(true,false);
 lost |= home || g_mainUiInputReady || !g_mainUiDraw || !g_mainUiUnderlay;
 g_mainUiModal=false; frame(true,false);
 assert(g_mainUiInputReady && !home);
 g_mainUiServerHandoff=false; frame(true,true);
 assert(!g_mainUiInputReady && g_mainUiUnderlay);
 return lost || draws!=60;
}
""",encoding="utf8")
        exe=code.with_suffix(".exe")
        subprocess.run(["g++","-std=c++17",str(code),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=="__main__":
    test_return()
