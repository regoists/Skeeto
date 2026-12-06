"""Production ConVar lease: local transition wait, ownership and restoration."""
import _fixture_paths
import test_fast_load as native
from skeeto_core_paths import locate
from test_support.harness import block
source=locate('skeeto_client_runtime.cpp').read_text(encoding='utf-8')
pump_source=locate('skeeto_fastload_game_pump.cpp').read_text(encoding='utf-8')
event_source=locate('skeeto_game_events.cpp').read_text(encoding='utf-8')
# Stop at the local transition block's boundary. VPK/async configuration below
# has its own fixtures and must not leak unrelated production dependencies here.
pump=pump_source.split('\tconst bool wantTransition=',1)[1].split('\tconst unsigned vpkWant=',1)[0]
pump='\tconst bool wantTransition='+pump
assert 'g_fastLoadLocalTransitionEnabled.store(wantTransition,std::memory_order_release)' in pump, 'Paint must publish the option snapshot only when its state changes'
event_handler=event_source.split('void GameEventsHandle(void* ev) {',1)[1].split('\nstruct SkeetoEventListener',1)[0]
transition_gate=event_handler.split('if (!SkeetoFeaturesOn()) return;',1)[1].split('InterlockedIncrement(&g_fireCalls);',1)[0]
assert 'if (!strcmp(n, "map_transition")) FastLoadOnMapTransition();' in transition_gate
assert 'g_fastLoadLocal' not in event_handler, 'event router must not mutate loading state'
level_init=block(source, r"^bool __fastcall Hooked_ServerLevelInit\(")
level_shutdown=block(source, r"^void __fastcall Hooked_ServerLevelShutdown\(")
assert (level_init.index("FastLoadBeforeServerLevelInit(")
        < level_init.index("g_origServerLevelInit(ecx")
        < level_init.index("FastLoadAfterServerLevelInit("))
assert (level_shutdown.index("FastLoadBeforeServerLevelShutdown(")
        < level_shutdown.index("g_origServerLevelShutdown(ecx")
        < level_shutdown.index("FastLoadAfterServerLevelShutdown("))
phases = "\n".join(block(pump_source, "^void "+name+r"\(") for name in (
    "FastLoadBeforeServerLevelInit", "FastLoadAfterServerLevelInit",
    "FastLoadBeforeServerLevelShutdown", "FastLoadAfterServerLevelShutdown", "FastLoadOnMapTransition",
))
assert "g_localTransitionWait.Begin" not in phases

native.FIXTURE = r'''
#define NOMINMAX
#include "clientux/loading/skeeto_fast_load.h"
#include <cstdio>
#include <cstdlib>
static int value=8,reads=0,writes=0;
static float number=8.f;
static bool writeOk=true;
static bool Read(const char*,int* n,float* f){++reads;*n=value;*f=number;return true;}
static bool Write(const char*,int n,float f){++writes;if(!writeOk)return false;value=n;number=f;return true;}
static void require(bool ok,const char* why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct FastLoadSettings{bool enabled=false,pathReuse=false,vpkSkip=false,wait=false,asyncMesh=true,asyncCollide=true,asyncAnims=false,localReady=false,earlyView=false,localTransition=false,lessModelData=false,lessTouch=false,lessPreload=false,mapPacks=false,fileFilter=false,lessTextureWarmup=false,diag=false,chatTime=true;};
static FastLoadSettings g_fastLoadSettings;
static bool &g_optFastLoad=g_fastLoadSettings.enabled,&g_optFastLoadLocalTransition=g_fastLoadSettings.localTransition;
static bool features=true,transitionWanted=false;
static bool g_optFastLoadAsyncMesh=false,g_optFastLoadAsyncCollide=false,g_optFastLoadAsyncAnims=false;
static std::atomic_bool g_fastLoadLocalLevel{false},g_fastLoadLocalLevelEdge{false};
static std::atomic_bool g_fastLoadLocalTransitionEnabled{false};
static std::atomic_bool g_fastLoadLocalTransitionPending{false};
static bool SkeetoFeaturesOn(){return features;}
static std::atomic_bool g_run{true};
static DWORD fixtureThread=1;
static int readyBegins=0;
static void FastLoadBeginLocalReady(bool){++readyBegins;}
#define GetCurrentThreadId() fixtureThread
static bool FastLoadAsyncRead(const char* name,int* n,float* f){return Read(name,n,f);}
static bool FastLoadAsyncWrite(const char* name,int n,float f){return Write(name,n,f);}
#define GetModuleHandleA(...) reinterpret_cast<void*>(1)
static void Pump(){
''' + pump + r'''
}
''' + phases + r'''
#undef GetModuleHandleA
#undef GetCurrentThreadId
int main(){
    skload::LocalTransitionWait lease;lease.read=Read;lease.write=Write;
    void* module=reinterpret_cast<void*>(1);
    require(!lease.owned && reads==0 && writes==0,"default has no native effects");
    require(lease.Begin(module) && lease.owned && number==0.f,"remove native extra 8-second wait");
    require(lease.Begin(module) && reads==1 && writes==1,"repeated enable does no extra work");
    require(lease.End(module) && !lease.owned && value==8 && number==8.f,"restore exact original numeric pair");
    require(lease.End(module) && writes==2,"repeated close is inert");
    value=0;number=0.f;
    require(lease.Begin(module) && !lease.owned && number==0.f,"already disabled wait is not acquired");
    value=1;number=1.f;
    require(lease.Begin(module) && lease.owned && number==0.f,"short native pause is reduced to zero");
    require(lease.End(module) && value==1 && number==1.f,"restore an existing short native pause");
    value=12;number=12.5f;lease.Begin(module);value=4;number=4.f;
    require(lease.End(module) && value==4 && lease.conflicts==1,"preserve an external change while enabled");
    value=12;number=12.5f;lease.Begin(module);writeOk=false;
    require(!lease.End(module) && lease.owned,"failed restoration retains ownership");
    writeOk=true;require(lease.End(module) && value==12 && number==12.5f,"explicit retry restores nondefault original");
    value=8;number=8.f;lease.Begin(module);int before=reads;
    require(lease.End(nullptr) && !lease.owned && reads==before,"module unload never dereferences or writes stale server state");
    require(!lease.Begin(nullptr),"no server module cannot acquire a lease");
    value=8;number=8.f;g_optFastLoad=g_optFastLoadLocalTransition=true;
    Pump();require(!skload::g_localTransitionWait.owned && number==8.f,"remote client never acquires local server value");
    FastLoadBeforeServerLevelInit(false);FastLoadAfterServerLevelInit(true,false);Pump();
    require(number==8.f && !skload::g_localTransitionWait.owned,"enabling in a live chapter leaves native wait unchanged");
    FastLoadOnMapTransition();Pump();
    require(number==0.f && skload::g_localTransitionWait.owned,"map_transition event acquires the one-shot wait before shutdown");
    before=reads;for(int i=0;i<10000;++i)Pump();
    require(reads==before,"steady Paint performs no native reads or writes");
    require(number==0.f,"armed transition keeps the override only until shutdown");
    // Model a foreign-thread shutdown immediately followed by LevelInit before Paint runs.
    skload::g_ownerThread=1;
    fixtureThread=2;
    FastLoadBeforeServerLevelShutdown();FastLoadAfterServerLevelShutdown();
    require(number==0.f,"foreign shutdown only publishes the edge");
    fixtureThread=1;
    FastLoadBeforeServerLevelInit(false);FastLoadAfterServerLevelInit(true,false);Pump();
    require(readyBegins==2,"lifecycle notifies ready delay at each local init");
    require(number==8.f && !skload::g_localTransitionWait.owned,"next local level edge restores a lease when Paint missed shutdown");
    FastLoadOnMapTransition();Pump();
    require(number==0.f && skload::g_localTransitionWait.owned,"the new chapter can acquire its own transition lease");
    FastLoadBeforeServerLevelShutdown();require(number==8.f,"level shutdown restores the wait before the next chapter");
    g_optFastLoad=false;Pump();require(number==8.f && !skload::g_localTransitionWait.owned,"master off restores without losing individual choice");
    g_optFastLoad=true;Pump();g_optFastLoadLocalTransition=false;Pump();
    require(number==8.f && !skload::g_localTransitionWait.owned,"individual off restores");
    g_optFastLoadLocalTransition=true;Pump();FastLoadBeforeServerLevelShutdown();Pump();
    require(number==8.f && !skload::g_localTransitionWait.owned,"shutdown edge restores and cannot reacquire on remote client");
    FastLoadOnMapTransition();Pump();
    require(number==8.f && !g_fastLoadLocalTransitionPending,"nonlocal transition does not arm a request");
    std::puts("PASS local transition wait: zero delay, original pair, external changes, failure and unload");
}
'''
if __name__ == "__main__":
    native.main()
