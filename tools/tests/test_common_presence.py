"""Regression for the common-infected HUD count model and source labels."""
import _fixture_paths
from test_support.harness import CORE

hud = (CORE / "hud/satellite/skeeto_si_presence_hud.cpp").read_text(encoding="utf-8-sig")
settings = (CORE / "settings/skeeto_memory_si_settings.cpp").read_text(encoding="utf-8-sig")
assert "bool g_optSiPresenceCommon = false;" in settings
assert "const bool showCommon = g_optSiPresenceCommon;" in hud
assert 'SkeetoField("si_presence_hud_common", g_optSiPresenceCommon)' in settings
assert 'DT_Infected' in hud
assert hud.index('if (showCommon) cell(') < hud.index('if (showSmoker) cell(')

assert "ListenLiveCommonCount" in hud
assert "SiPresenceHudOnCommonDeath" in hud
assert 'L"普感"' in hud and 'L"普感（同步）"' not in hud
import tempfile
from pathlib import Path
from test_support.harness import CPP17, compile_cpp, write_cpp, check_fixture

sample = hud[hud.index("namespace {\nconstexpr int kCommonSlots"):hud.index("void SiPresenceHudResetSample()")]
server = (CORE / "clientux/listen/skeeto_listen_director.cpp").read_text(encoding="utf-8-sig")
native = server[server.index("__declspec(noinline) bool CountLiveServerCommons"):server.index("} // namespace", server.index("__declspec(noinline) bool CountLiveServerCommons"))]
color = hud[hud.index("static COLORREF SiPresenceCommonColor"):hud.index("static COLORREF SiPresenceTotalColor")]
fixture = r"""
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>

using FindServerCommon = void*(__thiscall*)(void*, void*, const char*);
struct ListenCommonSearch { void* list; FindServerCommon find; };
struct DummyServerEntity { unsigned char data[0x100]{}; };
DummyServerEntity hostEntities[90];
template<class T> bool EntRead(const void* p, int off, T* out) {
    std::memcpy(out, static_cast<const unsigned char*>(p) + off, sizeof(T));
    return true;
}
namespace skmem { void NoteFault(uintptr_t) {} }
void* __fastcall FindMock(void*, void*, void* previous, const char* name) {
    assert(std::strcmp(name, "infected") == 0);
    auto* candidate = previous ? static_cast<DummyServerEntity*>(previous) + 1 : hostEntities;
    return candidate != hostEntities + 90 ? candidate : nullptr;
}

struct Table { const char* name; };
int FindOffset(Table*, const char*) { return 0; }
struct ClientClass { Table* table; };
Table infectedTable{"DT_Infected"}, witchTable{"DT_Witch"};
ClientClass infected{&infectedTable}, witch{&witchTable};
ClientClass* entities[2048]{};
unsigned handles[2048]{};
bool g_optSiPresenceCommon = true;
bool dormant[2048]{};
bool nativeAvailable = true, g_hudPostMissionQuiet = false, loading = false;
int nativeCount = 30, nativeCalls = 0, reads = 0, highest = 350;
void* g_entlist = entities;
bool EngDrawingLoading() { return loading; }
int EntHighestIndex() { return highest; }
bool EntNetDormant(int i) { return dormant[i]; }
ClientClass* EntClientClass(int i) { ++reads; return entities[i]; }
void* EntGet(int i) { return &handles[i]; }
unsigned EntGetRefHandle(void* p) { return *static_cast<unsigned*>(p); }
bool ListenLiveCommonCount(int& result) { ++nativeCalls; result = nativeCount; return nativeAvailable; }
""" + sample + color + native + r"""
int main() {
    entities[10] = &infected; handles[10] = 4096 + 10;
    entities[32] = &infected; dormant[32] = true; handles[32] = 4096 + 32;
    entities[62] = &witch; handles[62] = 4096 + 62;
    entities[340] = &infected; handles[340] = 4096 + 340;
    SiPresenceCommonSample(false, true, 100);
    assert(reads == 0 && nativeCalls == 0);
    SiPresenceCommonSample(true, false, 120);
    assert(reads == 256 && commonPresence.value == -1 && nativeCalls == 0);
    SiPresenceCommonSample(true, false, 140);
    assert(reads == 256);
    SiPresenceCommonSample(true, false, 145);
    assert(reads == 350 && commonPresence.value == 2 && !commonPresence.authoritative);
    SiPresenceCommonSample(true, false, 146, true);
    assert(commonPresence.value == 2 && commonPresence.witchValue == -1);
    SiPresenceCommonSample(true, false, 146, false);
    assert(commonPresence.value == 2);
    SiPresenceHudOnCommonDeath(10);
    SiPresenceHudOnCommonDeath(10); // same entity and duplicate event
    SiPresenceHudOnCommonDeath(340);
    SiPresenceCommonSample(true, false, 146); // before the next scheduled discovery slice
    assert(commonPresence.value == 0);
    handles[10] += 4096;
    SiPresenceCommonSample(true, false, 170);
    assert(commonPresence.value == 1); // same index with a new serial
    auto before = reads;
    SiPresenceCommonSample(true, true, 180);
    assert(reads == before && nativeCalls == 1 && commonPresence.value == 30 && commonPresence.authoritative);
    nativeCount = 0;
    SiPresenceCommonSample(true, true, 279);
    assert(nativeCalls == 1 && commonPresence.value == 30);
    SiPresenceCommonSample(true, true, 280);
    assert(nativeCalls == 2 && commonPresence.value == 0 && commonPresence.authoritative);
    nativeAvailable = false;
    SiPresenceCommonSample(true, true, 380);
    assert(nativeCalls == 3 && commonPresence.value == -1 && !commonPresence.authoritative);
    SiPresenceCommonSample(true, true, 405);
    assert(commonPresence.value == 1 && !commonPresence.authoritative);
    loading = true;
    SiPresenceCommonSample(true, true, 410);
    assert(commonPresence.value == -1 && nativeCalls == 3);
    SiPresenceCommonClearDeaths();
    loading = false; highest = 350;
    SiPresenceCommonSample(true, false, 430);
    SiPresenceCommonSample(true, false, 455);
    assert(commonPresence.value == 2);
    assert(SiPresenceCommonColor(0) == RGB(196,204,208));
    for(int i : {1,9}) assert(SiPresenceCommonColor(i) == RGB(76,222,126));
    for(int i : {10,19}) assert(SiPresenceCommonColor(i) == RGB(190,224,74));
    for(int i : {20,30}) assert(SiPresenceCommonColor(i) == RGB(248,154,58));
    for(int i : {31,60}) assert(SiPresenceCommonColor(i) == RGB(72,148,255));
    for(int i : {61,90}) assert(SiPresenceCommonColor(i) == RGB(190,112,238));
    // Entire spawn remains in the entity list while its death animations finish.
    int health = 50;
    for (auto& e : hostEntities) std::memcpy(e.data + 0xec, &health, sizeof(health));
    const ListenCommonSearch search{hostEntities, reinterpret_cast<FindServerCommon>(&FindMock)};
    int count = -1;
    assert(CountLiveServerCommons(search, count) && count == 90);
    for (auto& e : hostEntities) e.data[0xf0] = 1;
    assert(CountLiveServerCommons(search, count) && count == 0);
    // 90 received deaths reduce the remote snapshot on the next draw, even
    // when all the network entities are still present and non-dormant.
    SiPresenceCommonReset();
    SiPresenceCommonClearDeaths();
    highest = 256;
    for (int i = 1; i <= highest; ++i) {
        entities[i] = i <= 90 ? &infected : nullptr;
        dormant[i] = false;
        handles[i] = 8192 + static_cast<unsigned>(i);
    }
    SiPresenceCommonSample(true, false, 600);
    assert(commonPresence.value == 90);
    for (int i = 1; i <= 90; ++i) SiPresenceHudOnCommonDeath(i);
    SiPresenceCommonSample(true, false, 601);
    assert(commonPresence.value == 0);
    entities[100] = entities[101] = entities[102] = &witch;
    handles[100] = handles[102] = 0; handles[101] = 1; // mock ragdoll flag
    dormant[102] = true;
    SiPresenceCommonSample(true, false, 640, true);
    assert(commonPresence.witchValue == 1 && commonPresence.value == 0);
    SiPresenceCommonSample(false, false, 670, true);
    assert(commonPresence.witchValue == 1 && commonPresence.value == -1);
    entities[100] = nullptr;
    SiPresenceCommonSample(false, false, 700, true);
    assert(commonPresence.witchValue == 0);
    puts("PASS common count sources, immediate deaths, identity reuse, reset, and all color thresholds");
}
"""
with tempfile.TemporaryDirectory(prefix="skeeto-common-presence-") as directory:
    folder = Path(directory)
    cpp = write_cpp(folder / "fixture.cpp", fixture)
    exe = folder / "fixture.exe"
    compile_cpp([cpp], exe, flags=CPP17, includes=[CORE], libs=[])
    check_fixture(exe)
