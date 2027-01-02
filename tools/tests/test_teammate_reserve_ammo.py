"""Exercise production client/server ammo readers with mock entity and PE boundaries."""

import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import ROOT, block
from test_support.harness import compile_run


BOUNDARIES = r"""
#include <Windows.h>
#include <cassert>
#include <cstdint>
#include <cstring>
alignas(4) static uint8_t image[0x400]{}, player[0x2000]{}, weapon[0x1600]{};
alignas(4) static uint8_t meClient[0x100]{}, mateClient[0x100]{}, gunClient[0x100]{};
static bool host=true, inGame=true, loading=false, available=true;
static DWORD g_paintTid=GetCurrentThreadId();
static int g_offClip1=4,g_offAmmoType=8,g_offAmmo=16;
static bool ListenIsHost(){return host;}
static bool EngInGame(){return inGame;}
static bool EngDrawingLoading(){return loading;}
static HMODULE TestGetModuleHandleA(const char*){return available ? (HMODULE)image : nullptr;}
#define GetModuleHandleA TestGetModuleHandleA
namespace skmem {
static bool Copy(void* out, const void* p, size_t n){
    if(!p) return false;
    memcpy(out,p,n);
    return true;
}
}
template<class T> static bool EntRead(const void* e,int off,T* val){
    return e && skmem::Copy(val,static_cast<const uint8_t*>(e)+off,sizeof(*val));
}
template<class T> static void Put(uint8_t* buf,int off,T value){memcpy(buf+off,&value,sizeof(value));}
static unsigned serverEntityCalls=0;
static void* LocalPlayServerEntity(int idx){++serverEntityCalls; return idx==77 ? weapon : nullptr;}
static void* LocalPlayServerPlayer(int idx){return idx==2 ? player : nullptr;}
static bool WeaponUsesPrimaryOrSideSlot(int kind){return kind==1;}
static bool EntNetworkable(int idx){return idx==77;}
static bool EntReadable(void* e){return e!=nullptr;}
static bool PtrCommitted(const void* p){return p!=nullptr;}
static int EngLocal(){return 1;}
static void* EntGet(int idx){
    if(idx==1) return meClient;
    if(idx==2) return mateClient;
    return idx==77 ? gunClient : nullptr;
}
"""

CASES = r"""
int main(){
    Put(gunClient,g_offClip1,50);
    Put(gunClient,g_offAmmoType,3);
    int clip=-1,reserve=-1;
    ReadWeaponAmmo(mateClient,77,1,&clip,&reserve);
    assert(clip==50 && reserve==-1); // No fake 50/0 from the unpopulated client array.
    for(int value : {0,1023,9999,10000}){
        Put(meClient,g_offAmmo+3*4,value);
        reserve=-1;
        ReadWeaponAmmo(meClient,77,1,&clip,&reserve);
        assert(clip==50 && reserve==(value<=9999 ? value : -1));
    }

    IMAGE_DOS_HEADER dos{};
    dos.e_magic=IMAGE_DOS_SIGNATURE;
    dos.e_lfanew=0x80;
    Put(image,0,dos);
    IMAGE_NT_HEADERS32 pe{};
    pe.Signature=IMAGE_NT_SIGNATURE;
    pe.FileHeader.Machine=IMAGE_FILE_MACHINE_I386;
    pe.FileHeader.TimeDateStamp=0x6AFCCCA0u;
    pe.OptionalHeader.SizeOfImage=0x982000u;
    Put(image,0x80,pe);
    Put(weapon,0x13e8,0x123u<<12 | 2u);
    Put(weapon,0x140c,3);
    Put(player,0x1874+4*3,1023);
    host=false;
    assert(ListenReadPlayerReserveAmmo(2,77)==-1 && serverEntityCalls==0);
    host=true;
    loading=true;
    assert(ListenReadPlayerReserveAmmo(2,77)==-1 && serverEntityCalls==0);
    loading=false;
    g_paintTid=0;
    assert(ListenReadPlayerReserveAmmo(2,77)==-1 && serverEntityCalls==0);
    g_paintTid=GetCurrentThreadId();
    available=false;
    assert(ListenReadPlayerReserveAmmo(2,77)==-1 && serverEntityCalls==0);
    available=true;
    assert(ListenReadPlayerReserveAmmo(2,77)==1023);
    assert(ListenReadPlayerReserveAmmo(3,77)==-1);
    assert(ListenReadPlayerReserveAmmo(2,78)==-1);
    for(int value : {0,9999,10000,-1}){
        Put(player,0x1874+4*3,value);
        assert(ListenReadPlayerReserveAmmo(2,77)==(value>=0 && value<=9999 ? value : -1));
    }
    Put(weapon,0x140c,32);
    assert(ListenReadPlayerReserveAmmo(2,77)==-1);
    pe.FileHeader.TimeDateStamp++;
    Put(image,0x80,pe);
    const auto calls=serverEntityCalls;
    assert(ListenReadPlayerReserveAmmo(2,77)==-1 && calls==serverEntityCalls);
}
"""

if __name__ == "__main__":
    core = ROOT / "src/skeeto/core"
    listen = (core / "clientux/listen/skeeto_listen_local.cpp").read_text(encoding="utf-8")
    weapon = (core / "bus/helpers/skeeto_weapon_readout.cpp").read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="skeeto-teammate-ammo-") as temp:
        compile_run(
            "#include <initializer_list>\n" + BOUNDARIES
            + block(listen, r"^int ListenReadPlayerReserveAmmo\(") + "\n"
            + block(weapon, r"^void ReadWeaponAmmo\(") + "\n" + CASES, Path(temp)
        )
    print("PASS teammate reserve: owner-only client data, listen host, real zero, 9999, and unavailable data")
