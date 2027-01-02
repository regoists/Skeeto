"""Compile the production navigation host/return wrapper with inert game stubs."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, block, compile_cpp, write_cpp, run_fixture
import importlib.util
import re
import tempfile
import sys
import unittest

from skeeto_core_paths import CORE, locate

ROOT = Path(__file__).resolve().parents[2]

PRELUDE = r'''
#include <windows.h>
#include <algorithm>
#include <cassert>
#include <cwchar>
#include <vector>
#include <string>
#include "shared/skeeto_ui_text.cpp"
#include <atomic>
#include "platform/skeeto_inline_edit.h"
#include "menu/shell/skeeto_menu_style.h"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_discovery_runtime.h"
#include "menu/shell/skeeto_menu_discovery.h"
#include "menu/shell/skeeto_menu_discovery_descriptions.h"
#include "menu/shell/skeeto_menu_catalog.generated.inc"
int g_menuPage=0,g_menuSub=0,g_navMenuSel=0,g_radarMenuSel=0,g_vmSelected=0,mixerEntries=0;
void SoundVolumeMenuResetSelection(){++mixerEntries;}
bool g_menuVisible=true,g_menuParked=false;
int g_menuChoiceDigit=0;
int MenuChoiceDigit(){return g_menuChoiceDigit;}
void MenuClearChoice(){g_menuChoiceDigit=0;}
static std::atomic<DWORD> g_menuBracketPendingAt{0};
DWORD g_menuCmdStamp=0,g_menuIgnoreOpenUntil=0;void* g_engine=reinterpret_cast<void*>(1);
bool EngInGame(){return true;}bool EngConnected(){return true;}bool SkeetoFeaturesOn(){return true;}
void Log(const char*,...){}
#include "bus/helpers/skeeto_surf_helpers.h"
SurfDefaultText g_surfDefaultText{};
int g_sktFontEpoch=1;int g_menuClientCw=1920,g_menuClientCh=1080;float g_menuScale=1;
MenuStyle g_menuStyle{};
int actions=0,refresh=0,measurements=0,searchClicks=0;int g_menuDiscoveryAnchor=-1;
std::atomic_bool g_mainUiMenuContext{false},g_mainUiInputReady{true};

int NavMenuPageFirstSetting(int,int sub){return sub*9;}
void RadarMenuEnter(){g_radarMenuSel=g_menuSub*9;}
int RadarMenuSelectionForReturn(){return g_radarMenuSel;}
int ViewModelMenuPageSelection(int sub){return sub;}
void ViewModelMenuSyncSubPage(int){}
void CareerArchiveRefresh(){++refresh;}
int xhairRefreshes=0;
void TexXhairRefreshList(){++xhairRefreshes;}
int MenuDesignLineH(){return g_menuStyle.font+4;}
int MenuFooterReserve(){return MenuDesignLineH()+24;}
int MenuTextDesignW(const wchar_t* s){++measurements;return int(wcslen(s))*9;}
unsigned active=0,nextTicket=0;skedit::Result nextResult=skedit::Result::Editing;wchar_t input[65]{};
unsigned skedit::Begin(const wchar_t* seed,int limit){
 assert(limit==64);if(active)return 0;wcscpy_s(input,seed);return active=++nextTicket;
}
void skedit::Suspend(unsigned ticket){assert(active==ticket);}
static DWORD menuClock=1000;
#define GetTickCount() menuClock
static ULONGLONG noticeClock = 1000;
#define GetTickCount64() noticeClock
static void (*onEnd)();
void skedit::End(unsigned ticket){
 if(!ticket||active!=ticket)return;
 active=0;
 if(onEnd){auto run=onEnd;onEnd=nullptr;run();}
}
skedit::Result skedit::Read(unsigned request,wchar_t* out,int cap,bool focused){
 assert(focused!=g_menuParked);
 assert(request==active);wcscpy_s(out,cap,input);
 auto result=nextResult;nextResult=skedit::Result::Editing;return result;
}
void MenuChrome::SearchField(unsigned ticket,int,int,int n)const{assert(ticket==active&&n<=64);}
void MenuProcessKey(int);
void MenuReturnReset();
void SupplyScanFilterFreshEntry(){}
void MenuSetPositionEditing(bool){}
bool MenuPositionEditing(){return false;}
void MenuCancelHudHold(){}
void RadarMenuRestoreSelection(int selection){g_radarMenuSel=selection;}
void MenuReturnApplyPending(){}
'''

TEST = r'''
static int Find(const wchar_t* name,int page=-1){for(int i=0;i<_countof(kMenuDiscoveryEntries);++i)
 if(!wcscmp(kMenuDiscoveryEntries[i].nameZh,name)&&(page<0||kMenuDiscoveryEntries[i].target.page==page))return i;assert(false);return -1;}
static void Search(const wchar_t* text){wcscpy_s(input,text);nextResult=skedit::Result::Accepted;MenuDiscoveryPump();}
static void Select(int entry){g_menuSearch.results[0]={entry,0};g_menuSearch.count=1;g_menuSub=0;MenuProcessKey(2);}
static int paintedBottom=0;
static std::vector<std::wstring> drawn;
void MenuPagePaint::Line(int y, MenuRowStyle, const wchar_t* text, COLORREF) const {
 paintedBottom = (std::max)(paintedBottom, y + MenuDesignLineH());
 drawn.emplace_back(text);
}
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() {hasFooter=true;}
void MenuPagePaint::PageNav(int pages) {footerPages=pages;pageNavDrawn=true;}
static void Paint(){
 drawn.clear();
 paintedBottom=0;
 MenuChrome chrome{};
 const bool themed=false;
 MenuPagePaint ui{chrome,themed,0,0,0,0,0,0,0,0,0};
 MenuDiscoveryPaint(ui);
 assert(ui.hasFooter==!active && ui.pageNavDrawn==!active);
 if(!active)assert(ui.footerPages==MenuDiscoveryPageCount());
}
int main(){
 g_menuStyle.font=18;
 // New search cancel restores original root subpage, preserving the previous query.
 constexpr int searchKey=3;
 g_menuSub=0;active=++nextTicket;MenuProcessKey(searchKey);assert(g_menuPage==0&&g_menuReturnDepth==0&&searchClicks==0);active=0;
 MenuProcessKey(searchKey);assert(active&&g_menuPage==kMenuPageSearch&&g_menuReturnDepth==1);assert(searchClicks==1);
 // The dialog keeps ordinary keys parked. Only cancellation may follow the return frame.
 nextResult=skedit::Result::Cancelled;NativeDialog();
 onEnd=[]{
  assert(!active&&!g_menuSearchRequest&&g_menuParked);
  MenuDiscoveryPump();MenuProcessKey(0);
  assert(g_menuPage==kMenuPageSearch&&g_menuReturnDepth==1);
 };
 MenuDiscoveryPump();
 assert(!onEnd&&g_menuVisible&&g_menuParked&&g_menuPage==0&&g_menuReturnDepth==0&&searchClicks==1);
 MenuProcessKey(1);assert(g_menuPage==0);
 g_menuParked=false;
 MenuProcessKey(1);assert(g_menuPage==kMenuPagePhilosophy&&g_menuSub==0&&!active);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageRoot&&g_menuSub==0&&g_menuReturnDepth==0);
 MenuProcessKey(2);assert(g_menuPage==kMenuPageSponsor&&!active);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageRoot&&g_menuSub==0&&g_menuReturnDepth==0);
 MenuProcessKey(searchKey);Search(L"viewmodel 镜像");assert(g_menuSearch.count>0);
 // A parked menu retains the draft and may consume an already confirmed result.
 MenuProcessKey(1);wcscpy_s(input,L"viewmodel 镜像");nextResult=skedit::Result::Accepted;
 NativeDialog();assert(g_menuSearchRequest);auto ready=nextResult;nextResult=skedit::Result::Editing;MenuDiscoveryPump();assert(g_menuSearchRequest);nextResult=ready;MenuDiscoveryPump();assert(!wcscmp(g_menuSearch.query,L"viewmodel 镜像"));g_menuParked=false;
 const int mirror=Find(L"全局镜像反转",kMenuPageViewModel);
 Select(mirror);assert(g_menuPage==kMenuPageViewModel&&g_menuSub==0);
 assert(actions==0&&wcsstr(MenuDiscoveryHeading(L"title"),L"[2]"));
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&!wcscmp(g_menuSearch.query,L"viewmodel 镜像"));
 // Search starts a fresh mixer selection even when the result opens its final page.
 assert(mixerEntries==0);
 Select(Find(L"命中反馈音量",kMenuPageSoundVolume));
 assert(g_menuPage==kMenuPageSoundVolume&&g_menuSub==2&&mixerEntries==1);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch);
 // Opening a category from search must populate it without changing the active texture.
 MenuSearchIndex crosshairSearch(kMenuDiscoveryEntries);
 for(const auto* query:{L"BO6",L"BO7"}){
  crosshairSearch.Search(query);
  assert(crosshairSearch.count && crosshairSearch.results[0].index==Find(L"分类",kMenuPageTextureCrosshair));
  Select(crosshairSearch.results[0].index);
  assert(g_menuPage==kMenuPageTextureCrosshair&&actions==0);
  MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch);
 }
 assert(xhairRefreshes==2);
 // Reordered feedback rows still use their visible digits when located from search.
 Select(Find(L"命中头部反馈",kMenuPageHitFeedback));
 assert(g_menuPage==kMenuPageHitFeedback&&g_menuSub==1&&actions==0&&wcsstr(MenuDiscoveryHeading(L"title"),L"[9]"));
 MenuProcessKey(0);
 Select(Find(L"投掷喊话替换",kMenuPageHitFeedback));
 assert(g_menuPage==kMenuPageHitFeedback&&g_menuSub==1&&actions==0&&wcsstr(MenuDiscoveryHeading(L"title"),L"[6]"));
 MenuProcessKey(0);
 Select(Find(L"反馈音量",kMenuPageHitFeedback));
 assert(g_menuPage==kMenuPageHitFeedback&&g_menuSub==0&&actions==0&&wcsstr(MenuDiscoveryHeading(L"title"),L"[3]"));
 MenuProcessKey(0);
 Select(Find(L"3D 伤害数字与击杀计数",kMenuPageDamageKillHud));
 assert(g_menuPage==kMenuPageDamageKillHud&&g_menuSub==0&&actions==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch);
 Select(Find(L"自由组合（图标 / 配音）",kMenuPageFeedbackPicker));
 assert(g_menuPage==kMenuPageFeedbackPicker&&g_menuSub==0&&actions==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch);
 Select(Find(L"CF 生化 / 挑战反馈",kMenuPageCfFeedback));
 assert(g_menuPage==kMenuPageCfFeedback&&g_menuSub==0&&actions==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch);
 Select(Find(L"HUD 优先显示 Steam 头像",kMenuPageHudSteamAvatars));
 assert(g_menuPage==kMenuPageHudSteamAvatars&&g_menuSub==0&&actions==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch);
 Select(Find(L"原版生还者血条优先显示 Steam 头像",kMenuPageHudSteamAvatars));
 assert(g_menuPage==kMenuPageHudSteamAvatars&&g_menuSub==0&&actions==0&&wcsstr(MenuDiscoveryHeading(L"title"),L"[2]"));
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch);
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
 nextResult=skedit::Result::PasteRejected;MenuDiscoveryPump();assert(active==owned&&g_menuSub==3);
 wcscpy_s(input,L"  viewmodel  镜像 ");MenuDiscoveryPump();
 assert(g_menuSearch.count==savedCount&&g_menuSub==3&&!*g_menuSearch.query);
 assert(!wcscmp(s_preview.query,L"viewmodel 镜像")&&s_preview.count>0);
 const unsigned revision=g_menuDiscoveryRevision;MenuDiscoveryPump();assert(g_menuDiscoveryRevision==revision);
 MenuProcessKey(2);assert(g_menuPage==kMenuPageSearch&&g_menuSub==3&&actions==0);
 wcscpy_s(input,L"不存在的结果");MenuDiscoveryPump();assert(!s_preview.count);
 nextResult=skedit::Result::Cancelled;MenuDiscoveryPump();assert(g_menuSub==3&&g_menuSearch.count==savedCount);
 active=++nextTicket;MenuProcessKey(1);assert(active&&!g_menuSearchRequest);active=0;
 // #31: repeated valid picks return automatically, never grow history.
 Select(Find(L"战斗增强与视听优化"));assert(g_menuPage==kMenuPageCombatVisual);
 const int combatDepth=MenuReturnDepth();
 MenuProcessKey(8);assert(g_menuPage==kMenuPageSafeMusic);
 for(int i=0;i<24;++i){
  MenuProcessKey(3);assert(g_menuPage==kMenuPageSafeMusicList);
  MenuNavigate(kMenuPageSafeMusicList,1);
  MenuProcessKey(4);assert(g_menuPage==kMenuPageSafeMusicList&&musicSaves==i);
  MenuProcessKey(i%3+1);
  assert(selectedTrack==9+i%3&&musicSaves==i+1&&g_menuPage==kMenuPageSafeMusic);
  assert(MenuReturnDepth()==combatDepth+1);
 }
 MenuProcessKey(0);assert(g_menuPage==kMenuPageCombatVisual&&MenuReturnDepth()==combatDepth);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch);
 // A root action is only located, including the root's native close/back exception.
 const int changelog=Find(L"打开 Skeeto 更新日志");Select(changelog);assert(g_menuPage==0&&actions==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&g_menuVisible);
 // Query/classification snapshots share the existing return stack, even with nested searches.
 Select(changelog);g_menuSub=0;MenuProcessKey(searchKey);Search(L"不存在的结果");assert(!g_menuSearch.count);
 MenuProcessKey(0);MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&g_menuSearch.count==savedCount&&!g_menuSearch.query[0]);
 MenuProcessKey(0);assert(g_menuPage==0);g_menuSub=0;MenuProcessKey(searchKey);assert(active);g_menuPage=kMenuPageSearch;g_menuSub=0;
 g_menuSearch.Search(L"");++g_menuDiscoveryRevision;
 Paint();Paint(); // warm layout + text cache
 int measured=measurements;
 for(int i=0;i<100;++i)Paint();assert(measurements==measured); // cached, no list measurements every frame
 for(bool en:{false,true})for(int font:{14,18,30}){g_uiEnglish=en;g_menuStyle.font=font;Paint();}
 g_menuClientCh=720;g_menuScale=2;Paint();
 assert(paintedBottom+MenuFooterReserve()+MenuDesignLineH()+10<=(g_menuClientCh-2*kMenuMargin)/g_menuScale);
 g_menuClientCh=1080;g_menuScale=1;g_menuStyle.font=18;Paint();
 MenuProcessKey(0);g_menuSub=0;MenuProcessKey(searchKey);assert(active);g_menuVisible=false;MenuDiscoveryPump();assert(!active&&!g_menuSearchRequest);
 // Back from a search result restores the query and the result page, even after the
 // target turned a subpage and the live query changed.
 g_menuClientCh=1080;g_menuScale=1;g_menuVisible=false;g_menuParked=false;g_menuIgnoreOpenUntil=0;MenuReturnReset();
 MenuOpenPage(kMenuPageSearch);assert(g_menuPage==kMenuPageSearch&&g_menuSub==0);
 wcscpy_s(input,L"HUD");g_menuSearchRequest=active=++nextTicket;g_menuSearchNewRequest=false;nextResult=skedit::Result::Accepted;MenuDiscoveryPump();
 assert(g_menuSearch.count>kMenuDiscoveryPerPage&&!wcscmp(g_menuSearch.query,L"HUD"));
 MenuNavigate(kMenuPageSearch,1);const int hits=g_menuSearch.count;
 const auto picked=kMenuDiscoveryEntries[g_menuSearch.results[kMenuDiscoveryPerPage].index].target;
 MenuProcessKey(2);assert(g_menuPage==picked.page&&g_menuSub==picked.sub&&MenuDiscoveryAnchor()>=0);
 g_menuChoiceDigit=3;MenuNavigate(g_menuPage,g_menuSub+1);assert(g_menuChoiceDigit==0);
 g_menuSearch.Search(L"viewmodel");
 MenuProcessKey(0);assert(g_menuPage==kMenuPageSearch&&g_menuSub==1&&g_menuSearch.count==hits&&!wcscmp(g_menuSearch.query,L"HUD"));
 // Reopening starts at subpage 0 with no highlight, whatever the last visit left behind.
 auto reopen=[](){g_menuIgnoreOpenUntil=0;MenuToggle();assert(!g_menuVisible);g_menuIgnoreOpenUntil=0;MenuToggle();assert(g_menuVisible);};
 MenuProcessKey(2);MenuNavigate(g_menuPage,2);reopen();
 assert(g_menuPage==0&&g_menuSub==0&&g_menuReturnDepth==0&&MenuDiscoveryAnchor()==-1);
 MenuNavigate(kMenuPageRoot,2);reopen();assert(g_menuPage==0&&g_menuSub==0);
 MenuNavigate(kMenuPageHitFeedback,1);g_menuIgnoreOpenUntil=0;MenuOpenPage(kMenuPageHitFeedback);assert(!g_menuVisible);
 g_menuIgnoreOpenUntil=0;MenuOpenPage(kMenuPageHitFeedback);assert(g_menuVisible&&g_menuPage==kMenuPageHitFeedback&&g_menuSub==0);
 g_menuIgnoreOpenUntil=0;g_menuParked=true;MenuOpenPage(kMenuPageRoot);assert(g_menuVisible&&!g_menuParked&&g_menuPage==kMenuPageRoot);
 g_menuIgnoreOpenUntil=0;MenuOpenPage(kMenuPageHitFeedback);assert(g_menuVisible&&g_menuPage==kMenuPageHitFeedback);
 // Ending the edit can dispatch window messages before a direct binding finishes.
 MenuNavigate(kMenuPageRoot);MenuProcessKey(searchKey);assert(active&&MenuReturnDepth()==1);
 g_menuIgnoreOpenUntil=0;g_menuBracketPendingAt=menuClock-5;
 onEnd=[]{
  assert(!g_menuSearchRequest&&!g_menuBracketPendingAt&&g_menuCmdStamp==menuClock);
  menuClock+=17;
  MenuDiscoveryPump();
 };
 MenuOpenPage(kMenuPageHitFeedback);
 assert(!onEnd&&!active&&g_menuCmdStamp==menuClock&&g_menuIgnoreOpenUntil==menuClock+200);
 assert(g_menuVisible&&!g_menuParked&&g_menuPage==kMenuPageHitFeedback&&MenuReturnDepth()==0);
 // Interrupting an edit releases the ticket without replacing the saved search.
 // Preview rows must not survive when direct navigation reopens the same subpage.
 g_menuIgnoreOpenUntil=0;MenuOpenPage(kMenuPageSearch);MenuProcessKey(1);Search(L"HUD");
 assert(g_menuPage==kMenuPageSearch && !g_menuSub && g_menuSearch.count>5);
 const auto selectedHud=kMenuDiscoveryEntries[g_menuSearch.results[0].index].target;
 Paint(); const auto committed=drawn;
 assert(committed.size()>=6 && committed[3].find(L"[2]")==0);
 MenuProcessKey(1);wcscpy_s(input,L"镜像");nextResult=skedit::Result::Editing;MenuDiscoveryPump();
 Paint();assert(active&&drawn.size()>=6&&drawn[3].find(L"[2]")!=0);
 g_menuIgnoreOpenUntil=0;MenuOpenPage(kMenuPageHitFeedback);assert(!active);
 g_menuIgnoreOpenUntil=0;MenuOpenPage(kMenuPageSearch);
 Paint();assert(drawn==committed);
 int cachedMeasurements=measurements;
 for(int i=0;i<100;++i)Paint();
 assert(measurements==cachedMeasurements);
 MenuProcessKey(2);assert(g_menuPage==selectedHud.page && g_menuSub==selectedHud.sub);
 // Busy and failed notices last four seconds even across the old 32-bit zero deadline.
 MenuNavigate(kMenuPageRoot);MenuReturnReset();
 const wchar_t* original=L"Original";
 noticeClock=0x100000000ULL-4000; active=++nextTicket;
 assert(!MenuDiscoveryRequest(true)); active=0;
 const auto* busy=MenuDiscoveryHeading(original);assert(busy!=original);
 noticeClock+=3999;assert(!wcscmp(MenuDiscoveryHeading(original),busy));
 ++noticeClock;assert(MenuDiscoveryHeading(original)==original);
 assert(MenuDiscoveryRequest(true));nextResult=skedit::Result::Failed;MenuDiscoveryPump();
 const auto* failed=MenuDiscoveryHeading(original);assert(failed!=original&&wcscmp(failed,busy));
 noticeClock+=0x80004000ULL;assert(MenuDiscoveryHeading(original)==original);
 // A full return stack is dropped rather than reused: back falls to the page's own target.
 MenuReturnReset();MenuNavigate(kMenuPageRoot);g_menuReturnDepth=kMenuReturnStackCapacity;
 MenuProcessKey(1);assert(g_menuPage==kMenuPagePhilosophy&&g_menuReturnDepth==0);
 MenuProcessKey(0);assert(g_menuPage==kMenuPageRoot&&g_menuReturnDepth==0);
 g_menuParked=true;MenuToggle();assert(!g_menuVisible&&!g_menuParked);
 puts("PASS: production navigation, passive jumps, row anchors, nested history, pagination, query cancel/busy/close and Paint cache");
}
'''


class Navigation(unittest.TestCase):
    def test_production_navigation(self):
        spec = importlib.util.spec_from_file_location("generator", ROOT / "tools/generate_menu_discovery.py")
        gen = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(gen)
        root_keys = locate("skeeto_menu_shell_pages.cpp").read_text(encoding="utf-8-sig")
        input_runtime = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")
        discovery = locate("skeeto_menu_discovery_runtime.cpp").read_text(encoding="utf-8-sig")
        discovery_body = discovery[discovery.index("using MenuSearchIndex"):]
        fixture = PRELUDE
        fixture += '#include "menu/shell/skeeto_menu_page.h"\n'
        fixture += '#include "menu/shell/skeeto_menu_shell_pages.h"\n'
        fixture += 'MenuReturnFrame g_menuReturnStack[kMenuReturnStackCapacity]{};int g_menuReturnDepth=0;\n'
        fixture += 'void MenuReturnReset(){g_menuReturnDepth=0;g_menuDiscoveryAnchor=-1;}\n'
        fixture += 'int MenuDiscoveryAnchor(){return g_menuDiscoveryAnchor;}\n'
        fixture += 'void MenuDiscoverySetAnchor(int anchor){g_menuDiscoveryAnchor=anchor;}\n'
        fixture += 'MenuReturnFrame* MenuReturnStackSlot(int depth){return depth>=0&&depth<kMenuReturnStackCapacity?&g_menuReturnStack[depth]:nullptr;}\n'
        fixture += 'int MenuReturnDepth(){return g_menuReturnDepth;}void MenuReturnSetDepth(int d){g_menuReturnDepth=d;}\n'
        fixture += 'void EngClientCmd(const char*){++searchClicks;}\n'
        fixture += block(input_runtime, r'^static void MenuStartAtPage\(') + '\n'
        fixture += 'static void MenuRequestPage(int target,bool toggle){' + gen.body(input_runtime, r'^static void MenuRequestPage\(int target, bool toggle\)\s*\{') + '}\n'
        fixture += 'void MenuToggle(){' + gen.body(input_runtime, r'^void MenuToggle\(\)\s*\{') + '}\n'
        fixture += 'void MenuOpenPage(int target){' + gen.body(input_runtime, r'^void MenuOpenPage\(int target\)\s*\{') + '}\n'
        fixture += 'bool SkeetoOpenRootDoc(const char*,const wchar_t*){++actions;return true;}\n'
        fixture += 'bool MenuShellRootKey(int digit){' + gen.body(root_keys, r'^bool MenuShellRootKey\(int digit\)\s*\{') + '}\n'
        fixture += 'int MenuShellRootSubForTargetPage(int targetPage){' + gen.body(root_keys, r'^int MenuShellRootSubForTargetPage\(int targetPage\)\s*\{') + '}\n'
        music = locate("skeeto_safe_music_menu.cpp").read_text(encoding="utf-8-sig")
        fixture += '#include "menu/pages/skeeto_safe_music_menu.h"\n'
        fixture += 'int selectedTrack=-1,musicSaves=0;int SafeMusicCatalogEntryCount(){return 12;}\n'
        fixture += 'void SafeMusicSelectTrack(int index){selectedTrack=index;}void SafeMusicLeaveMenu(){}\n'
        fixture += 'bool SafeMusicApplyMenuAction(SafeMusicMenuAction,int){return false;}void SaveSettings(){++musicSaves;}\n'
        fixture += 'bool MenuSelectChoice(int){return true;}\n'
        fixture += 'bool SafeMusicMenuKey(int digit){' + gen.body(music, r'^bool SafeMusicMenuKey\(int digit\)\s*\{') + '}\n'
        fixture += 'void MenuProcessKeyImpl(int digit){if(g_menuPage==kMenuPageSearch){MenuDiscoveryKey(digit);return;}if(g_menuPage==kMenuPageCombatVisual&&digit==8){MenuNavigate(kMenuPageSafeMusic);return;}if(SafeMusicMenuKey(digit)||MenuShellRootKey(digit))return;else if(digit==0)MenuNavigate(0);else ++actions;}\n'
        dispatch = locate("skeeto_menu_route_dispatch.cpp").read_text(encoding="utf-8-sig")
        fixture += 'void MenuNavigate(int page,int sub,int navSelection,int anchor){' + gen.body(dispatch, r"^void MenuNavigate\(int page, int sub, int navSelection, int anchor\)\s*\{") + '}\n'
        fixture += block(input_runtime, r'^void MenuReturnFromSearch\(') + '\n'
        fixture += block(input_runtime, r'^void MenuParkInput\(') + '\n'
        fixture += discovery_body
        fixture += 'void MenuForceClose(){' + gen.body(input_runtime, r'^void MenuForceClose\(') + '}\n'
        fixture += 'void MenuSuspendInput(){' + gen.body(input_runtime, r'^void MenuSuspendInput\(') + '}\n'
        fixture += 'void NativeDialog(){g_mainUiMenuContext=true; MenuSuspendInput(); assert(g_menuParked); g_mainUiMenuContext=false;}\n'
        fixture += 'void MenuProcessKey(int digit){' + gen.body(input_runtime, r'^(?:static )?void MenuProcessKey\(int digit\)\s*\{') + '}\n' + TEST
        with tempfile.TemporaryDirectory(prefix="skeeto-find-navigation-") as tmp:
            folder = Path(tmp)
            cpp = write_cpp(folder / "fixture.cpp", fixture)
            exe = folder / "fixture.exe"
            compile_cpp([cpp], exe, flags=(*CPP17, '/W4', '/WX', '/wd4505', '/wd4702'), includes=[CORE], libs=['user32.lib'])
            result = run_fixture(exe)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            print(result.stdout.strip())


if __name__ == "__main__":
    unittest.main()
