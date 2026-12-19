"""Compile production interact-scan eligibility against RecvProp-style fields."""
import _fixture_paths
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
    assert 'm_hScriptUseTarget' in source
    assert 'CDynamicProp' not in source
    kinds = source[source.index('static constexpr int kSfDoorIgnoreUse'):
                   source.index('static void InteractScanBind()')]
    fixture = r'''
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
struct RecvTable { const char* name; };
struct ClientClass { const char* name; RecvTable* table; ClientClass* next; };
struct Ent {
 unsigned script; uint8_t usable, carryable, used, disabled; int spawnflags, state, effects;
 short model; unsigned owner; bool dormant;
} ents[8]{};
static int g_interactScriptUseOff=offsetof(Ent,script), g_interactButtonUsableOff=offsetof(Ent,usable);
static int g_interactDoorSpawnOff=offsetof(Ent,spawnflags), g_interactCarryableOff=offsetof(Ent,carryable);
static int g_interactCabinetUsedOff=offsetof(Ent,used), g_interactFinaleDisabledOff=offsetof(Ent,disabled);
static int g_interactFinaleStateOff=offsetof(Ent,state), g_interactMountedOwnerOff=offsetof(Ent,owner);
static int g_interactCarryOwnerOff=offsetof(Ent,owner);
static int g_offEffects=offsetof(Ent,effects), g_offModelIndex=offsetof(Ent,model);
static constexpr int kEfNoDraw=32;
static void require(bool b,const char* msg) { if(!b){puts(msg);exit(1);} }
template<class T> bool EntRead(void* e,int off,T* out){ if(!e||off<0)return false; memcpy(out,(char*)e+off,sizeof(T)); return true; }
static void* EntFromHandle(int h){ return h==7 ? &ents[7] : nullptr; }
static bool EntNetDormant(int index){ return index>0 && index<8 && ents[index].dormant; }
static int SupplyScanKindByClass(const char* name){
 if(!name) return -1;
 if(!strcmp(name,"CPistol")||!strcmp(name,"CWeaponSpawn")||!strcmp(name,"CColaBottles")) return 1;
 return -1;
}
static unsigned g_interactScanCat=0x95u;
static constexpr unsigned kInteractScanCatButton=1u<<0, kInteractScanCatDoor=1u<<1, kInteractScanCatScript=1u<<2;
static constexpr unsigned kInteractScanCatCabinet=1u<<3, kInteractScanCatFinale=1u<<4, kInteractScanCatMounted=1u<<5;
static constexpr unsigned kInteractScanCatCarry=1u<<6, kInteractScanCatUsePoint=1u<<7;
'''
    fixture += kinds + r'''
int main(){
 RecvTable table{"DT"};
 auto make=[&](int i,const char* name){ ClientClass cc{name,&table,nullptr}; ents[i]={}; ents[i].model=3; return cc; };
 ClientClass dyn=make(1,"CDynamicProp");
 require(!InteractScanEligible(&ents[1],&dyn,1),"plain dynamic prop stays out");
 ents[1].script=7;
 require(InteractScanEligible(&ents[1],&dyn,1),"script use target outlines the model");
 ents[1].script=0;
 ClientClass button=make(2,"CBaseButton");
 ents[2].usable=0;
 require(!InteractScanEligible(&ents[2],&button,2),"unusable button stays out");
 ents[2].usable=1;
 require(InteractScanEligible(&ents[2],&button,2),"usable button outlines");
 ClientClass door=make(3,"CPropDoorRotating");
 ents[3].spawnflags=0;
 require(!InteractScanEligible(&ents[3],&door,3),"default filter leaves usable doors off");
 g_interactScanCat=0xFFu;
 ents[3].spawnflags=32768;
 require(!InteractScanEligible(&ents[3],&door,3),"ignore-use door stays out");
 ents[3].spawnflags=0;
 require(InteractScanEligible(&ents[3],&door,3),"usable prop door outlines");
 ClientClass phys=make(4,"CPhysicsProp");
 require(!InteractScanEligible(&ents[4],&phys,4),"static physics prop stays out");
 ents[4].carryable=1;
 require(InteractScanEligible(&ents[4],&phys,4),"carryable physics outlines");
 ClientClass cab=make(5,"CPropHealthCabinet");
 require(InteractScanEligible(&ents[5],&cab,5),"unused cabinet outlines");
 ents[5].used=1;
 require(!InteractScanEligible(&ents[5],&cab,5),"used cabinet stays out");
 ClientClass finale=make(6,"CFinaleTrigger");
 ents[6].state=0;
 require(InteractScanEligible(&ents[6],&finale,6),"ready finale outlines");
 ents[6].state=1;
 require(!InteractScanEligible(&ents[6],&finale,6),"finale delay stays out");
 ClientClass gun=make(1,"CPistol");
 require(!InteractScanEligible(&ents[1],&gun,1),"ground pistol stays with supply scan");
 ClientClass gas=make(1,"CGasCan");
 ents[1].owner=0;
 require(InteractScanEligible(&ents[1],&gas,1),"unowned gas can outlines");
 ents[1].owner=4;
 require(!InteractScanEligible(&ents[1],&gas,1),"held gas can stays out");
 ClientClass mounted=make(1,"CPropMountedGun");
 ents[1].owner=0;
 require(InteractScanEligible(&ents[1],&mounted,1),"free mounted gun outlines");
 ents[1].dormant=true;
 require(!InteractScanEligible(&ents[1],&mounted,1),"dormant entity stays out");
 ents[1].dormant=false;
 g_interactScanCat=0xFFu & ~kInteractScanCatButton;
 ClientClass liveButton=make(2,"CBaseButton"); ents[2].usable=1;
 require(!InteractScanEligible(&ents[2],&liveButton,2),"button category off hides usable buttons");
 ents[2].script=7;
 require(!InteractScanEligible(&ents[2],&liveButton,2),"scripted button still follows the button category");
 g_interactScanCat=0xFFu & ~kInteractScanCatScript;
 ClientClass scripted=make(1,"CDynamicProp"); ents[1].script=7;
 require(!InteractScanEligible(&ents[1],&scripted,1),"script category off hides scripted models");
 require(InteractScanEligible(&ents[2],&liveButton,2),"scripted button stays on the button category");
 g_interactScanCat=0xFFu & ~kInteractScanCatCarry;
 ClientClass carryPhys=make(4,"CPhysicsProp"); ents[4].carryable=1;
 require(!InteractScanEligible(&ents[4],&carryPhys,4),"carry category off hides carryable physics");
 puts("PASS interact scan eligibility");
}
'''
    with tempfile.TemporaryDirectory(prefix='skeeto-interact-scan-') as tmp:
        folder = Path(tmp)
        cpp = write_cpp(folder / 'fixture.cpp', fixture)
        exe = folder / 'fixture.exe'
        compile_cpp([cpp], exe, flags=("/O2", "/MT", *CPP17), includes=[ROOT / "src/skeeto/core"])
        check_fixture(exe)


if __name__ == '__main__':
    main()
