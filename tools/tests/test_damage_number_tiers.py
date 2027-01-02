"""Capture real damage-number Surface draws; this is not an in-game visual test."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture
import re
import tempfile

from test_support.harness import ROOT, block


def run():
    proxy = (ROOT / "src/skeeto/core/clientux/combat/skeeto_client_dmg_num.cpp").read_text(encoding="utf-8")
    bus = (ROOT / "src/skeeto/core/settings/skeeto_client_visual_settings.cpp").read_text(encoding="utf-8")
    header = (ROOT / "src/skeeto/core/settings/skeeto_client_visual_settings.h").read_text(encoding="utf-8")
    health = (CORE / "clientux/combat/skeeto_si_health.cpp").read_text(encoding="utf-8")
    local = (CORE / "clientux/system/skeeto_local_play.cpp").read_text(encoding="utf-8")
    surface = (CORE / "bus/helpers/skeeto_surf_helpers.cpp").read_text(encoding="utf-8")
    surface_h = (CORE / "bus/helpers/skeeto_surf_helpers.h").read_text(encoding="utf-8")

    def menu_case(file, case):
        src = (CORE / "menu/pages" / file).read_text(encoding="utf-8")
        key = block(src, r"^(?:static )?bool \w+MenuKey(?:Impl)?\(")
        return key.split(f"case {case}:", 1)[1].split("break;", 1)[0]

    constants = header[header.index("constexpr int kDmgNumSizeN"):header.index("int ClientDmgNumFontPx()")]
    settings = header[header.index("enum class DmgNumMotion"):header.index("extern DmgNumMotion")] + constants + bus[bus.index("const int kDmgNumSizeVals"):bus.index("static bool g_clientVisualDirectorHudLoaded")]
    settings = settings.replace("SceneViewSettings g_sceneView;", "")
    source = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>
#include "clientux/combat/skeeto_damage_events.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
static DWORD clockNow=1000;
#define GetTickCount() clockNow
#define SkeetoAnimationMs() clockNow
static std::atomic_bool g_run{true};
static void* g_engine=(void*)1;
static void* g_surf=(void*)1;
static bool g_menuVisible=false,g_menuParked=false;
static bool g_optClientInfectedHp=false;
#include "clientux/combat/skeeto_si_focus.h"
static SiHealthBar s_hpBar;
static int g_offOrigin=-1,g_hudFontTall=12;
static unsigned long g_dmgFont=1,g_hudFont=3,g_dmgCritFont=2;
static unsigned long g_dmgFriendlyFireFont=4;
static int g_dmgFontTall=24,g_dmgCritFontTall=34;
static int g_dmgFriendlyFireFontTall=48;
static int criticalFontRequests=0,friendlyFireFontRequests=0;
static bool SkeetoFeaturesOn(){return true;}
static bool EngInGame(){return true;}
static bool MenuEnsureSurf(){return true;}
static void SurfEnsureDmgFont(){}
static void HudStatusEnsureFont(){}
static int SurfTextWFont(unsigned long,const wchar_t* text){return 8*int(wcslen(text));}
static void SurfEnsureDmgCritFont(){++criticalFontRequests;}
static void SurfEnsureFriendlyFireDmgFont(){++friendlyFireFontRequests;}
static void ClientDmgNumOnSizeChanged(){}
static void* EntGet(int){return nullptr;}
static bool IsExec(void*){return true;}
#include "test_support/hud_visibility.h"
#include "hud/shared/skeeto_world_hud_scale.h"
struct SurfOwnedHudFont {};
static constexpr int kFontFlagAntiAlias=1,kFontFlagDropShadow=2,kFontFlagOutline=4;
static unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&,int px,int,int,const char*){return 100+px;}
bool EngWorldToScreen(const float* p,float* x,float* y,int,int,float* depth){
    if (depth) *depth = 640.f;
    *x=400;*y=300-p[2];return true;
}
static constexpr int kDmgPalN=1;
static const int kDmgPal[kDmgPalN][3]={{80,200,240}};
struct Draw {std::wstring text;unsigned long font;int r,g,b,x,y;};
static std::vector<Draw> draws;
static unsigned long currentFont=0;
static int currentR=0,currentG=0,currentB=0,currentX=0,currentY=0;
static int screenWidth=1920,screenHeight=1080,sizeReads=0,tipX=-1;
static bool sizeAvailable=false;
static ULONGLONG s_characterNoticeUntil=1000;
#define GetTickCount64() clockNow
static wchar_t s_characterNotice[160]=L"A";
static void SurfTextAt(unsigned long,int x,int,COLORREF,const wchar_t*){tipX=x;}
static void __fastcall FakeSize(void*,void*,int* w,int* h){
 ++sizeReads; *w=screenWidth; *h=screenHeight;
}
static void __fastcall FakeFont(void*,void*,unsigned long f){currentFont=f;}
static void __fastcall FakeColor(void*,void*,int r,int g,int b,int){currentR=r;currentG=g;currentB=b;}
static void __fastcall FakePos(void*,void*,int x,int y){currentX=x;currentY=y;}
static void __fastcall FakePrint(void*,void*,const wchar_t* text,int len,int){
 draws.push_back({std::wstring(text,len),currentFont,currentR,currentG,currentB,currentX,currentY});
}
static void* VGet(void*,int slot){
 switch(slot){case 35:return sizeAvailable ? (void*)FakeSize : nullptr;case 17:return (void*)FakeFont;
 case 19:return (void*)FakeColor;case 20:return (void*)FakePos;case 22:return (void*)FakePrint;}
 return nullptr;
}
'''
    source += "\n".join([
        next(line for line in surface_h.splitlines() if line.startswith("constexpr int kVmtSurfGetScreenSize ")),
        block(surface_h, r"^struct SurfScreenPaintCacheScope ") + ";",
        surface[surface.index("static thread_local bool g_surfScreenPaintCacheActive"):
                surface.index("SurfScreenPaintCacheScope::SurfScreenPaintCacheScope()")],
        block(surface, r"^SurfScreenPaintCacheScope::SurfScreenPaintCacheScope\("),
        block(surface, r"^SurfScreenPaintCacheScope::~SurfScreenPaintCacheScope\("),
        block(surface, r"^bool SurfGetScreenSize\("),
        block(local, r"^static void PaintCharacterNotice\("),
        block(health, r"^bool SiHealthBarCovers\("),
        block(health, r"^void SiHealthInfectedHpPaint\(").split("if (!s_hpBar.slot)", 1)[0] + "}",
    ]) + "\n"
    source += proxy[proxy.index("bool g_optClientDmgNum ="):proxy.index("static int g_dmgPalLast")]
    source += settings + "\n".join([
        block(proxy, r"^void ClientUxDmgReset\("),
        block(proxy, r"^void ClientDmgNumToggle\("),
        block(proxy, r"^void ClientUxPaintDmgNums\("),
        "void ToggleInfected() {" + menu_case("skeeto_client_dmg_num_menu.cpp", "ClientDmgNumMenuAction::Toggle") + "}",
        "void ToggleFriendly() {" + menu_case("skeeto_world_hud_menu.cpp", "WorldHudMenuAction::ToggleFriendlyFireDamage") + "}",
    ])
    source += r'''
static bool ParseThresholdLine(const char* line){
 int v=0;
 if(sscanf(line,"client_dmg_crit_thresh=%d",&v)==1){
  if(v<0)v=0;if(v>=kDmgCritThreshN)v=kDmgCritThreshN-1;
  g_optClientDmgCritThresh=v;return true;
 }
 if(sscanf(line,"client_dmg_crit_thresh2=%d",&v)==1){
  if(v<0)v=0;if(v>=kDmgCritThresh2N)v=kDmgCritThresh2N-1;
  g_optClientDmgCritThresh2=v;return true;
 }
 return false;
}
'''
    source += r'''
static void Check(int damage,const wchar_t* text,int tier){
 draws.clear();criticalFontRequests=0;g_dmgN=1;g_optClientDmgNum=true;
 g_dmg[0]={1,damage,0,0,0,40,0,clockNow-10,0};
 ClientUxPaintDmgNums();assert(!draws.empty());
 const auto& core=draws.back();
 assert(core.text==text);assert(core.font==(tier?2u:1u));
 assert(draws.size()==(tier?5u:2u));
 assert(criticalFontRequests==(tier?1:0));
 if(tier==2)assert(core.r==255&&core.g==64&&core.b==64);
 if(tier==1)assert(core.r==255&&core.g==220&&core.b==48);
 if(tier==0)assert(core.r==80&&core.g==200&&core.b==240);
}
int main(){
 assert(!g_optClientDmgNum && !g_optWorldFriendlyFireDmgNum);
 ToggleInfected(); ToggleFriendly();
 for (bool friendly : {false, true}) {
  g_dmgN=kDmgMax;
  for(int i=0; i<kDmgMax; ++i) {
   g_dmg[i].ent=i+1;
   g_dmg[i].friendlyFire=(i%6==0);
   g_dmg[i].siGeneration=unsigned(100+i);
  }
  const auto toggle=friendly ? ToggleFriendly : ToggleInfected;
  toggle();
  assert(g_optClientDmgNum==friendly && g_optWorldFriendlyFireDmgNum!=friendly);
  assert(g_dmgN==(friendly ? kDmgSiMax : kDmgFriendlyFireMax));
  int n=0;
  for(int i=0;i<kDmgMax;++i) {
   if((i%6==0)==friendly) continue;
   assert(g_dmg[n].ent==i+1 && g_dmg[n].siGeneration==unsigned(100+i));
   ++n;
  }
  for(int i=n;i<kDmgMax;++i) assert(!g_dmg[i].ent && !g_dmg[i].siGeneration);
  toggle();
  assert(g_optClientDmgNum && g_optWorldFriendlyFireDmgNum && g_dmgN==n);
 }
 ClientUxDmgReset();
 ToggleFriendly();
 // Exercise both Paint consumers. Failed reads are not cached. Re-entrant
 // Paint sees its own resolution and returns the outer scope to its prior size.
 g_dmgN=1;
 g_dmg[0]={1,21,0,0,0,40,0,clockNow-10,0};
 {
  SurfScreenPaintCacheScope paint;
  PaintCharacterNotice(); ClientUxPaintDmgNums();
  assert(tipX==-1 && draws.empty() && sizeReads==0);
  sizeAvailable=true; screenWidth=79;
  PaintCharacterNotice(); ClientUxPaintDmgNums();
  assert(tipX==-1 && draws.empty() && sizeReads==2);
  screenWidth=1920; PaintCharacterNotice(); ClientUxPaintDmgNums();
  assert(tipX==956 && !draws.empty() && sizeReads==3);
  {
   SurfScreenPaintCacheScope nested;
   screenWidth=1280; PaintCharacterNotice();
   assert(tipX==636 && sizeReads==4);
  }
  PaintCharacterNotice(); assert(tipX==956 && sizeReads==4);
 }
 {
  SurfScreenPaintCacheScope nextPaint;
  ClientUxPaintDmgNums(); PaintCharacterNotice();
  assert(tipX==636 && sizeReads==5);
 }
 {
  SurfScreenPaintCacheScope expired;
  tipX = -1;
  testWorldDisplay.hidden = true; PaintCharacterNotice(); testWorldDisplay.hidden = false;
  testHudVisibility.pauseSampling = true; PaintCharacterNotice(); testHudVisibility.pauseSampling = false;
  assert(s_characterNoticeUntil && tipX == -1 && sizeReads == 5);
  ++clockNow;
  for (int i = 0; i < 1000; ++i) { PaintCharacterNotice(); SiHealthInfectedHpPaint(); }
  assert(!s_characterNoticeUntil && tipX == -1 && sizeReads == 5);
  g_optClientInfectedHp = true;
  SiHealthInfectedHpPaint(); ClientUxPaintDmgNums();
  assert(tipX == -1 && sizeReads == 6);
  g_optClientInfectedHp = false;
  --clockNow;
 }
 screenWidth=1920;
 ClientVisualSettingsClampDmgCrit();assert(ClientDmgCritThreshValue()==100&&ClientDmgCritThresh2Value()==200);
 Check(99,L"99",0);Check(100,L"100!",1);Check(200,L"200!",1);
 Check(201,L"201!!!",2);Check(9999,L"9999!!!",2);
 g_optClientDmgCritThresh=0;Check(9999,L"9999",0);
 g_optClientDmgNum=false;draws.clear();ClientUxPaintDmgNums();assert(draws.empty()&&g_dmgN==0);
 // All valid and malformed indices: consistent display, ordered thresholds and exact boundaries.
 const int firstValues[]={0,50,80,100,150,200};
 const int secondValues[]={100,150,200,250,300,400,500};
 const int damageValues[]={0,49,50,79,80,99,100,149,150,199,200,201,249,250,251,
  299,300,301,399,400,401,499,500,501,9999};
 int classifications=0;
 for(int a=-3;a<9;++a)for(int b=-3;b<10;++b){
  g_optClientDmgCritThresh=a;g_optClientDmgCritThresh2=b;
  const int first=firstValues[a<0?0:a>5?5:a];
  const int rawSecond=secondValues[b<0?0:b>6?6:b];
  const int second=rawSecond<first?first:rawSecond;
  assert(ClientDmgCritThresh2Value()==second);
  ClientVisualSettingsClampDmgCrit();
  assert(ClientDmgCritThreshValue()==first&&ClientDmgCritThresh2Value()==second);
  assert(secondValues[g_optClientDmgCritThresh2]==second);
  for(int damage:damageValues){
   int expected=first==0||damage<first?0:damage>second?2:1;
   assert(ClientDmgCritTier(damage)==expected);++classifications;
  }
 }
 // Settings parsing is order-independent; normalization happens after all lines have loaded.
 for(int reverse=0;reverse<2;++reverse){
  g_optClientDmgCritThresh=3;g_optClientDmgCritThresh2=2;
  assert(ParseThresholdLine(reverse?"client_dmg_crit_thresh2=0":"client_dmg_crit_thresh=5"));
  assert(ParseThresholdLine(reverse?"client_dmg_crit_thresh=5":"client_dmg_crit_thresh2=0"));
  ClientVisualSettingsClampDmgCrit();assert(g_optClientDmgCritThresh2==2);
  Check(199,L"199",0);Check(200,L"200!",1);Check(201,L"201!!!",2);
 }
 assert(ParseThresholdLine("client_dmg_crit_thresh2=-1"));assert(g_optClientDmgCritThresh2==0);
 assert(ParseThresholdLine("client_dmg_crit_thresh2=999"));assert(g_optClientDmgCritThresh2==6);
 assert(!ParseThresholdLine("client_dmg_crit_thresh_other=1"));
 Check(500,L"500!",1);Check(501,L"501!!!",2);
 assert(skeeto_damage::FriendlyFireDamageFontPx(24)==48);
 auto checkFriendlyFire=[](int damage,const wchar_t* expected,int r,int g,int b){
  draws.clear();criticalFontRequests=0;friendlyFireFontRequests=0;
  g_dmgN=1;g_optClientDmgNum=false;g_optWorldFriendlyFireDmgNum=true;
  g_dmg[0]={1,damage,0,0,0,40,0,clockNow-10,0,true};
  ClientUxPaintDmgNums();assert(!draws.empty());
  const auto& core=draws.back();assert(core.text==expected);
  assert(core.font==4&&g_dmgFriendlyFireFontTall==2*g_dmgFontTall);
  assert(core.x==400-4*int(wcslen(expected)));
  assert(core.r==r&&core.g==g&&core.b==b);
  assert(friendlyFireFontRequests==1&&criticalFontRequests==0);
 };
 checkFriendlyFire(14,L"-14!",255,220,48);
 checkFriendlyFire(15,L"-15!!!",255,64,64);
 g_optWorldFriendlyFireDmgNum=false;draws.clear();g_dmgN=1;
 ClientUxPaintDmgNums();assert(draws.empty()&&g_dmgN==0);
 g_optClientDmgNum=true;
 g_optClientDmgCritThresh=0;
 auto position=[](DmgNumMotion motion,DWORD age,float angle=0.f){
  draws.clear();g_dmgN=1;g_dmgNumMotion=motion;
  g_dmg[0]={1,21,0,0,0,40,angle,clockNow-age,0,false};
  ClientUxPaintDmgNums();assert(!draws.empty());return draws.back();
 };
 const auto stillFirst=position(DmgNumMotion::Still,10);
 const auto stillLast=position(DmgNumMotion::Still,300);
 const auto riseFirst=position(DmgNumMotion::Rise,10);
 const auto riseLast=position(DmgNumMotion::Rise,300);
 const auto driftFirst=position(DmgNumMotion::Drift,10);
 const auto driftLast=position(DmgNumMotion::Drift,300);
 assert(stillFirst.x==stillLast.x && stillFirst.y==stillLast.y);
 assert(riseFirst.x==riseLast.x && riseLast.y<riseFirst.y);
 assert(driftLast.x-driftFirst.x>=45 && driftLast.y<driftFirst.y);
 g_optClientInfectedHp=true;
 s_hpBar.slot=1;s_hpBar.shownAt=clockNow-3400;
 for(float angle : {0.f,3.14f}){
  const auto start=position(DmgNumMotion::Drift,10,angle);
  const auto end=position(DmgNumMotion::Drift,300,angle);
  assert((angle>1.f ? start.x-end.x : end.x-start.x)>=45);
  assert(end.y<start.y);
 }
 std::printf("PASS: %d threshold classifications and both settings load orders\n",classifications);
 std::puts("PASS: actual damage-number draws, diagonal motion with health bar, and disabled state");
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-damage-tiers-") as temp:
        folder = Path(temp)
        cpp = write_cpp(folder / "fixture.cpp", source)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=(*CPP17, "/W4", "/WX", "/D_CRT_SECURE_NO_WARNINGS"), includes=[CORE])
        check_fixture(exe)

if __name__ == "__main__":
    run()
