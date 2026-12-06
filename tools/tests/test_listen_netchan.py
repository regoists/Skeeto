"""Check production network lookup never guesses unrelated engine ABI slots."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, compile_cpp, write_cpp, check_fixture
import os,subprocess,tempfile
from skeeto_core_paths import locate
ROOT=Path(__file__).resolve().parents[2]
def function(s,signature):
    at=s.index(signature);start=s.index('{',at);end=start+1;depth=1
    while depth:depth+=(s[end]=='{')-(s[end]=='}');end+=1
    return s[at:end]
def main():
    source=locate('skeeto_listen_local.cpp').read_text(encoding='utf-8')
    fixture=r'''
#include <windows.h>
#include <cassert>
#include <cstdio>
static int object=0;static void* g_engine=&object;static void* result=nullptr;
static bool connected=true;static int calls=0,slots=0,g_idxNetChan=-1;
static constexpr int kEngineNetChanInfoSlot=74;
static bool IfaceAlive(void* p){return p!=nullptr;}
static bool EngConnected(){return connected;}
static bool IsExec(void* p){return p!=nullptr;}
static bool ListenPtrLooksObject(void* p){return p==&object;}
static void* __fastcall getter(void*,void*){++calls;return result;}
static void* VGet(void*,int index){++slots;assert(index==74);return (void*)&getter;}
static const char* ListenChanAddr(void*){return "loopback";}
static bool ListenChanCallIsLoopback(void*){return true;}
static float ListenChanLatency(void*){return 0;}
static void Log(const char*,...){}
static void* EngNetChanFromServer(){assert(false);return nullptr;}
'''
    fixture+=function(source,'void* EngNetChanFromClient() {')+'\n'
    fixture+=function(source,'static void* EngNetChan() {')+'\n'
    fixture+=r'''
int main(){
 // playdemo: connected client, no real channel. Must not call SaveAllocMemory,
 // DebugDrawPhysCollide, or guessed server interfaces as a fallback.
 assert(EngNetChan()==nullptr&&calls==1&&slots==1);
 result=(void*)0x1c;assert(EngNetChan()==nullptr&&calls==2&&slots==2);
 result=&object;assert(EngNetChan()==&object&&calls==3&&slots==3);
 connected=false;assert(EngNetChan()==nullptr&&calls==3);
 connected=true;g_engine=nullptr;assert(EngNetChan()==nullptr&&calls==3);
 puts("PASS channel lookup: demo/no channel, junk result, live channel, disconnect; exact slot 74 only");
}
'''
    with tempfile.TemporaryDirectory(prefix='skeeto-nc-') as tmp:
        folder = Path(tmp)
        cpp = write_cpp(folder / "fixture.cpp", fixture)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=("/O2", "/MT", *CPP17))
        check_fixture(exe)

if __name__=='__main__':main()
