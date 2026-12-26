"""Three-slice art, actual survivor card layout and bounded name fitting."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

source = r"""
#include "hud/team/skeeto_mate_alert_card.h"
#include "hud/team/skeeto_survivor_readout.h"
#include <cassert>
#include <cwchar>
#include <algorithm>
#include "hud/team/skeeto_team_roster.h"

constexpr int kTeamHudStyleCount=7, kTeamHudScaleMin=50, kTeamHudScaleMax=200;
int g_hudResolutionScalePct=100;
int g_teamHudStyle, scale;
int g_teamFontPx=22, g_teamFontSmPx=18, g_teamFontLgPx=34;
unsigned long g_teamFont=22, g_teamFontSm=18, g_teamFontLg=34;
bool g_menuVisible=false, g_menuParked=false;
bool atlas;
int titleEnd, statusStart, statusEnd, hpX, gearY, healthStart, healthEnd, healthY;
#define UiText(id, text) text
int TeamHudPx(int x) {return (std::max)(1,(x*scale*g_hudResolutionScalePct+5000)/10000);}
int titleY, titleBottom, hpBottom, lines, capacityCalls, items, gearEnd, ammoHeight, hpHeight;
bool hasAmmo;
unsigned long HudAcquireLayoutFont(int px, SurfOwnedHudFont& slot, int) {
 slot.linePx=px; return px;
}
int TeamHudFontPx(){return g_teamFontPx;}
bool HudMenuPage(int){return false;}
DWORD SkeetoAnimationMs(){return 10;}
COLORREF TeamHudCapColor(int){return RGB(255,95,96);}
COLORREF TeamHudCharColor(int){return RGB(107,237,191);}
const wchar_t* TeamHudPlayerSlotLabel(int){return L"Nick";}
void TeamHudDrawCornerTicks(int,int,int,int,COLORREF,int){}
void TeamHudPaintFaceAt(const TeamHudSlot&,int,int,int,int,bool){}
bool TeamHudLocalIsSpectating(){return false;}
bool TeamHudIsNade(int){return false;}
bool TeamHudIsKit(int){return false;}
bool TeamHudIsPills(int){return false;}
bool WeaponEntHasDualPistols(int){return false;}
int WepClipCapResolve(int,int) {++capacityCalls;return 40;}
COLORREF AmmoHudClipColor(int,int,COLORREF c){return c;}
void TeamHudDrawPrimaryIcon(int x,int y,int w,int,int){gearY=y;gearEnd=x+w;++items;}
void TeamHudDrawIcon(int x,int,int w,int,int,const char*) {
 assert(gearEnd<=x); gearEnd=x+w; ++items;
}
void TeamHudDrawIconEx(int x,int y,int w,int h,int k,const char*,bool,bool){TeamHudDrawIcon(x,y,w,h,k,nullptr);}
void TeamHudDrawWepIconLetterbox(int,int,int,int,int,const char*){assert(false);}
void SurfLine(int,int,int,int){++lines;}
void SurfColor(int,int,int,int){}
void SurfOutline(int,int,int,int){}
void SurfFill(int x0,int y0,int x1,int y1){assert(x0<=x1 && y0<=y1);}
int SurfTextWFont(unsigned long f,const wchar_t* text){return int(wcslen(text)) * f;}
void SurfTextAt(unsigned long f,int x,int y,COLORREF,const wchar_t* text) {
 if (gearY) {hasAmmo=true; gearEnd=x+SurfTextWFont(f,text);return;}
 if (*text >= L'0' && *text <= L'9') {hpX=x;hpBottom=y+f;}
 else if (statusStart) {titleEnd=x+SurfTextWFont(f,text);titleY=y;titleBottom=y+f;}
 else {statusStart=x;statusEnd=x+SurfTextWFont(f,text);}
}
namespace skfinish {
void Plate(int,int,int,int,COLORREF,int){}
void Meter(int x,int y,int w,int h,float frac,COLORREF,int){
 assert(w>0 && h>0 && frac>=0.f && frac<=1.f);
 if (frac == .5f){healthStart=x;healthEnd=x+w;healthY=y+h;}
}
int DigitsWidth(int h,const wchar_t* text){return int(wcslen(text))*h*2/3;}
bool Digits(int x,int y,int h,COLORREF,const wchar_t* t,int){
 if (!atlas || h<8) return false;
 if (gearY) {hasAmmo=true;ammoHeight=h;gearEnd=x+DigitsWidth(h,t);}
 else {hpHeight=h;hpX=x;hpBottom=y+h;}
 return true;
}
}
%CARD%
int main(){
 using namespace mate_card;
 using hud_text::FitText;
 const auto shortName=Measure(73,100,10,650);
 const auto longName=Measure(73,260,10,650);
 assert(shortName.width+160==longName.width);
 assert(shortName.left==79 && shortName.right==28);
 assert(shortName.left==longName.left && shortName.right==longName.right);
 const auto giant=Measure(73,800,10,240);
 assert(giant.width==240 && giant.textWidth==113);
 assert(giant.width>giant.left+giant.right);
 assert(Measure(73,100,10,120).width==0); // Cannot fit even a narrow text band.
 assert(Measure(146,100,20,650).left==158);
 auto measure=[](const wchar_t* s){return int(wcslen(s))*10;};
 wchar_t fit[12]=L"AB\U0001F600C";
 FitText(fit,30,measure);
 assert(wcscmp(fit,L"AB\u2026")==0); // Do not slice a surrogate pair.
 wchar_t shortText[8]=L"AB";
 FitText(shortText,30,measure);
 assert(wcscmp(shortText,L"AB")==0);
 wchar_t longNameText[72];
 wmemset(longNameText, L'A', 71); longNameText[71]=0;
 int calls=0;
 FitText(longNameText,0,[&](const wchar_t* t){++calls;return measure(t);});
 assert(!longNameText[0] && calls<=8);

 TeamHudSlot s{};
 s.present=true; s.incap=true; s.hp=150; s.revive=.62f;
 wcscpy_s(s.name,L"ABCDEFGHIJKLMOPQRSTUV");
 s.wep=TW_M16; s.side=TW_Pistol; s.clip=10; s.ammo=9999;
 s.nade=TW_Bile; s.kit=TW_Kit; s.pills=TW_Pills;
 const int bw[]={360,400,320,340,380,360,360}, bh[]={108,56,48,104,120,104,90};
 for(int pct:{65,100,135})
 for(int font:{22,72})
 for(scale=50;scale<=200;scale+=25)
 for(int mode=0;mode<2;++mode)
 for(g_teamHudStyle=0;g_teamHudStyle<kTeamHudStyleCount;++g_teamHudStyle) {
  g_hudResolutionScalePct=pct;
  g_teamFont=g_teamFontPx=(font*pct+50)/100;
  g_teamFontSm=g_teamFontSmPx=(std::max)(14,g_teamFontPx*5/6);
  g_teamFontLg=g_teamFontLgPx=(std::min)(36,g_teamFontPx+12);
  int w=0,h=0; TeamHudCardWHAtScale(&w,&h,scale);
  assert(w==TeamHudPx(bw[g_teamHudStyle]) && h==TeamHudPx(bh[g_teamHudStyle]));
  atlas=mode!=0;
  titleEnd=statusStart=statusEnd=hpX=gearY=healthY=hpHeight=0;
  titleY=titleBottom=hpBottom=lines=capacityCalls=items=gearEnd=0;hasAmmo=false;
  TeamHudPaintCard(s,0,0,0,w,h,false,false);
  assert(titleY>=0 && titleEnd>0 && titleEnd<statusStart && statusEnd<=w && hpX>0);
  assert(titleBottom<=h && hpBottom<=h);
  if (atlas) {
   assert(hpHeight>=kSurfOwnedFontMinPx);
   if (pct==100 && font==22 && scale==100 && g_teamHudStyle==0) assert(hpHeight==20);
  }
  assert(capacityCalls<=1);
  assert(gearEnd<=w && lines==(g_teamHudStyle==6 ? 6 : 0));
  if (gearY) {assert(gearY>=titleBottom && gearY>=hpBottom && gearY<h && items==5);}
  else assert(h<22);
  if (g_teamHudStyle!=4 && g_teamHudStyle!=3) assert(statusEnd<hpX);
  if (g_teamHudStyle!=3) {
   assert(healthY>0 && healthStart>0 && healthStart<healthEnd && healthEnd<=w);
   if (gearY && g_teamHudStyle!=1) assert(healthY<=gearY);
  }
 }
 // Exactly enough room for the weapons and all three consumables.
 // No visible ammunition means no weapon-capacity lookup.
 scale=g_hudResolutionScalePct=100;
 g_teamFontSm=g_teamFontSmPx=18;
 atlas=true;
 capacityCalls=items=gearY=0;hasAmmo=false;
 TeamHudPaintGear(s,0,24,56,28,26,196);
 assert(items==5 && !hasAmmo && capacityCalls==0 && gearEnd==196);
 capacityCalls=items=gearY=0;hasAmmo=false;
 TeamHudPaintGear(s,0,24,56,28,26,280);
 assert(items==5 && hasAmmo && capacityCalls==1 && gearEnd==280);
 assert(ammoHeight==16);
 // When space is tight, reduce only enough to retain the reserve.
 capacityCalls=items=gearY=ammoHeight=0;hasAmmo=false;
 TeamHudPaintGear(s,0,24,56,28,26,264);
 assert(items==5 && hasAmmo && ammoHeight==13 && gearEnd<=264);
}
"""
team = (CORE / "hud/team/skeeto_team_hud.cpp").read_text(encoding="utf-8-sig")
source = source.replace("%CARD%", "\n".join(
    block(team, rf"^(?:void|COLORREF|bool) {name}\([^;\)]+\) \{{") for name in
    ("TeamHudCardWHAtScale", "TeamHudHpCol", "TeamHudPaintPipsVert", "TeamHudFillChamfer",
     "TeamHudIsGun", "TeamHudIsSide", "TeamHudIsPrimary", "TeamHudPaintGear", "TeamHudPaintCard")))
with TemporaryDirectory(prefix="skeeto-mate-card-") as tmp:
    root = Path(tmp)
    exe = root / "mate_card.exe"
    compile_cpp([write_cpp(root / "fixture.cpp", source)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
