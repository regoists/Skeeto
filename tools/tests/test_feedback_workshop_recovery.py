"""Exercise real catalog recovery with delayed GAME mounts and a fake Paint clock."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, compile_cpp, run_fixture, write_cpp
import re
import tempfile
from test_support.harness import block
from skeeto_core_paths import locate

ROOT = Path(__file__).resolve().parents[2]


def run_cases(style_path=None, cases=range(18)):
    core = ROOT / "src/skeeto/core"
    style = (style_path or locate("skeeto_style.cpp")).read_text(encoding="utf-8-sig")
    world = locate("skeeto_world_lifecycle.cpp").read_text(encoding="utf-8-sig")
    preload = locate("skeeto_catalog_precache.cpp").read_text(encoding="utf-8-sig")
    settings = locate("skeeto_hit_feedback_settings.cpp").read_text(encoding="utf-8-sig")
    prefix = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <new>
#include <string>
#include <vector>
static DWORD fixtureNow=1000;
#define GetTickCount() fixtureNow
struct File { std::string name,json; };
static std::vector<File> files;
static int firsts=0,nexts=0,closes=0,reads=0,fullScans=0,nativeReads=0,precaches=0;
static int mountState=1,cursor=0;
static char g_gameSearchPaths[4096]="addons";
static bool fsAvailable=true,features=true;
struct IFileSystem {
 const char* FindFirstEx(const char*,const char*,int* handle){++firsts;cursor=0;*handle=1;return files.empty()?nullptr:files[0].name.c_str();}
 const char* FindNext(int){++nexts;++cursor;return cursor<(int)files.size()?files[cursor].name.c_str():nullptr;}
 bool FindIsDirectory(int){return false;}
 void FindClose(int){++closes;}
 void GetSearchPath(const char*,bool,char* out,int maxLen){strncpy(out,g_gameSearchPaths,maxLen-1);out[maxLen-1]=0;}
};
using FileFindHandle_t=int;
static IFileSystem fixtureFs;
static IFileSystem* FsGet(){return fsAvailable?&fixtureFs:nullptr;}
static bool FsReadGAME(const char* name,char** buf,int* len,unsigned int maxBytes=8u*1024u*1024u){
 ++reads;for(const auto& f:files)if(std::string("skeeto/")+f.name==name){
  if(f.json.size()>maxBytes)return false;*len=(int)f.json.size();*buf=(char*)malloc(*len+1);memcpy(*buf,f.json.c_str(),*len+1);return true;
 }return false;
}
static DlcCatalog g_cat{};
static unsigned g_catalogGeneration=0;
static int g_styleLimit=64,g_lastEngineJson=0,g_lastLooseJson=0,g_lastReloadMs=0;
static bool g_styleLimitPending=false,g_catalogLoaded=false,g_engineGlobTried=false;
static DWORD g_engineGlobRetryAt=0;
static void AddStyleFromJson(const char*);
static void ScanLooseDir(const char*){}
static int ScanEngineGlob(const char*,const char*){++fullScans;for(const auto& f:files)AddStyleFromJson(f.json.c_str());return (int)files.size();}
static void* g_engine=(void*)1;
static char g_gameL4d2Dir[]="game";
static std::atomic_bool g_paintConnected{true},g_paintInGame{true},g_paintLoading{false};
static std::atomic_bool g_mapEnterGameThreadResetPending{false};
static std::atomic_bool g_mapEnterCvarReapplyPending{false};
static bool g_mapRoundStartSeen=true;
static bool GameEventsListening(){return true;}
static void ClearFeedbackQueuesOnMapBoundary(){}
static void ResetHealthCache(){}
static void EnsureListeners(){}
static void HudPostMissionQuietClear(const char*){}
static void ClientUxApplyMapStableCvars(){}
static int g_engineGlobEmptyTries = 0;
static unsigned g_gamePathHash = 0, g_engineGlobAtPath = 0;
static bool StyleIdTokenOk(const char* id){if(!id||!id[0])return false;for(int n=0;id[n];++n){if(n>=40)return false;unsigned char c=(unsigned char)id[n];if(!isalnum(c)&&c!='_'&&c!='-')return false;}return true;}
static unsigned graphResets = 0;
static void NetGraphHudClearSample(){++graphResets;}
static void CfXhairBoundaryReset(){}
static void ClientUxResetShotCues(){}
static void HitFeedbackClearOnMapBoundary(){}
static void SiHealthResetCombatCache(){}
static void TeamHudResetSurvivorSetCache(){}
static void TeamHudResetRuntimeState(){}
static void ItemHudClearSample(){}
static void ReloadProgressReset(){}
static void HudLayerResetReload(){}
static int suiteResets=0;
static void HudSuitesReset(){++suiteResets;}
static void GameEventsEnsureListeners(){}
static bool SkeetoFeaturesOn(){return features;}
static int NativeAddonsLoadState(){++nativeReads;return mountState;}
static void PrecacheSelectedParticles(const char*){++precaches;}
static void Log(const char*,...){}
'''
    path_funcs = "\n".join(block(style, pat) for pat in [
        r"^static unsigned HashGameSearchPath\(\)",
        r"^static void DlcRememberEngineGlobPath\(\)",
        r"^static bool DlcGamePathSettled\(\)",
    ]) + "\n"
    parser = style[style.index("static const char* SkipWs("):
        style.index("\n}", style.index("static bool ParseStyleJsonGuarded(")) + 2]
    parser = parser
    functions = "\n".join(block(style, p) for p in [
        r"^int DlcStyleLimit\(", r"^bool DlcStyleLimitPending\(", r"^void DlcSetStyleLimit\(",
        r"^static void AddStyleFromJson\(const char\* json\) \{", r"^static bool StyleLess\(",
        r"^static bool LooksLikeStyleJsonName\(",
        r"^void DlcReloadCatalog\(", r"^bool DlcEnsureCatalog\(", r"^bool DlcEngineGlobTried\(",
        r"^bool DlcEngineCatalogReady\(", r"^int DlcLastEngineJsonCount\(", r"^int DlcLastLooseJsonCount\(",
        r"^int DlcLastReloadMs\(", r"^const DlcCatalog\* DlcGetCatalog\(",
        r"^const DlcStyle\* DlcFindStyle\(", r"^int DlcCountChannel\(", r"^const char\* DlcChannelIdAt\(",
        r"^void DlcSetSelected\(", r"^const char\* DlcGetSelected\(", r"^int DlcIndexOfSelected\(",
        r"^const char\* DlcCycleChannel\(",
        r"^void DlcNoteGameSearchPath\(", r"^void DlcAllowEngineGlobAgain\(",
        r"^bool DlcSelectedStyleMissing\(", r"^int DlcOpenSelectedStyleFiles\(",
    ])
    files = locate("skeeto_game_files.cpp").read_text(encoding="utf-8-sig")
    scan = (files[files.index("struct DlcGameGlobScan {"):files.index("struct DlcCacheExtract {")]
            + style[style.index("struct DlcCatalogRecovery {"):])
    state = preload[preload.index("static bool g_feedbackCatalogRecoveryDone"):]
    # Keep the scheduler isolated from unrelated hooks declared after it.
    assert "void FeedbackCatalogPump()" in state
    setting = re.search(r"bool g_optFeedbackWorkshopRecovery = .*?;", settings).group()
    # Off by default; the table row is its only save, load and reset definition.
    assert setting.endswith("= false;")
    assert 'SkeetoField("feedback_workshop_recovery", g_optFeedbackWorkshopRecovery),' in settings
    map_reset = block(world, r"^void PumpGameThreadMapEnterReset\(\) \{")
    suffix = r'''
static File Json(const char* id){return {std::string("skeeto_")+id+".json",std::string("{\"id\":\"")+id+"\",\"name\":\""+id+"\",\"channel\":\"ci\",\"kill\":{\"sound\":\"test.wav\"}}"};}
static void Frame(DWORD delta=16){fixtureNow+=delta;PumpGameThreadMapEnterReset();FeedbackCatalogPump();}
static void Finish(){for(int i=0;i<5000&&!g_feedbackCatalogRecoveryDone;++i)Frame();assert(g_feedbackCatalogRecoveryDone);}
int main(int argc,char** argv){
 _set_error_mode(_OUT_TO_STDERR);_set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
 int test=argc>1?atoi(argv[1]):0;
 // DlcGamePathSettled is the real production gate: it needs two matching
 // samples before it allows a scan. Warm it up here so each case starts
 // from a settled baseline, then path-change cases exercise the gate.
 DlcGamePathSettled();DlcGamePathSettled();DlcGamePathSettled();
 DlcSetSelected("ci","wanted");
 if(test==0){
  assert(!FeedbackCatalogAwaitingWorkshop());
  g_paintConnected=false;g_paintInGame=false;files={Json("other")};
  for(int i=0;i<100000;++i)Frame();
  // Recovery disabled: no workshop polling, no GAME directory enumeration,
  // exactly one engine glob scan, and the selection is left intact.
  assert(nativeReads==0&&firsts==0&&fullScans==1);
  // A selected style absent from the catalog is healed on the periodic 500ms
  // sample (DlcSelectedStyleMissing -> DlcOpenSelectedStyleFiles), never once
  // per frame. Each sample probes two GAME paths (skeeto/ + particles/), so
  // reads must be positive but bounded by ~3200 samples over 100000*16ms.
  const int maxSamples=100000*16/500+2;
  assert(reads>0&&reads<=2*maxSamples);
  assert(!strcmp(DlcGetSelected("ci"),"wanted"));return 0;
 }
 g_optFeedbackWorkshopRecovery=true;
 assert(FeedbackCatalogAwaitingWorkshop());
 if(test==1||test==2){
  if(test==2){files={Json("other")};DlcReloadCatalog("game",true);}
  for(int i=0;i<1000;++i)Frame(); // Workshop remains late beyond old 1.5-second window.
  // Native addons are still polled on the 500ms cadence. GAME recovery no
  // longer waits on a workshop completion signal: it enumerates right away.
  assert(nativeReads>0&&nativeReads<35);
  files.push_back(Json("wanted"));mountState=0;Frame(500);
  Frame();Frame(500);Finish();assert(DlcFindStyle("wanted"));
  assert(!strcmp(DlcGetSelected("ci"),"wanted")&&precaches==1);
  // Steady state: native addon state stays observable on the 500ms cadence
  // (settings can change at runtime), but recovery performs no GAME IO and
  // no scanning beyond the one completed enumeration.
  Finish();int n=nativeReads,r=reads;for(int i=0;i<100000;++i)Frame();
  assert(reads==r&&closes==1&&nativeReads>=n&&nativeReads<=n+100000*16/500+2);return 0;
 }
 if(test==3||test==8||test==9||test==10){
  mountState=0;files={Json("other"),Json("wanted")};g_paintLoading=true;Frame();assert(!nativeReads&&!firsts);
  g_paintLoading=false;Frame();Frame(500);assert(firsts==1);Frame();assert(reads==1);
  if(test==3)g_optFeedbackWorkshopRecovery=false;
  if(test==8)features=false;
  if(test==9)g_paintLoading=true;
  if(test==10)mountState=1;
  Frame();assert(closes==1&&!g_feedbackCatalogRecoveryRunning);
  int r=reads,n=nativeReads;for(int i=0;i<1000;++i)Frame();
  assert(reads==r);if(test==10)assert(nativeReads<=n+33);else assert(nativeReads==n);
  g_optFeedbackWorkshopRecovery=true;features=true;g_paintLoading=false;mountState=0;
  Frame(500);Finish();assert(DlcFindStyle("wanted")&&precaches==1);return 0;
 }
 if(test==4){
  mountState=-1;fixtureNow=0xffffffe0u;Frame(0);int n=nativeReads;
  Frame(100);assert(nativeReads==n);Frame(500);assert(nativeReads==n+1);
  mountState=0;fsAvailable=false;Frame(500);assert(!g_feedbackCatalogRecoveryDone);
  Frame();assert(!g_feedbackCatalogRecoveryDone);
  fsAvailable=true;files={Json("wanted")};Frame(500);Finish();assert(DlcFindStyle("wanted"));return 0;
 }
 if(test==5){
  mountState=0;files={Json("wanted")};DlcReloadCatalog("game",true);DlcSetStyleLimit(96);Frame();assert(!firsts&&DlcStyleLimitPending());
  g_paintInGame=false;g_paintConnected=false;Finish();assert(!DlcStyleLimitPending()&&!precaches&&DlcFindStyle("wanted"));return 0;
 }
 if(test==6){
  mountState=0;files={{"skeeto_bad.json","{\"name\":\"bad\"}"}};Finish();
  assert(!DlcFindStyle("wanted")&&!strcmp(DlcGetSelected("ci"),"wanted"));
  assert(!strcmp(DlcCycleChannel("ci", 1),"wanted")&&!strcmp(DlcGetSelected("ci"),"wanted"));return 0;
 }
 if(test==11){
  mountState=0;Frame();assert(firsts==0); // Native completion queued the path update.
  Frame();assert(!firsts);files={Json("wanted")};Frame(500);Finish();assert(DlcFindStyle("wanted")&&firsts==1);return 0;
 }
 if(test==12){
  mountState=0;files={Json("other"),Json("wanted")};DlcReloadCatalog("game",true);DlcSetStyleLimit(96);
  g_paintInGame=false;g_paintConnected=false;Frame();Frame(500);
  g_optFeedbackWorkshopRecovery=false;Frame();
  // The explicit reload already populated the catalog from the engine glob;
  // the pending capacity change is acknowledged without another GAME scan.
  assert(!DlcStyleLimitPending()&&fullScans==2&&DlcFindStyle("wanted"));return 0;
 }
 if(test==13){
  mountState=0;files={Json("other"),Json("wanted")};Frame();Frame(500);Frame();
  assert(g_feedbackCatalogRecoveryRunning && reads==1 && firsts==1);
  const int r=reads;g_mapEnterGameThreadResetPending=true;Frame(); // No loading Paint before this map boundary.
  assert(suiteResets==1 && graphResets==1 && FeedbackCatalogAwaitingWorkshop());
  assert(!g_mapEnterGameThreadResetPending && closes==1 && reads==r && !g_feedbackCatalogRecoveryRunning);
  Frame();assert(firsts==1 && reads==r);Frame(500);assert(firsts==2 && reads==r);
  Finish();assert(DlcFindStyle("wanted") && closes==2 && precaches==1);return 0;
 }
 if(test==14){
  mountState=0;files={Json("wanted")};Finish();
  g_mapEnterGameThreadResetPending=true;Frame(500);
  assert(graphResets == 1);
  Frame();
  assert(graphResets == 1);
  // A map boundary keeps the finished catalog and pre-cache; the native poll
  // may re-sample once as the boundary is consumed.
  assert(!FeedbackCatalogAwaitingWorkshop() && firsts==1 && precaches==1);
  features=false;Frame();
  assert(FeedbackCatalogAwaitingWorkshop());
  g_optFeedbackWorkshopRecovery=false;
  assert(!FeedbackCatalogAwaitingWorkshop());return 0;
 }
 if(test==15){
  mountState=0;files={Json("wanted")};Frame();assert(!firsts);
  g_mapEnterGameThreadResetPending=true;Frame(500);
  assert(!firsts && !g_feedbackCatalogRecoveryRunning);Frame(500);assert(firsts==1);Finish();return 0;
 }
 if(test==16){
  mountState=0;files={Json("wanted")};Finish();
  assert(DlcFindStyle("wanted")&&firsts==1);
  // Settled path: steady frames must not re-enumerate GAME.
  const int f0=firsts;for(int i=0;i<200;++i)Frame();
  assert(firsts==f0&&g_feedbackCatalogRecoveryDone);
  // A new addon VPK joins GAME. The next 500ms sample must detect the
  // changed search path and re-arm the engine glob (real HashGameSearchPath
  // + DlcNoteGameSearchPath + DlcGamePathSettled, not a pinned stub).
  strcpy(g_gameSearchPaths,"addons;workshop");Frame(500);
  assert(firsts>f0||g_feedbackCatalogRecoveryRunning);
  Finish();assert(firsts>f0&&DlcFindStyle("wanted"));
  // After the path settles again, no further enumeration.
  const int f1=firsts;for(int i=0;i<200;++i)Frame();
  assert(firsts==f1);return 0;
 }
 if(test==17){
  mountState=0;files={Json("wanted")};Finish();
  const int scans=firsts, warmed=precaches;
  DlcSetSelected("ci","late");
  Frame(500);assert(!DlcFindStyle("late")&&precaches==warmed);
  files.push_back(Json("late")); // A direct open hits before GAME enumeration is rearmed.
  Frame(500);assert(DlcFindStyle("late")&&precaches==warmed+1&&firsts==scans);
  Frame(500);assert(precaches==warmed+1);return 0;
 }
 mountState=0;for(int i=0;i<4100;++i)files.push_back({"skeeto_bad.json","{}"});Finish();
 assert(reads==4096&&closes==1&&precaches==0);int r=reads;Frame(1000);assert(reads==r);
 puts("bounded malformed catalog retained selection and stopped");
}
'''
    source = '#define _CRT_SECURE_NO_WARNINGS\n#include <algorithm>\n#include "' + locate("skeeto_style.h").as_posix() + '"\n' + prefix + path_funcs + parser + functions + scan + setting + state + map_reset + suffix
    with tempfile.TemporaryDirectory(prefix="skeeto-feedback-recovery-") as folder:
        work = Path(folder)
        cpp = write_cpp(work / "fixture.cpp", source)
        exe = work / "fixture.exe"
        compile_cpp([cpp], exe, flags=(*CPP17, "/W3", "/WX"))
        return {case: run_fixture(exe, case, timeout=25) for case in cases}


def main():
    for case, result in run_cases().items():
        print("case", case, result.stdout, flush=True)
        if result.returncode:
            raise RuntimeError(f"workshop recovery case {case}: {result.returncode}\n"
                               f"{result.stdout}{result.stderr}")
    print("PASS feedback workshop recovery: disabled, late/partial mounts, cancellation, rollover, limits, saved IDs and path-change rescans")


if __name__ == "__main__":
    main()
