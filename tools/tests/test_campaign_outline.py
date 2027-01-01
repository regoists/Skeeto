"""Compile the production outline ownership code against a serial-aware entity fixture."""
import _fixture_paths
import re
from pathlib import Path
from test_support.harness import CPP17, compile_cpp, write_cpp, check_fixture
import tempfile
from skeeto_core_paths import locate

ROOT = Path(__file__).resolve().parents[2]


def function(source, signature):
    start = source.index(signature)
    opening = source.index('{', start)
    depth = 1
    end = opening + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end] + '\n'


def main():
    source = locate('skeeto_clientux_scan.cpp').read_text(encoding='utf-8')
    registration = locate('skeeto_skcmd_register.cpp').read_text(encoding='utf-8')
    runtime = locate('skeeto_client_runtime.cpp').read_text(encoding='utf-8')
    menu = locate('skeeto_interact_scan_menu.h').read_text(encoding='utf-8')
    assert '// Campaign outline ownership begin' in source, 'campaign outline ownership is not implemented'
    assert 'g_campaignWitchPublished' not in source, 'Witch no longer needs an Event queue'
    assert 'g_campaignWitchStopped' not in source
    settings = locate('skeeto_scan_outline_settings.cpp').read_text(encoding='utf-8')
    assert 'bool g_optCampaignTankPropOutline = false;' in settings
    assert 'm_hasTankGlow' in source
    assert 'g_optCampaignTankPropOutline && tankPresent' in source
    assert 'CampaignAlarmModelPath' not in source
    assert 'g_campaignAlarmModels' not in source
    assert 'bool g_optCampaignWitchOutline = false;' in settings
    assert 'bool g_optCampaignTankBodyOutline = false;' in settings
    assert 'refresh(g_campaignTanks, campaign && g_optCampaignTankBodyOutline' in source
    assert 'bool g_optLaserSightOutline = false;' in settings
    assert 'bool g_optInteractScan = false;' in settings
    assert 'unsigned g_interactScanCat = kInteractScanCatDefault;' in settings
    assert 'g_interactScanCat = kInteractScanCatDefault;' in settings
    header = locate('skeeto_scan_outline_settings.h').read_text(encoding='utf-8')
    assert 'kInteractScanCatDefault = kInteractScanCatButton | kInteractScanCatScript' in header
    assert 'kInteractScanCatFinale | kInteractScanCatUsePoint' in header
    assert 'kCampaignLaserCap = 8' in source
    assert 'kCampaignLaserRange' not in source
    assert 'kInteractScanCap' not in source
    assert 'skeeto_laser_outline' in registration
    assert 'skeeto_interact_scan' in registration
    assert 'InteractScanPump' in source
    assert 'm_hScriptUseTarget' in source
    assert 'm_isCarryable' in source
    assert 'm_usable' in source
    assert 'CDynamicProp' not in source
    assert 'ToggleLaserOutline' not in menu.split('kCampaignOutlineMenuItems[]', 1)[1].split('};', 1)[0]
    assert 'g_optButtonOutline' not in source
    assert 'CampaignOutlineButton' not in source
    assert 'CampaignOutlineForgetSlot(slot)' in source
    assert 'g_campaignTankBodyColor' in source
    assert 'if (!HandleLookupUsable()) return;' in source
    assert 'CampaignOutlineClear(!loading)' in source
    assert 'InteractScanClear(restore)' in source
    assert all(cap not in source for cap in ('kCampaignCarCap','kCampaignWitchCap','kCampaignTankCap'))
    alarm = locate('skeeto_alarm_car_glow.cpp').read_text(encoding='utf-8')
    assert 'kAlarmCarCap' not in alarm
    assert 'n < budget' in source
    assert 'inline constexpr CampaignOutlineMenuItem kCampaignOutlineMenuItems[]' in menu
    assert 'g_campaignMapEpoch.fetch_add' in runtime
    ownership = source.split('// Campaign outline ownership begin', 1)[1].split('// Campaign outline ownership end', 1)[0]
    scan_h = locate('skeeto_clientux_scan.h').read_text(encoding='utf-8-sig')
    slot_type = re.search(r'^struct CampaignOutlineSlot \{.*?^\};', scan_h, re.M|re.S).group()
    glow = locate('skeeto_scan_glow.cpp').read_text(encoding='utf-8')
    # Keep the production callback and lifetime logic. Bind to a fake entity
    # list and glow manager instead of resolving a particular client image.
    watch = (glow[glow.index('namespace scan_glow {'):glow.index('// Cold binding')]
             + glow[glow.index('void Unlink('):glow.index('bool ChangeRoute(')]
             + 'bool ChangeRoute(void* expected,void* value) { ++swaps;if(denied)return false;return InterlockedCompareExchangePointer(api.removeSlot,value,expected)==expected; }\n'
             + glow[glow.index('void DetachIfIdle('):glow.index('bool Prepare(')]
             + glow[glow.index('bool Acquire('):])
    fixture = r'''
#include <Windows.h>
#include <cstdint>
#include <atomic>
#include <cstring>
#include <cstdio>
#include <cstdlib>
struct Fake { int handle; int glow[4]; int flashing; float cached[3]; int pad[2]; Fake* outer; unsigned char life, tankGlow; float rage, wander; short laserModel; int laserEffects; unsigned laserOwner; } entities[2048]{};
struct RecvProxyDataPod { const void* recvProp; int valueInt; int pad0[2]; int valueType,element,objectId; };
using RecvVarProxyFn=void(*)(const void*,void*,void*);
static void SetColor(const void* data,void* p,void* out) {
 int color=((const RecvProxyDataPod*)data)->valueInt; *(int*)out=color;
 float* rgb=(float*)((char*)p+24);for(int i=0;i<3;++i)rgb[i]=(float)((color>>(8*i))&255)/255.f;
}
static int setterCalls=0;
static void* EntFromHandleStrict(int h) { int i=h&4095; return i>0&&i<2048&&entities[i].handle==h ? &entities[i] : nullptr; }
template<class T> bool EntRead(void* e,int off,T* out) { if(!e)return false; memcpy(out,(char*)e+off,sizeof(T)); return true; }
static bool EntReadBlock(void* e,int off,void* out,size_t size) { if(!e)return false; memcpy(out,(char*)e+off,size); return true; }
template<class T> bool EntWrite(void* e,int off,const T& value) { memcpy((char*)e+off,&value,sizeof(T)); return true; }
static void __thiscall SetType(void* p,int v) { ++setterCalls; *(int*)((char*)p+4)=v; }
static int g_campaignWitchRagdollOffset=offsetof(Fake,life);
static int g_campaignTankGlowOffset=offsetof(Fake,tankGlow);
static constexpr int kEfNoDraw=32;
static int g_campaignLaserModelKey=-1;
static int g_offModelIndex=offsetof(Fake,laserModel), g_offEffects=offsetof(Fake,laserEffects), g_offOwnerEntity=offsetof(Fake,laserOwner);
static void require(bool b,const char* msg) { if(!b) {puts(msg);exit(1);} }
'''
    # MSVC free functions cannot use __thiscall: production ABI is retained as a pointer,
    # while this fixture supplies the native setter via a tiny x86 thunk below.
    fixture = fixture.replace('static void __thiscall SetType(void* p,int v) { ++setterCalls; *(int*)((char*)p+4)=v; }',
        'static __declspec(naked) void SetType() { __asm { inc setterCalls\n mov eax, [esp+4]\n mov [ecx+4], eax\n ret 4 } }')
    alive = function(source, 'static bool CampaignOutlineWitchAlive(void* entity) {')
    props = function(source, 'static bool CampaignOutlineTankProp(void* entity) {')
    laser = function(source, 'static bool CampaignOutlineLaserSight(void* entity) {')
    mode_gate = next(line for line in function(source, 'void CampaignOutlinePump() {').splitlines()
                     if 'const bool campaign =' in line)
    fixture += 'static bool CampaignModeAllowed(const char* mode) {\n' + mode_gate + '\nreturn campaign;\n}\n'
    pump = function(source, 'void CampaignOutlinePump() {')
    discovery = pump[pump.index('\tconst int highest = EntHighestIndex();'):
                     pump.index('\t\tClientClass* cc = EntClientClass(index);')]
    fixture += ('static int scanned[2048], scannedCount, g_campaignDiscoverCursor, high;\n'
                'static int EntHighestIndex(){return high;}\n'
                'static void Discover(){scannedCount=0;\n' + discovery +
                'scanned[scannedCount++]=index;}}\n')
    fixture += '#include "clientux/scan/skeeto_outline_slots.h"\n' + slot_type + '\n' + ownership + alive + props + laser + r'''
static std::atomic<unsigned> g_campaignMapEpoch{1};
static std::atomic_bool g_run{true};
static DWORD g_paintTid=GetCurrentThreadId();
static void* lastKey;
static int unlinks, forwards, swaps;
static bool denied;
namespace skmem { bool Copy(void* dest, const void* src, size_t n) { memcpy(dest,src,n);return true; } }
static void __fastcall Original(void*,void*,void*,int) { ++forwards; }
static void __fastcall UnlinkKey(void*,void*,void* key) { ++unlinks; lastKey=key; }
''' + function(source, 'int CampaignOutlineGlowOffset() {') + function(source, 'int CampaignOutlineGlowTypeOffset() {') + function(source, 'void CampaignOutlineForgetSlot(CampaignOutlineSlot& slot) {') + function(source, 'void CampaignOutlineInvokeSetGlowType(void* glowEntity, int type) {') + watch + r'''
static void TestScanRemoval(){
 using namespace scan_glow;
 static_assert(offsetof(Fake,outer)==0x2c);
 void* hook=(void*)&Original;
 void* manager=&unlinks;
 api={entities,&hook,(RemoveEntity)&Original,&manager,(RemoveGlow)&UnlinkKey};
 Fake &e=entities[60], &f=entities[61];
 e.handle=0x103c; f.handle=0x103d; f.outer=&f;
 CampaignOutlineSlot s{}, t{};
 auto light=[&]{return Acquire(s,&e,e.handle,5,777,8192);};
 require(!light()&&!swaps,"invalid owner must not register");
 e.outer=&e; e.glow[0]=2;
 require(!light()&&!swaps,"preexisting glow must not change the callback");
 e.glow[0]=0; denied=true;
 require(!light()&&!count&&!s.handle&&!e.glow[0],"callback write denied before glow registration");
 denied=false;
 require(light()&&Acquire(t,&f,f.handle,7,888,2000)&&count==2,"both scans share removal coverage");
 require(!Acquire(t,&e,e.handle,7,999,2),"no duplicate registration");
 Removing(entities,nullptr,&f,e.handle);
 Removing(entities,nullptr,&e,e.handle+0x1000);
 require(!unlinks&&forwards==2,"unrelated removal still forwards");
 const int old=e.handle, calls=setterCalls;
 e.handle=-1; // the engine invalidates GetRefEHandle before notifying
 Removing(entities,nullptr,&e,old);
 Removing(entities,nullptr,&e,old);
 require(unlinks==1&&lastKey==&e&&forwards==4&&setterCalls==calls,"unlink once without touching the dying object");
 e.handle=old+0x1000; e.glow[3]=555;
 Release(s,true);
 require(e.glow[3]==555&&setterCalls==calls&&count==1&&hook==(void*)&Removing,"replacement untouched, peer still covered");
 f.glow[0]=0;f.glow[3]=0;
 require(Refresh(t,&f,123,1500)&&f.glow[0]==3&&f.glow[1]==1500&&f.glow[3]==123,"network reset renews visual");
 f.glow[3]=321;
 require(!Refresh(t,&f,123,1500),"yield to external color");
 Release(t,true);
 require(f.glow[0]==3&&f.glow[3]==321&&hook==(void*)&Original&&!count,"preserve server takeover and detach");
 e.glow[0]=0; require(light(),"index reused by new scan");
 e.glow[0]=0; e.glow[3]=999;
 Release(s,true);
 require(unlinks==2&&e.glow[3]==999,"network zero unlinks without overwriting new color");
 require(light(),"rearm");
 ++g_campaignMapEpoch;
 Removing(entities,nullptr,&e,e.handle);
 Release(s,false);
 require(unlinks==2&&e.glow[0]==3&&!count&&!g_campaignOwnedCount,"no writes across map epoch");
 e.glow[0]=0; e.glow[3]=999; require(light(),"next map");
 Release(s,true);
 require(!e.glow[0]&&e.glow[3]==999&&!count&&hook==(void*)&Original,"normal expiry restores and detaches");
 require(light(),"attach to previous route");
 hook=(void*)&UnlinkKey;
 Release(s,true);
 require(hook==(void*)&UnlinkKey&&!count&&!light(),"never overwrite a later callback");
}
int main() {
 high=32;g_campaignDiscoverCursor=33;Discover();
 require(!scannedCount,"no discovery when there are no non-player slots");
 high=37;g_campaignDiscoverCursor=36;Discover();
 require(scannedCount==5 && scanned[0]==36 && scanned[1]==37 && scanned[2]==33
     && scanned[3]==34 && scanned[4]==35,"tiny lists wrap once without rechecking indices");
 high=2048;g_campaignDiscoverCursor=2047;Discover();
 require(scannedCount==128 && scanned[0]==2047 && scanned[1]==33 && scanned[127]==159,
     "large lists retain the 128-slot budget and index ceiling");
 require(CampaignModeAllowed("realism")&&CampaignModeAllowed("REALISM"),"Realism allows all three campaign outlines");
 require(CampaignModeAllowed("coop")&&CampaignModeAllowed("COOP"),"coop campaign remains allowed");
 const char* blockedModes[]={nullptr,"","versus","mutation12","survival","scavenge","mutation1"};
 for(const char* mode : blockedModes)
  require(!CampaignModeAllowed(mode),"other or unknown modes remain excluded");
 g_campaignGlowTypeOffset=offsetof(Fake,glow); g_campaignGlowOffset=g_campaignGlowTypeOffset-4;
 g_campaignSetGlowType=(CampaignSetGlowTypeFn)&SetType;
 g_campaignGlowColorProxy=&SetColor;
 TestScanRemoval();
 Fake& e=entities[50]; e.handle=0x1032; e.glow[0]=0; e.glow[1]=77; e.glow[2]=9; e.glow[3]=123;
 CampaignOutlineSlot slot{};
 require(CampaignOutlineAcquire(slot,&e,e.handle,1,0xabcdef,1500),"acquire");
 require(e.cached[0]>0.93f&&e.cached[1]>0.80f,"native cached color is updated, not just the network integer");
 require(e.glow[0]==3 && e.glow[1]==1500 && e.glow[2]==0 && e.glow[3]==0xabcdef,"native persistent warning values");
 CampaignOutlineRestore(slot);
 require(e.glow[0]==0&&e.glow[1]==77&&e.glow[2]==9&&e.glow[3]==123&&!slot.handle,"exact restore");
 require(CampaignOutlineAcquire(slot,&e,e.handle,1,234,1500),"reacquire");
 e.glow[3]=777; e.glow[1]=900; // received newer server values
 CampaignOutlineRestore(slot);
 require(e.glow[3]==777&&e.glow[1]==900&&e.glow[0]==0,"preserve external updates per field");
 e.glow[0]=3;
 require(!CampaignOutlineAcquire(slot,&e,e.handle,1,234,1500),"do not replace existing server glow");
 e.glow[0]=0;
 require(CampaignOutlineAcquire(slot,&e,e.handle,2,234,1500),"witch independent owner");
 e.handle += 0x1000; const int calls=setterCalls;
 CampaignOutlineRestore(slot);
 require(setterCalls==calls&&e.glow[0]==3&&!slot.handle,"serial reuse never restores into another entity");
 e.life=0;e.rage=0;e.wander=0;
 require(CampaignOutlineWitchAlive(&e),"calm Witch eligible");
 e.rage=1;e.wander=1;
 require(CampaignOutlineWitchAlive(&e),"startled Witch remains outlined");
 e.life=1;
 require(!CampaignOutlineWitchAlive(&e),"ragdoll is not outlined");
 e.tankGlow=1;
 require(CampaignOutlineTankProp(&e),"any model with the Tank punch flag is eligible");
 e.tankGlow=0;
 require(!CampaignOutlineTankProp(&e),"same prop without the Tank punch flag is not eligible");
 g_campaignLaserModelKey=42; e.laserModel=42; e.laserEffects=0; e.laserOwner=0;
 require(CampaignOutlineLaserSight(&e),"stock unowned laser sight");
 e.laserEffects=kEfNoDraw;
 require(!CampaignOutlineLaserSight(&e),"hidden laser sight");
 e.laserEffects=0; e.laserOwner=5;
 require(!CampaignOutlineLaserSight(&e),"held laser sight");
 e.laserOwner=~0u;
 require(CampaignOutlineLaserSight(&e),"empty owner handle still counts as a world pickup");
 e.laserModel=7;
 require(!CampaignOutlineLaserSight(&e),"other upgrade model");
 g_campaignLaserModelKey=-1;
 require(!CampaignOutlineLaserSight(&e),"model index is not queried yet");
 require(g_campaignOwnedCount==0,"ownership count returns to zero");
 static OutlineSlots<CampaignOutlineSlot> tracked;
 for(int i=1;i<=2047;++i) {
  Fake& t=entities[i]; t={}; t.handle=0x3000+i; t.glow[1]=77;
  require(tracked.Add(t.handle,[&](auto& entry){return CampaignOutlineAcquire(entry,&t,t.handle,2,234,1500);}),
          "every eligible engine entity slot is usable");
 }
 require(tracked.Size()==2047 && g_campaignOwnedCount==2047,"no feature-specific count cap");
 require(!tracked.Add(0x3001,[](auto&){return true;}),"duplicate full handle ignored");
 require(!tracked.Add(0x4001,[](auto&){return true;}),"do not overwrite a tracked serial");
 require(!tracked.Add(0x3800,[](auto&){return true;}),"do not exceed the existing engine index range");
 entities[1].handle=0x4001; entities[1].glow[0]=0;
 tracked.RemoveAt(tracked.Find(0x3001),[](auto& slot){CampaignOutlineRestore(slot);});
 require(entities[1].glow[1]==1500,"restore does not touch reused entity");
 require(tracked.Find(0x37ff)==0,"swap repair preserves lookup");
 require(tracked.Add(0x4001,[&](auto& entry){return CampaignOutlineAcquire(entry,&entities[1],0x4001,2,234,1500);}),
         "replacement serial can acquire vacated index");
 tracked.RemoveIf([](auto& slot){CampaignOutlineRestore(slot);return true;});
 require(!tracked.Size() && !g_campaignOwnedCount && entities[2047].glow[1]==77,"clear restores all owned entries");
 require(!tracked.Add(0x4001,[](auto&){return false;}) && !tracked.Size(),"failed acquisition does not claim an index");
 puts("PASS outline ownership: native registration, exact restore, foreign writes, existing glow, calm/startled/dead Witch, Tank hittable flag, laser pickup and serial reuse");
}
'''
    with tempfile.TemporaryDirectory(prefix='skeeto-campaign-outline-') as tmp:
        folder = Path(tmp)
        cpp = write_cpp(folder / "fixture.cpp", fixture)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=("/O2", "/MT", *CPP17), includes=[ROOT / "src/skeeto/core"])
        check_fixture(exe)

if __name__ == '__main__':
    main()
