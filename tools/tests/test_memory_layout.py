"""Exercise production memory HUD geometry with bounded text measurements."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, compile_cpp
import subprocess
import tempfile
import unittest
from test_support.harness import ROOT, CORE, block

HARNESS = r'''
#include <windows.h>
#include <cwchar>
#include <vector>
#include <string>
#include <cstdio>
#include <algorithm>
struct MemoryHudRow { const wchar_t* label; wchar_t value[128]; COLORREF base,color; const wchar_t* secondLabel; wchar_t secondValue[64]; float load=-1.f; };
#include "hud/satellite/skeeto_memory_hud.h"
static MemoryHudSettings memoryHud{};
struct SurfOwnedHudFont { int linePx=14; };
static SurfOwnedHudFont memoryHudFontSlot,memoryHudDetailFontSlot;
static int HudSmLayoutBase(int f){return f;}
static bool detailed=true;
namespace UiId { enum { MemoryHudCardTitle, MemoryHudBrand }; }
static const wchar_t* UiText(int,const wchar_t* text) { return text; }
static int HudClampScale(int v) { return v; }
static int HudScalePx(int v,int scale) { return v*scale/100; }
static unsigned long HudAcquireLayoutFont(int,SurfOwnedHudFont&,int) { return 1; }
static int SurfTextWFont(unsigned long,const wchar_t* text) { return (int)wcslen(text)*8; }
static int panelWidth=0,panelHeight=0,plates=0,meters=0;
static bool available=false;
struct Draw { int x,y; std::wstring text; }; static std::vector<Draw> draws;
static void SurfTextAt(unsigned long,int x,int y,COLORREF,const wchar_t* text) { draws.push_back({x,y,text}); }
static void HudFinalizePos(bool*,int*,int*,int,int,int,int w,int h,int* x,int* y) { panelWidth=w;panelHeight=h;*x=*y=0; }
namespace skfinish {
static int DigitsWidth(int,const wchar_t* text) {return SurfTextWFont(1,text);}
static bool Digits(int,int,int,COLORREF,const wchar_t*) {return false;}
static void Wash(int,int,int w,int h,COLORREF,int) { if(w==panelWidth&&h==panelHeight)++plates; }
static void Meter(int x,int y,int w,int h,float fraction,COLORREF) {
 if(x==8&&w==panelWidth-16&&y>8&&y+h<panelHeight-8&&fraction==1.f)++meters;
}
}
static void SurfColor(int,int,int,int) {}
static void SurfFill(int,int,int,int) {}
static int MemoryHudBuildRows(MemoryHudRow (&rows)[7],bool) {
 rows[0].load=available?1.f:-1.f;
 const wchar_t* labels[]={L"DC",L"锁定",L"AV",L"最大连续内存",L"实际占用",L"ENTS",L"CLR"};
 const wchar_t* values[]={L"2048/2048 MB",L"1999 MB",L"2223 MB",L"1875 MB",L"9999 MB",L"65536",L"1024 MB / 999999s"};
 for(int i=0;i<7;++i){rows[i].label=labels[i];wcscpy_s(rows[i].value,values[i]);rows[i].base=rows[i].color=RGB(1,2,3);}
 rows[1].secondLabel=L"未锁定";wcscpy_s(rows[1].secondValue,L"49 MB");
 rows[4].secondLabel=L"私有提交";wcscpy_s(rows[4].secondValue,L"9999 MB");
 if(!detailed){ rows[1]=rows[2];rows[2]=rows[5];return 3; }
 return 7;
}
'''
FIXTURE = r'''
int main(){
 memoryHud.font=14;
 for(int info=0;info<2;++info)for(int style=0;style<2;++style)for(int data=0;data<2;++data){
  available=data!=0;detailed=info!=0;draws.clear();plates=meters=0;
  MemoryHudPaintLayout(1920,1080,false,style!=0);
  if(plates!=1||meters!=data)return 1;
  int brands=0;for(const auto& d:draws)if(d.text==L"Skeeto")++brands;
  if(brands!=(style==0?1:0))return 7;
  for(size_t i=0;i<draws.size();++i){
   const auto& a=draws[i];const int end=a.x+SurfTextWFont(1,a.text.c_str());
   if(a.x<8||end>panelWidth-8||a.y<8||a.y+14>panelHeight-8)return 2;
   for(size_t j=i+1;j<draws.size();++j)if(draws[j].y==a.y&&draws[j].x<end)return 3;
  }
  if(detailed){
   int dc=-1,clr=-2,av=-3,ents=-4,lockedX=-1,lockedY=-1;
   for(const auto& d:draws){if(d.text==L"DC")dc=d.y;if(d.text==L"CLR")clr=d.y;if(d.text==L"AV")av=d.y;if(d.text==L"ENTS")ents=d.y;if(d.text==L"锁定"){lockedX=d.x;lockedY=d.y;}}
   if(dc!=clr||av!=ents)return 4;
   bool adjacent=false;for(const auto& d:draws)if(d.text.find(L"1999 MB")==0)adjacent=d.x==lockedX+SurfTextWFont(1,L"锁定 ")&&d.y==lockedY;
   if(!adjacent)return 5;
   for(const auto& d:draws)if(d.text==L"1024 MB / 999999s"||d.text==L"65536"||d.text==L"49 MB")if(d.x+SurfTextWFont(1,d.text.c_str())!=panelWidth-8)return 6;
  }
 }
 return 0;
}
'''

class MemoryLayout(unittest.TestCase):
    def test_pairs_stay_on_same_line_without_overlap(self):
        with tempfile.TemporaryDirectory(prefix='skeeto-layout-') as directory:
            out=Path(directory); cpp=out/'layout.cpp'; exe=out/'layout.exe'
            source = (ROOT / 'src/skeeto/core/hud/satellite/skeeto_memory_hud.cpp').read_text(encoding='utf-8-sig')
            cpp.write_text(HARNESS+block(source,r'^static void MemoryHudPaintLayout\(')+FIXTURE,encoding='utf-8')
            compile_cpp([cpp], exe, flags=CPP17, includes=[CORE])

            result=subprocess.run([str(exe)],capture_output=True,text=True)
            self.assertEqual(result.returncode,0,result.stdout+result.stderr)

if __name__=='__main__': unittest.main()
