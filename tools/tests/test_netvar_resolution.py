"""Exercise startup and late RecvTable resolution with synthetic x86 classes."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from skeeto_core_paths import locate
from test_support.harness import block, compile_run, require_block


SOURCE = r'''
#include "bus/engine/skeeto_netvars.cpp"
#include "clientux/scan/skeeto_clientux_scan_kinds.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/count.generated.h"
#include <cassert>
#include <string>

// Keep the real nested FindOffset and record only top-level lookups.
#define FindOffset FindInTable
// LOOKUP
#undef FindOffset
struct Prop { const char* name; char pad[36]{}; RecvTable* child{}; int offset{}; char rest[12]{}; };
static_assert(sizeof(Prop)==0x3c && offsetof(Prop,offset)==0x2c);
static std::string trace;
static void expect(const char* calls) {
    if (trace!=calls) { fprintf(stderr, "expected %s, got %s\n", calls, trace.c_str()); abort(); }
    trace.clear();
}
int FindOffset(RecvTable* table, const char* name) {
    if (!strcmp(name,"m_iMaxHealth")) trace+=" max";
    if (!strcmp(name,"m_survivorCharacter")) trace+=" char";
    if (!strcmp(name,"m_nModelIndex")) trace+=" model";
    if (!strcmp(name,"m_hOwner")) trace+=" owner";
    if (!strcmp(name,"m_weaponID")) trace+=" weapon";
    return FindInTable(table,name);
}

static ClientClass* head;
static bool client=true, slot=true, executable=true;
void* GetIface(const char* mod, const char* name) {
    assert(!strcmp(mod,"client.dll") && !strcmp(name,"VClient016"));
    trace+=" iface"; return client ? &head : nullptr;
}
static ClientClass* __fastcall Classes(void* self) { assert(self==&head); trace+=" classes"; return head; }
void* VGet(void* self, int index) {
    assert(self==&head && index==7); trace+=" slot"; return slot ? (void*)Classes : nullptr;
}
bool IsExec(void* fn) { assert(fn==(void*)Classes); trace+=" check"; return executable; }
void Log(const char* fmt,...) { if (strstr(fmt,"localplay: props")) trace+=" log"; }
void SiHealthProxyResolveBegin() { trace+=" begin"; }
bool SiHealthHookRecvTable(RecvTable*,const char*) { trace+=" hook"; return true; }
int SiHealthProxyHookCount() { return 0; }
namespace sequence_activity { void ResolveOnce() { trace+=" end"; } }
void LaserRoundSetUpgradeClass(ClientClass*) {}
void LaserRoundResolveModelProxy(RecvTable*) {}
void ThrowNoticeOnClientClass(ClientClass*) {}
void WeaponCapacityOnClass(ClientClass*) {}
void skmacro::ResolveClass(ClientClass*) {}
void SceneViewResolve(int) {}
void TongueDodgeResolve(int) {}
uint8_t* FindRecvProp(RecvTable*,const char*) { return nullptr; }
bool PtrCommitted(const void*) { return false; }
void* CvarFind(const char*) { return nullptr; }
bool CvarReadPair(void*,int*,float*) { return false; }
float EngClientCurTime() { return 0; }
const wchar_t* const g_uiEnglishText[kUiTextCapacity]{};
const SupplyScanKindDef kSupplyScanKinds[kSupplyScanKindCount]{{1,"CPistol"}};
std::atomic<unsigned> g_campaignMapEpoch{1};
bool g_optClientInfectedHp=false, g_optLocalCharChange=false;
bool ListenDetectHost() { return true; }
void LocalPlayRestore(const char*) {}
static int g_offSurvCharServer=55;
// CONSUMERS

int main() {
    int pawn[]{0,320,4,87};
    auto notify=[&](){ LocalPlayNotifySiHp(pawn,1,80,42); };
    auto sync=[](){ LocalPlaySync("test"); };
    notify(); sync(); expect("");
    g_optClientInfectedHp=g_optLocalCharChange=true;
    client=false; SkeetoResolveNetvars(); sync(); expect(" iface iface");
    client=true; slot=false; sync(); expect(" iface slot");
    slot=true; executable=false; notify(); expect(" iface slot check");
    assert(g_hpTrackMax==80 && g_offMaxHealth==-1);
    executable=true; sync(); expect(" iface slot check classes log");
    sync(); expect(" iface slot check classes");

    Prop values[]{{"m_iMaxHealth",{},nullptr,4},{"m_survivorCharacter",{},nullptr,8}};
    RecvTable player{values,2}, empty{};
    ClientClass terror{nullptr,nullptr,"CTerrorPlayer",&empty};
    ClientClass base{nullptr,nullptr,"CBasePlayer",&empty,&terror};
    ClientClass missing{nullptr,nullptr,"CTerrorPlayer",nullptr,&base};
    ClientClass unnamed{nullptr,nullptr,nullptr,&player,&missing};
    head=&unnamed;
    SkeetoResolveNetvars();
    expect(" iface begin slot classes char max hook model char max hook model end");
    assert(g_offMaxHealth==-1 && g_offSurvivorCharacter==-1 && g_offModelIndex==-1);
    base.table=&player; // Late resolution must ignore even a populated CBasePlayer.
    notify(); expect(" iface slot check classes max char");
    assert(g_hpTrackMax==80 && g_offSurvivorCharacter==-1);
    terror.table=&player; player.nProps=1;
    notify(); expect(" iface slot check classes max char");
    assert(g_offMaxHealth==4 && g_hpTrackMax==320 && g_offSurvivorCharacter==-1);
    values[0].offset=12; player.nProps=2;
    sync(); expect(" iface slot check classes char");
    assert(g_offSurvivorCharacter==8 && pawn[g_offSurvivorCharacter/4]==4);
    notify(); sync(); expect("");
    LocalPlayInvalidateCharacterOffset();
    assert(g_offSurvCharServer==-1 && g_offSurvivorCharacter==8 && g_hpTrackMax==320);

    Prop model{"m_nModelIndex",{},nullptr,4};
    RecvTable entity{&model,1};
    Prop itemProps[]{{"baseclass",{},&entity,8},{"m_hOwner",{},nullptr,20},{"m_weaponID",{},nullptr,24}};
    RecvTable item{itemProps,3};
    ClientClass spawn{nullptr,nullptr,"CWeaponSpawn",&empty};
    ClientClass pistol{nullptr,nullptr,"CPistol",nullptr,&spawn};
    ClientClass other{nullptr,nullptr,"Other",&item,&pistol};
    client=false; SupplyScanBindClasses(); expect(" iface");
    client=true; SupplyScanBindClasses(); expect("");
    ++g_campaignMapEpoch;
    ClientClass capped[41]{};
    for (int n=0;n<40;++n) { capped[n].name="CPistol"; capped[n].next=&capped[n+1]; }
    capped[40]={nullptr,nullptr,"CWeaponSpawn",&item};
    head=capped; SupplyScanBindClasses(); expect(" iface slot check classes");
    assert(g_supplyScanCcN==40 && g_offModelIndex==-1);
    ++g_campaignMapEpoch; head=&other;
    SupplyScanBindClasses(); expect(" iface slot check classes owner weapon model");
    assert(g_offModelIndex==-1 && g_supplyScanCcN==2 && g_supplyScanCcWeaponOwnerOff[0]==-1);
    spawn.table=&item;
    SupplyScanBindClasses(); expect("");
    ++g_campaignMapEpoch;
    SupplyScanBindClasses(); expect(" iface slot check classes owner weapon model");
    assert(g_offModelIndex==12 && g_supplyScanCcWeaponOwnerOff[1]==20 && g_supplyScanSpawnWeaponOff==24);
    ++g_campaignMapEpoch; model.offset=0;
    SupplyScanBindClasses(); expect(" iface slot check classes owner weapon");
    assert(g_offModelIndex==12);

    // A fresh load resolves in the startup order and does not revisit known fields.
    g_offMaxHealth=g_offSurvivorCharacter=g_offModelIndex=-1;
    head=&base; base.table=&entity;
    SkeetoResolveNetvars(); expect(" iface begin slot classes char max hook model char max hook end");
    assert(g_offModelIndex==0 && g_offMaxHealth==12 && g_offSurvivorCharacter==8);
    notify(); sync(); expect("");
    assert(g_hpTrackMax==87);
}
'''


def main():
    local = locate("skeeto_local_play.cpp").read_text(encoding="utf-8-sig")
    health = locate("skeeto_si_health.cpp").read_text(encoding="utf-8-sig")
    scan = locate("skeeto_clientux_scan.cpp").read_text(encoding="utf-8-sig")
    lookup = require_block(locate("skeeto_engine_helpers.cpp"), r"^int FindOffset\(")
    consumers = "\n".join((
        block(local, r"^static bool LocalPlayOptsWanted\("),
        block(local, r"^static void LocalPlayResolveClientProps\("),
        block(local, r"^void LocalPlayInvalidateCharacterOffset\("),
        block(local, r"^void LocalPlaySync\("),
        health[health.index("static constexpr int kSiHpLimit"):health.index("static int g_hpLocalSiEnt")],
        block(health, r"^bool LocalPlayEntIsDead\("),
        block(health, r"^static bool LocalPlayHpEntIsDead\("),
        block(health, r"^static void LocalPlayBuildGauge\([^;]+?\) \{"),
        block(health, r"^static void LocalPlayClearHpTrack\(\) \{"),
        block(health, r"^static void LocalPlayMarkSiDead\([^;]+?\) \{"),
        block(health, r"^static void LocalPlayNotifySiHp\([^;]+?\) \{"),
        scan[scan.index("static unsigned g_supplyScanClassEpoch"):scan.index("static ClientClass* g_campaignCarClass")],
        block(scan, r"^static int SupplyScanKindByClass\([^;]+?\) \{"),
        block(scan, r"^static void SupplyScanBindClasses\("),
    ))
    with TemporaryDirectory(prefix="skeeto-netvars-") as tmp:
        compile_run(SOURCE.replace("// LOOKUP", lookup).replace("// CONSUMERS", consumers), Path(tmp))
    print("PASS netvars: startup, missing and late tables, SI/local reads and per-map supply retries")


if __name__ == "__main__":
    main()
