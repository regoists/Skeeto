"""Exercise production background upload/draw through Source; no game or GPU."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, compile_cpp, write_cpp, check_fixture
import os, subprocess, tempfile
from skeeto_core_paths import locate
ROOT=Path(__file__).resolve().parents[2]
def function(text, signature):
    start=text.index(signature); at=text.index('{',start); end=at+1; depth=1
    while depth:
        depth+=(text[end]=='{')-(text[end]=='}');end+=1
    return text[start:end]
def main():
    text=locate('skeeto_mainui_background.cpp').read_text(encoding='utf-8')
    fixture=r'''
#include <windows.h>
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <map>
#include <utility>
struct SkeetoBackgroundFrame { const unsigned char* bgra; int width,height,fit; unsigned serial; };
static int rawCalls=0,uploads=0,draws=0,blackFills=0,creates=0,deletes=0;
static bool canCreate=true,canRelease=true,bindTexture=true;
static std::map<int,std::pair<int,int>> textureSizes;
static int uploadedId=-1;
static bool bgrx=true,drawOk=true,surfaceReady=true;
static unsigned char uploaded[16]{};
static void* g_surf=(void*)1;
static constexpr int kVmtSurfCreateNewTextureID=43;
static int g_backgroundTextureId=-1,g_backgroundTextureW=0,g_backgroundTextureH=0;
static unsigned g_backgroundTextureSerial=0;
static unsigned char* g_backgroundSurfaceRgba=nullptr;static size_t g_backgroundSurfaceRgbaBytes=0;
static bool g_backgroundUsingD3d=false,g_backgroundUsingBik=false,g_backgroundDrawBlack=false;
static bool g_backgroundReplaceArmed=true,g_backgroundReplacedThisPaint=false,g_backgroundReplaceLogged=false,g_backgroundBikLogged=false;
static int g_backgroundLastBackend=0,g_backgroundBikTextureId=9;
static int g_backgroundScreenW=640,g_backgroundScreenH=480,g_backgroundScreenX=0,g_backgroundScreenY=0;
static int g_backgroundDrawX0=0,g_backgroundDrawY0=0,g_backgroundDrawX1=640,g_backgroundDrawY1=480;
static float g_backgroundDrawU0=0,g_backgroundDrawV0=0,g_backgroundDrawU1=1,g_backgroundDrawV1=1;
static bool MenuEnsureSurf(){return surfaceReady;}
static int __fastcall create(void*,void*,bool){
 if(!canCreate)return -1;
 return 6+(++creates);
}
static bool __fastcall release(void*,void*,int id){++deletes;textureSizes.erase(id);return false;}
using BackgroundSurfaceDelete=bool(__thiscall*)(void*,int);
static BackgroundSurfaceDelete BackgroundFindTextureDelete(){return canRelease?(BackgroundSurfaceDelete)&release:nullptr;}
static void* VGet(void*,int){return (void*)&create;}
static bool IsExec(void* p){return p!=nullptr;}
static void recordUpload(int id,const unsigned char* data,int w,int h){
 auto i=textureSizes.find(id);
 // Source's first upload fixes the backing size; any later different size is invalid.
 assert(i==textureSizes.end()||(i->second.first==w&&i->second.second==h));
 if(bindTexture) textureSizes[id]={w,h};
 uploadedId=id;++uploads;memcpy(uploaded,data,16);
}
static bool SurfSetTextureBGRX(int id,const unsigned char* data,int w,int h){if(!bgrx)return false;recordUpload(id,data,w,h);return true;}
static void SurfSetTextureRGBA(int id,const unsigned char* data,int w,int h,int){recordUpload(id,data,w,h);}
static void SurfColor(int,int,int,int){}
static void SurfFill(int,int,int,int){++blackFills;}
static bool SurfDrawTexturedUv(int,int,int,int,int,float,float,float,float){++draws;return drawOk;}
static void Log(const char*,...){}
static bool BackgroundEnsureD3DTexture(const SkeetoBackgroundFrame&){++rawCalls;return false;}
static bool BackgroundD3DDraw(){++rawCalls;return true;}
static bool BackgroundConsoleOpen(){return false;}
static bool BackgroundServerBrowserOpen(){return false;}
static bool BackgroundOptionsDialogOpen(){return false;}
static bool SkeetoBackgroundAcquireFrame(SkeetoBackgroundFrame*){assert(false);return false;}
static bool g_backgroundHoldBlack=false,g_backgroundHoldBlackExhausted=false;static DWORD g_backgroundHoldBlackSince=0;
static float g_backgroundContentU=1.f,g_backgroundContentV=1.f;
static int BackgroundPow2Ceil(int v){int n=1;while(n<v)n<<=1;return n;}
static bool SurfTryTextureSize(int id,int* w,int* h){
 auto i=textureSizes.find(id);if(i==textureSizes.end())return false;
 *w=i->second.first;*h=i->second.second;return true;
}
static void BackgroundNoteContentUv(int,int){}
'''
    if 'static bool BackgroundEnsureSurfaceTexture(const SkeetoBackgroundFrame& frame) {' in text:
        fixture+=function(text,'static bool BackgroundEnsureSurfaceTexture(const SkeetoBackgroundFrame& frame) {')+'\n'
    fixture+=function(text,'static bool BackgroundUploadFrame(int id, const SkeetoBackgroundFrame& frame) {')+'\n'
    fixture+=function(text,'static bool BackgroundEnsureTexture(const SkeetoBackgroundFrame& frame) {')+'\n'
    fixture+=function(text,'static bool BackgroundDrawReplacement() {')+'\n'
    fixture+=r'''
int main(){
 unsigned char pixels[16]={1,2,3,9,4,5,6,9,7,8,9,9,10,11,12,9};
 SkeetoBackgroundFrame frame{pixels,2,2,0,1};
 assert(BackgroundEnsureTexture(frame));assert(rawCalls==0);assert(creates==1&&uploads==1);
 assert(BackgroundEnsureTexture(frame)&&uploads==1); // same frame does not upload again
 assert(BackgroundDrawReplacement()&&draws==1&&g_backgroundLastBackend==1&&g_backgroundReplacedThisPaint&&!g_backgroundReplaceArmed);
 // Reenter the menu after a demo/map boundary; reuse Surface id, upload next frame.
 g_backgroundTextureSerial=0;frame.serial=2;assert(BackgroundEnsureTexture(frame)&&creates==1&&uploads==2);
 bgrx=false;frame.serial=3;assert(BackgroundEnsureTexture(frame)&&uploads==3);
 assert(uploaded[0]==3&&uploaded[1]==2&&uploaded[2]==1&&uploaded[3]==255);
 assert(uploaded[12]==12&&uploaded[14]==10&&uploaded[15]==255); // exact BGRA -> RGBA
 // A different size with the same serial still needs a new ID.
 bgrx=true;unsigned char larger[24]{};
 frame.bgra=larger;frame.height=3;
 const int beforeResize=g_backgroundTextureId;
 assert(BackgroundEnsureTexture(frame)&&creates==2&&deletes==1&&uploads==4);
 assert(g_backgroundTextureId==uploadedId&&uploadedId!=beforeResize&&g_backgroundTextureH==3);
 assert(textureSizes.count(beforeResize)==0&&textureSizes.size()==1);
 const int kept=g_backgroundTextureId;
 // A failed candidate must leave the previous frame and owner intact.
 frame.width=3;frame.height=2;frame.serial=4;
 canCreate=false;
 assert(!BackgroundEnsureTexture(frame)&&creates==2&&g_backgroundTextureId==kept);
 canCreate=true;canRelease=false;
 assert(!BackgroundEnsureTexture(frame)&&creates==2&&g_backgroundTextureId==kept);
 canRelease=true;bindTexture=false;
 assert(!BackgroundEnsureTexture(frame)&&creates==3&&deletes==2&&g_backgroundTextureId==kept);
 assert(textureSizes.count(kept)==1&&g_backgroundTextureSerial==3);
 bindTexture=true;
 assert(BackgroundEnsureTexture(frame)&&creates==4&&deletes==3&&textureSizes.size()==1);
 assert(g_backgroundTextureW==3&&g_backgroundTextureH==2&&uploadedId==g_backgroundTextureId);
 g_backgroundDrawBlack=true;assert(BackgroundDrawReplacement()&&blackFills==1);
 g_backgroundUsingBik=true;assert(BackgroundDrawReplacement()&&g_backgroundLastBackend==3); // native BIK retained
 g_backgroundUsingBik=false;drawOk=false;assert(!BackgroundDrawReplacement()); // stock paint remains available
 surfaceReady=false;assert(!BackgroundEnsureTexture(frame));assert(rawCalls==0);
 free(g_backgroundSurfaceRgba);puts("PASS Source background: upload reuse, BGRA colors, menu reentry, size changes, rollback, BIK and failure fallback; no direct D3D");
}
'''
    with tempfile.TemporaryDirectory(prefix='skeeto-bg-render-') as tmp:
        folder = Path(tmp)
        cpp = write_cpp(folder / "fixture.cpp", fixture)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=("/O2", "/MT", *CPP17), libs=["user32.lib"])
        check_fixture(exe)

if __name__=='__main__':main()
