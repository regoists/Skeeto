"""Compile the production navigation host/return wrapper with inert game stubs."""
from pathlib import Path
import importlib.util
import os
import re
import subprocess
import tempfile
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from skeeto_core_paths import CLIENT_RUNTIME, CORE, locate, msvc_core_include_args, verify_proxy_bundle

ROOT = Path(__file__).resolve().parents[1]

PRELUDE = r'''
#include <windows.h>
#include <algorithm>
#include <cassert>
#include <cwchar>
#include <vector>
#include <string>
#include "shared/skeeto_ui_text.cpp"
#include "ui_main/skeeto_mainui_services.h"
int g_menuPage=0,g_menuPagePrev=0,g_menuSub=0,g_navMenuSel=0,g_radarMenuSel=0,g_vmSelected=0,g_soundVolumeMenuSel=0,g_soundVolumeAuxSel=-1;
bool g_menuVisible=true,g_menuParked=false;
int g_menuChoiceDigit=0;
int MenuChoiceDigit(){return g_menuChoiceDigit;}
int g_sktFontEpoch=1,g_menuFontFlags=0;int g_menuClientCw=1920,g_menuClientCh=1080;int g_uiFont=18;float g_menuScale=1;
int dirty=0,actions=0,refresh=0,measurements=0,searchClicks=0;int g_menuDiscoveryAnchor=-1;
std::atomic_bool g_mainUiMenuContext{false},g_mainUiInputReady{true};
void MenuMarkDirty(){++dirty;}
int NavMenuPageFirstSetting(int,int sub){return sub*9;}
int RadarMenuSettingIndex(int,int sub,int){return sub*9;}
int ViewModelMenuPageSelection(int sub){return sub;}
void ViewModelMenuSyncSubPage(int){}
void CareerArchiveRefresh(){++refresh;}
int MenuDesignLineH(){return g_uiFont+4;}
int MenuFooterReserve(){return MenuDesignLineH()+24;}
int MenuTextDesignW(const wchar_t* s){++measurements;return int(wcslen(s))*9;}
unsigned active=0,nextTicket=0;MainUiTextResult nextResult=MainUiTextResult::None;wchar_t input[65]{};
MainUiTextRequest MainUiServicesText(const wchar_t*,const char*,int limit){assert(limit==64);if(active)return 0;return active=++nextTicket;}
bool MainUiServicesTextOwnsWindow(MainUiTextRequest,std::uintptr_t){return false;}
void MainUiServicesCancelText(MainUiTextRequest request){if(active==request)active=0;}
MainUiTextResult MainUiServicesTakeText(MainUiTextRequest request,wchar_t* out,int cap){
 if(request!=active||nextResult==MainUiTextResult::None)return MainUiTextResult::None;
 auto result=nextResult;nextResult=MainUiTextResult::None;active=0;if(result==MainUiTextResult::Accepted)wcscpy_s(out,cap,input);return result;
}
void MenuProcessKey(int);
void MenuReturnReset();
void MenuReturnApplyPending(){}
'''

TEST = r'''
static int Find(const wchar_t* name,int page=-1){for(int i=0;i<_countof(kMenuDiscoveryEntries);++i)
 if(!wcscmp(kMenuDiscoveryEntries[i].nameZh,name)&&(page<0||kMenuDiscoveryEntries[i].target.page==page))return i;assert(false);return -1;}
static void Search(const wchar_t* text){wcscpy_s(input,text);nextResult=MainUiTextResult::Accepted;MenuDiscoveryPump();}
static void Select(int entry){g_menuSearch.results[0]={entry,0};g_menuSearch.count=1;g_menuSub=0;MenuProcessKey(2);}
static int paintedBottom=0;
static void Paint(){paintedBottom=0;auto line=[](int y,COLORREF,const wchar_t*){paintedBottom=(std::max)(paintedBottom,y+MenuDesignLineH());};auto noop=[](){};auto pager=[](int){};
 MenuDiscoveryPaint(line,noop,noop,pager,0,0,0,0);}
int main(){
 // New search cancel restores original root subpage, preserving the previous query.
 g_menuSub=0;active=++nextTicket;MenuProcessKey(1);assert(g_menuPage==0&&g_menuReturnDepth==0&&searchClicks==0);active=0;
 MenuProcessKey(1);assert(active&&g_menuPage==kMenuPageSearch&&g_menuReturnDepth==1);assert(searchClicks==1);
 nextResult=MainUiTextResult::Cancelled;WorkerGate();MenuDiscoveryPump();assert(g_menuPage==0&&g_menuReturnDepth==0);g_menuParked=false;
 MenuProcessKey(1);Search(L"viewmodel 镜像");assert(g_menuSearch.count>0);
 // Worker may park the menu with its prior input-ready snapshot after the
 // dialog closes. Its already published result must still reach Paint.
 MenuProcessKey(1);wcscpy_s(input,L"viewmodel 镜像");nextResult=MainUiTextResult::Accepted;
 WorkerGate();assert(g_menuSearchRequest);auto ready=nextResult;nextResult=MainUiTextResult::None;MenuDiscoveryPump();assert(g_menuSearchRequest);nextResult=ready;MenuDiscoveryPump();assert(!wcscmp(g_menuSearch.query,L"viewmodel 镜像"));g_menuParked=false;
 const int mirror=Find(L"全局镜像反转",kMenuPageViewModel);
 Select(mirror);assert(g_menuPage==kMenuPageViewModel&&g_menuSub==0&&g_menuPagePrev==g_menuPage);
 assert(actions==0&&wcsstr(MenuDiscoveryHeading(L"title"),L"[2]"));
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&!wcscmp(g_menuSearch.query,L"viewmodel 镜像"));
 // Reordered feedback rows still use their visible digits when located from search.
 Select(Find(L"命中头部反馈",kMenuPageHitFeedback));
 assert(g_menuPage==kMenuPageHitFeedback&&g_menuSub==1&&actions==0&&wcsstr(MenuDiscoveryHeading(L"title"),L"[2]"));
 MenuProcessKey(0);
 Select(Find(L"反馈音量",kMenuPageHitFeedback));
 assert(g_menuPage==kMenuPageHitFeedback&&g_menuSub==1&&actions==0&&wcsstr(MenuDiscoveryHeading(L"title"),L"[6]"));
 MenuProcessKey(0);
 // The TAB style descriptor is a passive page jump with a normal search return.
 Select(Find(L"面板样式",kMenuPageTabBoardStyle));
 assert(g_menuPage==kMenuPageTabBoardStyle&&g_menuSub==0&&actions==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&!wcscmp(g_menuSearch.query,L"viewmodel 镜像"));
 // A paged result preserves list position and never calls its settings key.
 g_menuSearch.Search(L"");++g_menuDiscoveryRevision;g_menuSub=3;
 const int savedCount=g_menuSearch.count;const int selected=g_menuSearch.results[3*kMenuDiscoveryPerPage].index;
 MenuProcessKey(2);assert(g_menuPage==kMenuDiscoveryEntries[selected].target.page&&actions==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&g_menuSub==3&&g_menuSearch.count==savedCount);
 // Edit cancel/busy never takes another owner's request and never loses list position.
 MenuProcessKey(1);assert(active);const unsigned owned=active;
 MenuProcessKey(1);assert(active==owned);
 nextResult=MainUiTextResult::Cancelled;MenuDiscoveryPump();assert(g_menuSub==3&&g_menuSearch.count==savedCount);
 active=++nextTicket;MenuProcessKey(1);assert(active&&!g_menuSearchRequest);active=0;
 // A root action is only located, including the root's native close/back exception.
 const int changelog=Find(L"打开 Skeeto 更新日志");Select(changelog);assert(g_menuPage==0&&actions==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&g_menuVisible);
 // Query/classification snapshots share the existing return stack, even with nested searches.
 Select(changelog);g_menuSub=0;MenuProcessKey(1);Search(L"不存在的结果");assert(!g_menuSearch.count);
 MenuProcessKey(0);MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&g_menuSearch.count==savedCount&&!g_menuSearch.query[0]);
 MenuProcessKey(0);assert(g_menuPage==0);g_menuSub=0;MenuProcessKey(1);assert(active);g_menuPage=kMenuPageSearch;g_menuSub=0;
 g_menuSearch.Search(L"");++g_menuDiscoveryRevision;
 Paint();Paint(); // warm layout + text cache
 int measured=measurements;
 for(int i=0;i<100;++i)Paint();assert(measurements==measured); // cached, no list measurements every frame
 for(bool en:{false,true})for(int font:{14,18,30}){g_uiEnglish=en;g_uiFont=font;Paint();}
 g_menuClientCh=720;g_menuScale=2;Paint();
 assert(paintedBottom+MenuFooterReserve()+MenuDesignLineH()+10<=(g_menuClientCh-2*kMenuMargin)/g_menuScale);
 g_menuClientCh=1080;g_menuScale=1;g_uiFont=18;Paint();
 MenuProcessKey(0);g_menuSub=0;MenuProcessKey(1);assert(active);g_menuVisible=false;MenuDiscoveryPump();assert(!active&&!g_menuSearchRequest);
 puts("PASS: production navigation, passive jumps, row anchors, nested history, pagination, query cancel/busy/close and Paint cache");
}
'''


class Navigation(unittest.TestCase):
    def test_production_navigation(self):
        spec = importlib.util.spec_from_file_location("generator", ROOT / "tools/generate_menu_discovery.py")
        gen = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(gen)
        source = verify_proxy_bundle()
        discovery = locate("skeeto_menu_discovery_runtime.cpp").read_text(encoding="utf-8-sig")
        discovery_body = discovery[discovery.index("static int g_menuSearchRows"):]
        fixture = PRELUDE
        fixture += '#include "menu/shell/skeeto_menu_shell_pages.h"\n'
        fixture += '#include "menu/shell/skeeto_menu_discovery_host.h"\n'
        fixture += 'MenuReturnFrame g_menuReturnStack[kMenuReturnStackCapacity]{};int g_menuReturnDepth=0;\n'
        fixture += 'void MenuReturnReset(){g_menuReturnDepth=0;}\n'
        fixture += 'int MenuDiscoveryAnchor(){return g_menuDiscoveryAnchor;}\n'
        fixture += 'void MenuDiscoverySetAnchor(int anchor){g_menuDiscoveryAnchor=anchor;}\n'
        fixture += 'MenuReturnFrame* MenuReturnStackSlot(int depth){return depth>=0&&depth<kMenuReturnStackCapacity?&g_menuReturnStack[depth]:nullptr;}\n'
        fixture += 'int MenuReturnDepth(){return g_menuReturnDepth;}void MenuReturnSetDepth(int d){g_menuReturnDepth=d;}\n'
        fixture += 'void EngClientCmd(const char*){++searchClicks;}void MenuToggle(){MenuDiscoveryCancelInput();g_menuVisible=!g_menuVisible;}\n'
        fixture += 'bool SkeetoOpenRootDoc(const char*,const wchar_t*){++actions;return true;}\n'
        fixture += 'bool MenuShellDiscoveryRequest(bool newSearch){' + gen.body(source, r'^bool MenuShellDiscoveryRequest\(bool newSearch\)\s*\{') + '}\n'
        fixture += 'bool MenuShellRootKey(int digit){' + gen.body(source, r'^bool MenuShellRootKey\(int digit\)\s*\{') + '}\n'
        fixture += 'int MenuShellRootSubForTargetPage(int targetPage){' + gen.body(source, r'^int MenuShellRootSubForTargetPage\(int targetPage\)\s*\{') + '}\n'
        fixture += 'void MenuProcessKeyImpl(int digit){if(MenuDiscoveryPage(g_menuPage)){MenuDiscoveryKey(digit);return;}if(MenuShellRootKey(digit))return;else if(digit==0)g_menuPage=0;else ++actions;}\n'
        fixture += discovery_body
        fixture += 'void WorkerGate(){' + gen.body(source, r'if \(!ingame && g_mainUiMenuContext\.load') + '}\n'
        fixture += 'void MenuProcessKey(int digit){' + gen.body(source, r'^(?:static )?void MenuProcessKey\(int digit\)\s*\{') + '}\n' + TEST
        with tempfile.TemporaryDirectory(prefix="skeeto-find-navigation-") as tmp:
            folder = Path(tmp)
            (folder / "fixture.cpp").write_text(fixture, encoding="utf-8")
            vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
            vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
            bat = folder / "compile.bat"
            bat.write_text(f'@echo off\ncall "{vs}\\VC\\Auxiliary\\Build\\vcvarsall.bat" x86 >nul\ncl /nologo /EHsc /std:c++17 /utf-8 /W4 /WX /wd4505 /wd4702 {msvc_core_include_args()} fixture.cpp /Fe:fixture.exe user32.lib\nexit /b %errorlevel%\n', encoding="utf-8")
            result = subprocess.run(["cmd", "/c", str(bat)], cwd=folder, capture_output=True, text=True, errors="replace")
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            result = subprocess.run([str(folder / "fixture.exe")], capture_output=True, text=True, errors="replace")
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            print(result.stdout.strip())


if __name__ == "__main__":
    unittest.main()
